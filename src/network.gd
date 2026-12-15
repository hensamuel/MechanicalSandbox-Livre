extends RefCounted
## Modelo inicial de transmissão ideal, sem contato entre dentes ou torque sob carga.
## Cada componente tem no máximo uma entrada de transmissão. Ciclos são rejeitados.
const Catalog = preload("res://src/catalog.gd")
const Suspension = preload("res://src/suspension.gd")
const Fluids = preload("res://src/fluid_network.gd")
const Circuit = preload("res://src/circuit.gd")
const Controller = preload("res://src/controller.gd")
const DRIVE = ["gear", "belt", "cross_belt", "chain", "shaft", "planet_ring", "diff_left", "diff_right", "bevel_drive", "worm_drive"]
var links: Array[Dictionary] = []
# Runtime only: the segmented solver owns these winches during simulation.
var segmented_active := {}
var topology_signature: Array = []
var topology_cache := {}
var topology_rebuilds := 0
var native_solver = preload("res://src/native_terrain.gd").new()
var native_enabled := false
var native_workers := 1
var mechanical_backend := "GDScript"
var mechanical_participants := 0
var circuit_backend := "GDScript"
var fluid_backend := "GDScript"
var circuit_participants := 0
var fluid_participants := 0
var mechanical_usec := 0
var circuit_usec := 0
var fluid_usec := 0
var native_ids: Array = []
var native_index := {}
var native_indices := PackedInt32Array()
var native_values := PackedFloat64Array()

func topology() -> Dictionary:
	# Ignore mutable length/joint/rope values; only endpoints and kind define connectivity.
	var unchanged := topology_signature.size()==links.size()
	if unchanged:
		for i in links.size():
			var edge := links[i]
			var old: Array = topology_signature[i]
			if old[0]!=edge.a or old[1]!=edge.b or old[2]!=edge.kind or not is_same(old[3],edge):
				unchanged = false
				break
	if unchanged and not topology_cache.is_empty():
		return topology_cache
	topology_signature.clear()
	var incoming := {}
	var ring_inputs := {}
	var diff_outputs := {}
	var wires := {}
	var inputs := {}
	var branch_count := {}
	for edge in links:
		topology_signature.append([edge.a,edge.b,edge.kind,edge])
		if edge.kind=="wire":
			if not wires.has(edge.b):
				wires[edge.b] = []
			wires[edge.b].append(edge.a)
		elif edge.kind=="planet_ring":
			ring_inputs[edge.b] = edge
		elif edge.kind in DRIVE:
			incoming[edge.b] = edge
			if edge.kind in ["diff_left","diff_right"]:
				if not diff_outputs.has(edge.a):
					diff_outputs[edge.a] = {}
				diff_outputs[edge.a][edge.kind] = edge.b
		elif edge.kind=="signal":
			if not inputs.has(edge.b):
				inputs[edge.b] = []
			inputs[edge.b].append(edge.a)
		if edge.kind in DRIVE:
			branch_count[edge.a] = int(branch_count.get(edge.a,0))+1
	topology_cache = {"terminals":Circuit.terminals(links),"incoming":incoming,"ring_inputs":ring_inputs,
		"diff_outputs":diff_outputs,"wires":wires,"inputs":inputs,"branches":branch_count}
	topology_rebuilds += 1
	return topology_cache


func validate_connection(a,b,kind: String,check_geometry: bool = true) -> String:
	if a == b:
		return "Escolha duas peças diferentes."
	for edge in links:
		if edge.a == a.uid and edge.b == b.uid and edge.kind == kind:
			return "Conexão já existe."
	if kind in Circuit.PORTS:
		var result := Circuit.validate(a,b,kind,links)
		if not result.is_empty():
			return result
	elif kind == "wire":
		for edge in links:
			if edge.kind in Circuit.PORTS and edge.a in [a.uid,b.uid]:
				return "Componente com terminais: não misture os dois modelos."
		if not a.kind in ["battery","switch","generator","resistor","fuse","relay","diode"] or not b.kind in ["motor","switch","lamp","servo","thruster","piston","resistor","fuse","relay","led","diode","pump","compressor","gripper"]:
			return "Cabo: fonte/interruptor → consumidor."
		if wire_reaches(b.uid,a.uid,{}):
			return "Ciclo elétrico não suportado neste modelo."
	elif kind in DRIVE:
		if not Catalog.rotor(a.kind) or not Catalog.rotor(b.kind) or b.kind in ["motor","servo"]:
			return "Transmissão: motor/engrenagem → engrenagem/hélice."
		if kind == "gear" and (not a.kind in ["gear","sprocket"] or not b.kind in ["gear","sprocket"]):
			return "Engrenamento: duas engrenagens."
		if kind == "bevel_drive" and (a.kind!="bevel" or b.kind!="bevel"):
			return "Engrenamento cônico: escolha duas engrenagens cônicas."
		if kind == "worm_drive" and (a.kind!="worm" or not b.kind in ["gear","sprocket"]):
			return "Sem-fim: parafuso → engrenagem."
		if kind == "planet_ring" and b.kind != "planetary":
			return "Entrada de coroa: destino deve ser planetário."
		if kind in ["diff_left","diff_right"] and a.kind != "differential":
			return "Saída lateral: origem deve ser diferencial."
		for edge in links:
			if edge.kind in DRIVE and edge.b == b.uid and (edge.kind=="planet_ring")==(kind=="planet_ring"):
				return "Esta porta já tem uma entrada mecânica."
			if kind in ["diff_left","diff_right"] and edge.a==a.uid and edge.kind==kind:
				return "Esta saída do diferencial já está conectada."
		if reaches(b.uid, a.uid, {}):
			return "Ciclo de transmissão não permitido nesta versão."
	elif kind == "signal":
		if not (Catalog.rotor(a.kind) or a.kind in Catalog.EXTRA_SENSORS or a.kind=="strut" or a.kind in ["sensor","battery","switch","timer","logic","resistor","fuse","relay","lever","button","pot","comparator","signal_math","speed_sensor","tilt_sensor","pwm","counter","filter","gauge","hydraulic","pneumatic","controller","circuit_node","ground","capacitor","transistor"]) or not b.kind in ["display","meter","voltmeter","torque_meter","logic","relay","motor","servo","thruster","piston","brake","clutch","comparator","signal_math","led","pump","compressor","valve","hydraulic","pneumatic","pwm","counter","filter","controller","transistor","gripper"]:
			return "Sinal: sensor, rotor, bateria ou interruptor → display."
		if signal_reaches(b.uid,a.uid,{}):
			return "Ciclo lógico não suportado."
		for edge in links:
			if edge.kind == "signal" and edge.b == b.uid and not b.kind in ["logic","signal_math","controller"]:
				return "Este componente já tem uma entrada de sinal."
		if b.kind=="controller":
			var count := 0
			for edge in links:
				if edge.kind=="signal" and edge.b==b.uid:
					count += 1
			if count>=4:
				return "Controlador aceita quatro entradas (a–d)."
	elif kind=="suspension":
		if a.kind!="strut" or b.kind!="wheel_hub":
			return "Suspensão: corpo telescópico → manga de eixo."
		for edge in links:
			if edge.kind==kind and (edge.a==a.uid or edge.b==b.uid):
				return "Suspensão ou manga já conectada."
		if check_geometry:
			var axial := Suspension.distance(a,b)
			var offset: Vector3 = b.global_position-a.global_position
			if axial<0.25 or axial>2.5 or offset.slide(Suspension.axis_of(a)).length()>0.2:
				return "Posicione a manga entre 0,25 e 2,5 m no eixo −Y local da suspensão."
	elif kind=="physical_rope":
		var count := 0
		for edge in links:
			if edge.kind==kind:
				count += 1
		if count>=4:
			return "Limite: quatro cordas físicas por mundo."
		if check_geometry and (a.global_position.distance_to(b.global_position)>12.0 or a.global_position.distance_to(b.global_position)<0.5):
			return "Corda física: distância de 0,5 a 12 m."
	elif kind in ["water_intake","water_outlet"]:
		if a.kind!="water_pump" or b.kind!="water_port":
			return "Conecte bomba ambiental → terminal de água."
		for edge in links:
			if edge.kind in ["water_intake","water_outlet"] and (edge.b==b.uid or (edge.a==a.uid and edge.kind==kind)):
				return "Terminal ou porta já conectado."
	elif kind=="winch_guide":
		if a.kind!="winch" or b.kind!="pulley":
			return "Guia: guincho → polia."
		var count := 0
		for edge in links:
			if edge.kind==kind and edge.a==a.uid:
				count += 1
		if count>=3:
			return "Até três polias-guia por guincho."
	elif kind=="winch_cable":
		if a.kind!="winch":
			return "Origem deve ser um guincho."
		for edge in links:
			if edge.kind==kind and edge.a==a.uid:
				return "Guincho já possui cabo."
	elif kind == "linear_drive":
		if not a.kind in ["rack","crank"]:
			return "Origem: cremalheira ou manivela."
		for edge in links:
			if edge.kind==kind and edge.a==a.uid:
				return "Mecanismo já possui saída linear."
	elif kind == "servo_joint":
		if a.kind != "servo":
			return "Origem deve ser um servo."
		for edge in links:
			if edge.kind == "servo_joint" and (edge.a==a.uid or edge.b==b.uid):
				return "Servo ou peça já possui articulação acionada."
	elif kind in ["hose","fluid_actuator"]:
		var error := Fluids.validate(a,b,kind,links)
		if not error.is_empty():
			return error
	elif kind not in ["rope","spring","weld","hinge","pin","slider","actuator","damper"]:
		return "Conexão inválida."
	if kind=="damper" and a.kind!="damper":
		return "Origem deve ser um amortecedor."
	return ""

func connect_parts(a,b,kind: String) -> String:
	var error := validate_connection(a,b,kind)
	if not error.is_empty():
		return error
	var length: float = maxf(0.25,a.position.distance_to(b.position))
	if kind=="suspension":
		length = Suspension.distance(a,b)
	if kind=="physical_rope":
		length *= 1.12
	if kind=="winch_cable":
		length = clampf(length,a.cable_min,a.cable_max)
	if kind=="linear_drive":
		length = (b.global_position-a.global_position).dot(a.global_basis.z.normalized())
	var row := {"a":a.uid,"b":b.uid,"kind":kind,"length":length}
	if kind=="winch_cable":
		for edge in links:
			if edge.kind=="winch_guide" and edge.a==a.uid:
				row["route_pending"] = true
	if kind=="winch_guide":
		for edge in links:
			if edge.kind=="winch_cable" and edge.a==a.uid:
				edge["route_pending"] = true
	links.append(row)
	return ""

func reaches(start: int, finish: int, seen: Dictionary) -> bool:
	if start == finish:
		return true
	if seen.has(start):
		return false
	seen[start] = true
	for edge in links:
		if edge.kind in DRIVE and edge.a == start and reaches(edge.b, finish, seen):
			return true
	return false

func remove(id: int) -> void:
	var changed_guides := {}
	for i in range(links.size()-1,-1,-1):
		if links[i].a == id or links[i].b == id:
			if links[i].kind=="winch_guide":
				changed_guides[links[i].a] = true
			links.remove_at(i)
	for edge in links:
		if edge.kind=="winch_cable" and changed_guides.has(edge.a):
			edge.route_pending = true

func wire_reaches(start: int, finish: int, seen: Dictionary) -> bool:
	if start == finish:
		return true
	if seen.has(start):
		return false
	seen[start] = true
	for edge in links:
		if edge.kind == "wire" and edge.a == start and wire_reaches(edge.b,finish,seen):
			return true
	return false

func signal_reaches(start: int, finish: int, seen: Dictionary) -> bool:
	if start == finish:
		return true
	if seen.has(start):
		return false
	seen[start] = true
	for edge in links:
		if edge.kind == "signal" and edge.a == start and signal_reaches(edge.b,finish,seen):
			return true
	return false

func logic_value(id: int, parts: Dictionary, inputs: Dictionary, memo: Dictionary) -> float:
	if memo.has(id):
		return memo[id]
	var part = parts[id]
	var value: float = part.signal_value
	match part.kind:
		"battery": value = part.charge/maxf(1.0,part.capacity)
		"sensor": value = clampf(1.0-part.signal_value/20.0,0,1)
		"switch": value = 1.0 if part.enabled else 0.0
		"lever","button","pot": value = part.output_control() if part.enabled else 0.0
		"speed_sensor": value = clampf(part.linear_velocity.length()/maxf(part.gain,0.1),0,1)
		"tilt_sensor": value = clampf(part.global_basis.y.dot(Vector3.UP),-1,1)
		"accel_sensor","gyro_sensor","altitude_sensor","water_sensor":
			value = clampf(part.signal_value/maxf(part.gain,0.1),-1,1) if part.enabled else 0.0
		"strut": value = clampf(part.suspension_compression/maxf(0.05,part.suspension_travel),-1,1) if part.enabled else 0.0
		"comparator":
			var sources: Array = inputs.get(id,[])
			value = 1.0 if not sources.is_empty() and logic_value(sources[0],parts,inputs,memo) >= part.threshold else 0.0
		"signal_math":
			var sum := 0.0
			for source in inputs.get(id,[]):
				sum += logic_value(source,parts,inputs,memo)
			value = clampf(sum*part.gain+part.bias,-1,1)
		"timer": value = 1.0 if fmod(part.elapsed,maxf(part.period,0.1)) < part.period*0.5 else 0.0
		"pwm":
			var sources: Array = inputs.get(id,[])
			var fraction: float = clampf(logic_value(sources[0],parts,inputs,memo),0,1) if not sources.is_empty() else part.duty
			value = 1.0 if fmod(part.elapsed,maxf(part.period,0.05)) < part.period*fraction else 0.0
		"counter": value = float(part.pulse_count)/maxi(1,part.count_limit)
		"filter": value = part.filter_state
		"controller":
			var values := []
			for source in inputs.get(id,[]):
				values.append(logic_value(source,parts,inputs,memo))
			var result := Controller.evaluate(part.program,values,part.elapsed)
			part.program_error = result.error
			value = float(result.value) if part.enabled else 0.0
		"circuit_node","ground": value = clampf(part.node_voltage/12.0,-1,1)
		"capacitor": value = clampf(part.cap_voltage/12.0,-1,1)
		"transistor": value = 1.0 if part.signal_in>=part.threshold and part.enabled else 0.0
		"gauge","hydraulic","pneumatic": value = clampf(part.pressure/maxf(1.0,part.pressure_limit),0,1)
		"logic":
			var values: Array = []
			for source in inputs.get(id,[]):
				values.append(logic_value(source,parts,inputs,memo)>0.5)
			match part.logic_mode:
				0: value = 1.0 if not values.is_empty() and not values.has(false) else 0.0
				1: value = 1.0 if values.has(true) else 0.0
				2: value = 0.0 if values.has(true) else 1.0
				3: value = 1.0 if values.count(true)%2 == 1 else 0.0
		_:
			if Catalog.rotor(part.kind):
				value = clampf(part.rpm/600.0,-1,1)
	memo[id] = value
	return value

func supply(id: int, parts: Dictionary, wires: Dictionary, seen: Dictionary) -> int:
	if seen.has(id):
		return -1
	seen[id] = true
	var part = parts[id]
	if part.kind == "battery" and part.enabled and part.charge > 0.0:
		return id
	if part.kind == "generator" and part.enabled and absf(part.previous_rpm) > 10.0:
		return id
	if part.kind in ["switch","fuse","relay","resistor","diode"] and not part.enabled:
		return -1
	if part.kind == "relay" and part.signal_in < 0.5:
		return -1
	for source in wires.get(id,[]):
		var result := supply(source,parts,wires,seen)
		if result >= 0:
			return result
	return -1

func solve(parts: Dictionary, running: bool, delta: float = 0.0166667, channels: Array = [0.0,0.0,0.0,0.0]) -> void:
	mechanical_backend = "GDScript"
	mechanical_participants = 0
	circuit_backend = "GDScript"
	fluid_backend = "GDScript"
	circuit_participants = 0
	fluid_participants = 0
	mechanical_usec = 0
	circuit_usec = 0
	fluid_usec = 0
	var graph := topology()
	var terminals: Dictionary = graph.terminals
	var incoming: Dictionary = graph.incoming
	var ring_inputs: Dictionary = graph.ring_inputs
	var diff_outputs: Dictionary = graph.diff_outputs
	var powered := {}
	var wires: Dictionary = graph.wires
	var inputs: Dictionary = graph.inputs
	var logic_memo := {}
	for part in parts.values():
		part.amps = 0.0
		part.cable_tension = 0.0
		part.previous_rpm = part.rpm
		part.measured_voltage = 0.0
		if part.kind=="motor" and part.load_feedback:
			part.speed_factor = move_toward(part.speed_factor,clampf(1.0-part.load_fraction*0.8,0.2,1.0),delta*2.0)
		else:
			part.speed_factor = 1.0
		part.load_fraction = 0.0
		if part.kind in ["timer","pwm","controller"] and running:
			part.elapsed += delta
		if Catalog.manual_control(part.kind) and part.channel > 0:
			part.set_control(lerpf(part.control_min,part.control_max,(clampf(float(channels[clampi(part.channel-1,0,channels.size()-1)]),-1,1)+1.0)*0.5) if part.kind != "button" else (part.control_max if float(channels[clampi(part.channel-1,0,channels.size()-1)])>0.5 else part.control_rest))
	for id in parts:
		var part = parts[id]
		part.signal_in = 0.0
		var sources: Array = inputs.get(id,[])
		if not sources.is_empty():
			part.signal_in = logic_value(sources[0],parts,inputs,logic_memo)
			for i in range(1,sources.size()):
				var value := logic_value(sources[i],parts,inputs,logic_memo)
				if absf(value)>absf(part.signal_in):
					part.signal_in = value
	if running:
		for part in parts.values():
			if part.kind == "counter":
				var high: bool = part.signal_in>0.5
				if high and not part.last_high:
					part.pulse_count = (part.pulse_count+1)%maxi(1,part.count_limit+1)
				part.last_high = high
			elif part.kind == "filter":
				part.filter_state = lerpf(part.filter_state,part.signal_in,1.0-exp(-delta/maxf(part.period,0.01)))
	for id in parts:
		var part = parts[id]
		# Non-electrical parts with no incoming wire cannot be a source.
		var source := supply(id,parts,wires,{}) if wires.has(id) or part.kind in ["battery","generator"] else -1
		part.power = 1.0 if source >= 0 and running and part.enabled else 0.0
		if part.channel > 0:
			part.live_input = float(channels[clampi(part.channel-1,0,channels.size()-1)])
		else:
			part.live_input = 1.0
		if inputs.has(id) and part.kind in ["motor","servo","thruster","piston","brake","clutch","led","pump","compressor","valve","hydraulic","pneumatic","gripper"]:
			part.live_input *= part.signal_in
		if source >= 0 and running and part.kind in ["motor","servo","lamp","thruster","piston","led","pump","compressor","gripper"] and part.enabled:
			powered[id] = true
			var battery = parts[source]
			if battery.kind in ["battery","generator"]:
				var volts: float = battery.voltage if battery.kind=="battery" else clampf(absf(battery.previous_rpm)*battery.voltage/120.0,0,48)
				var load: float = maxf(part.resistance,0.1)
				var path_resistance := 0.0
				var route: Array = wire_path(id,source,wires,{})
				for route_id in route:
					if parts[route_id].kind == "resistor":
						path_resistance += parts[route_id].resistance
					elif parts[route_id].kind == "diode":
						volts = maxf(0.0,volts-0.7)
				var amps: float = volts/(load+path_resistance)
				if part.kind != "lamp":
					amps *= absf(part.live_input)
				var tripped := false
				for route_id in route:
					var component = parts[route_id]
					if component.kind != "battery" and route_id != id:
						component.amps += amps
					if component.kind == "fuse" and component.amps > component.current_limit:
						component.enabled = false
						tripped = true
				if tripped:
					part.power = 0.0
					powered.erase(id)
				else:
					part.amps = amps
					part.measured_voltage = volts*load/(load+path_resistance)
					part.power = clampf(volts/12.0*load/(load+path_resistance),0.0,4.0)
					battery.amps += amps
					if battery.kind=="battery":
						battery.charge = maxf(0.0,battery.charge-volts*amps*delta)
			if part.kind == "led":
				part.power *= clampf(part.live_input,0,1)
		part.rpm = 0.0
		if part.screen != null and (not running or not inputs.has(id)):
			part.screen.text = "0 RPM"
	if not running:
		return
	var adapter = native_solver if native_enabled else null
	var started := Time.get_ticks_usec()
	if Circuit.solve(parts,terminals,delta,powered,adapter,native_workers):
		circuit_backend = "C++"
		circuit_participants = native_solver.participants
	circuit_usec = Time.get_ticks_usec()-started
	started = Time.get_ticks_usec()
	if Fluids.solve(parts,links,delta,running,adapter,native_workers):
		fluid_backend = "C++"
		fluid_participants = native_solver.participants
	fluid_usec = Time.get_ticks_usec()-started
	for part in parts.values():
		part.delivered_torque = 0.0
	started = Time.get_ticks_usec()
	solve_mechanical(parts,graph,powered)
	mechanical_usec = Time.get_ticks_usec()-started
	for part in parts.values():
		if part.kind in ["rack","crank"]:
			part.mechanism_phase = fposmod(part.mechanism_phase+part.rpm*TAU/60.0*delta,TAU)
			if part.kind=="crank":
				part.linear_position = sin(part.mechanism_phase)*part.crank_radius
			else:
				var pitch: float = 0.04
				if incoming.has(part.uid):
					var gear = parts[incoming[part.uid].a]
					pitch = gear.pitch_radius()
				part.linear_position = clampf(part.linear_position+part.rpm*TAU/60.0*pitch*delta,-part.linear_travel,part.linear_travel)
		if part.kind == "track":
			part.track_speed = part.rpm*TAU/60.0*0.31*part.scale_factor
			if not part.freeze and incoming.has(part.uid):
				apply_track_force(part)
		if part.kind == "wheel" and not part.freeze:
			var axis: Vector3 = part.global_basis.z.normalized()
			var wanted: float = part.rpm * TAU / 60.0
			if incoming.has(part.uid):
				var limit: float = minf(part.available_torque,150.0)
				var torque := clampf((wanted-part.angular_velocity.dot(axis))*6.0,-limit,limit)
				part.delivered_torque = absf(torque)
				part.apply_torque(axis*torque)
				reflect_load(part.uid,parts,incoming)
		if part.kind == "propeller" and not part.freeze:
			part.apply_central_force(part.global_basis.y.normalized()*clampf(part.rpm/120.0,-5.0,5.0)*part.thrust)
		if part.kind == "thruster" and not part.freeze:
			part.apply_central_force(part.global_basis.y.normalized()*part.live_input*part.power*part.thrust)
		if part.kind == "servo" and part.power > 0:
			part.servo_target = part.live_input*deg_to_rad(part.servo_range)
			part.servo_angle = move_toward(part.servo_angle,part.servo_target,delta*4.0)
		if part.kind == "sensor":
			var origin: Vector3 = part.global_position
			var query := PhysicsRayQueryParameters3D.create(origin,origin+part.global_basis.z*20.0)
			query.exclude = [part.get_rid()]
			var hit: Dictionary = part.get_world_3d().direct_space_state.intersect_ray(query)
			part.signal_value = 20.0 if hit.is_empty() else origin.distance_to(hit.position)
	for edge in links:
		if edge.kind == "signal":
			var source = parts[edge.a]
			var label = parts[edge.b].screen
			if label == null:
				continue
			if parts[edge.b].kind == "meter":
				label.text = "%.2f A" % source.amps
				continue
			if parts[edge.b].kind=="voltmeter":
				label.text = "%.2f V" % (source.voltage if source.kind=="battery" and source.enabled and source.charge>0 else source.measured_voltage)
				continue
			if parts[edge.b].kind=="torque_meter":
				label.text = "%.1f Nm" % source.available_torque
				continue
			match source.kind:
				"sensor": label.text = "%.2f m" % source.signal_value
				"battery": label.text = "%.0f%%" % (100.0*source.charge/maxf(source.capacity,1.0))
				"switch": label.text = "ON" if source.enabled else "OFF"
				"logic","timer","comparator","button": label.text = "ON" if logic_value(source.uid,parts,inputs,logic_memo)>0.5 else "OFF"
				"lever","pot","signal_math","filter","controller": label.text = "%.2f" % logic_value(source.uid,parts,inputs,logic_memo)
				"pwm": label.text = "ON" if logic_value(source.uid,parts,inputs,logic_memo)>0.5 else "OFF"
				"counter": label.text = "%d" % source.pulse_count
				"gauge","hydraulic","pneumatic": label.text = "%.0f kPa" % source.pressure
				"circuit_node","ground","capacitor": label.text = "%.2f V" % source.measured_voltage
				"speed_sensor": label.text = "%.1f m/s" % source.linear_velocity.length()
				"accel_sensor","gyro_sensor","altitude_sensor","water_sensor": label.text = "%.2f %s" % [source.signal_value,Catalog.sensor_unit(source.kind)]
				"strut": label.text = "%.0f mm" % (source.suspension_compression*1000)
				"tilt_sensor": label.text = "%.0f°" % rad_to_deg(acos(clampf(source.global_basis.y.dot(Vector3.UP),-1,1)))
				_: label.text = "%d RPM" % roundi(source.rpm)
		elif edge.kind=="winch_cable":
			if not segmented_active.has(edge.a):
				update_winch(parts[edge.a],parts[edge.b],edge,delta,parts)
		elif edge.kind == "linear_drive":
			var mechanism = parts[edge.a]
			var load_part = parts[edge.b]
			var axis: Vector3 = mechanism.global_basis.z.normalized()
			var desired: float = float(edge.length)+mechanism.linear_position
			var relative_position: float = (load_part.global_position-mechanism.global_position).dot(axis)
			var relative_speed: float = (load_part.linear_velocity-mechanism.linear_velocity).dot(axis)
			var force := axis*clampf((desired-relative_position)*160.0-relative_speed*10.0,-mechanism.thrust,mechanism.thrust)
			if not load_part.freeze:
				load_part.apply_central_force(force)
			if not mechanism.freeze:
				mechanism.apply_central_force(-force)
		elif edge.kind=="suspension":
			Suspension.tick(parts[edge.a],parts[edge.b],edge)
		elif edge.kind in ["rope","spring","actuator","damper"]:
			var a = parts[edge.a]
			var b = parts[edge.b]
			var direction: Vector3 = b.position - a.position
			var distance := direction.length()
			var rest: float = edge.length
			if edge.kind == "actuator":
				rest = maxf(0.25,rest+float(a.live_input)*float(a.power)*0.7)
			if distance > 0.001 and (edge.kind != "rope" or distance > rest):
				var axis := direction / distance
				var relative_speed: float = (b.linear_velocity - a.linear_velocity).dot(axis)
				var stiffness: float = a.spring_rate if edge.kind=="damper" else 100.0
				var damping: float = a.damping if edge.kind=="damper" else 6.0
				var force := axis * clampf((distance-rest)*stiffness + relative_speed*damping,0.0 if edge.kind == "rope" else -250.0,250.0)
				if not a.freeze:
					a.apply_central_force(force)
				if not b.freeze:
					b.apply_central_force(-force)

# Snapshot and apply on the scene thread. Native workers only receive numbers.
func solve_mechanical(parts: Dictionary,graph: Dictionary,powered: Dictionary) -> void:
	mechanical_backend = "GDScript"
	mechanical_participants = 0
	var incoming: Dictionary = graph.incoming
	var ring_inputs: Dictionary = graph.ring_inputs
	var diff_outputs: Dictionary = graph.diff_outputs
	var branch_count: Dictionary = graph.branches
	if native_enabled and native_mechanical(parts,incoming,ring_inputs,diff_outputs,branch_count,powered):
		mechanical_backend = "Inativo" if native_ids.is_empty() else "C++"
		mechanical_participants = 0 if native_ids.is_empty() else native_solver.participants
		return
	var memo := {}
	for id in parts:
		parts[id].rpm = speed(id,parts,incoming,powered,memo,ring_inputs,diff_outputs)
	var torque_memo := {}
	for id in parts:
		parts[id].available_torque = torque_budget(id,parts,incoming,ring_inputs,branch_count,torque_memo)

func native_mechanical(parts: Dictionary,incoming: Dictionary,ring_inputs: Dictionary,diff_outputs: Dictionary,branches: Dictionary,powered: Dictionary) -> bool:
	if not native_solver.available():
		return false
	# Only nodes with dependencies or independent rotational state enter the ABI.
	# Branches include sources of every DRIVE edge, including planetary rings.
	var ids: Array = []
	for id in parts:
		var part = parts[id]
		if incoming.has(id) or ring_inputs.has(id) or branches.has(id) or part.kind in ["planetary","flywheel"] or (part.kind=="motor" and powered.has(id)):
			ids.append(id)
	if ids!=native_ids:
		native_ids = ids
		native_index.clear()
		for i in ids.size():
			native_index[ids[i]] = i
		native_indices.resize(ids.size()*5)
		native_values.resize(ids.size()*9)
	for i in ids.size():
		var id = ids[i]
		var part = parts[id]
		var edge: Dictionary = incoming.get(id,{})
		var ring: Dictionary = ring_inputs.get(id,{})
		var parent_index: int = native_index.get(edge.get("a",-1),-1)
		var ring_index: int = native_index.get(ring.get("a",-1),-1)
		if (not edge.is_empty() and parent_index<0) or (not ring.is_empty() and ring_index<0):
			return false
		var flags := 0
		var base := 0.0
		var torque := 0.0
		if part.kind=="motor":
			if powered.has(id):
				base = part.target_rpm*part.live_input*part.power*part.speed_factor
				# A motor's powered RPM takes precedence over an input.
				if parent_index>=0:
					return false
			if part.enabled:
				flags |= 1
				torque = part.motor_torque*clampf(part.power,0,4)*absf(part.live_input)
		if part.kind=="planetary":
			flags |= 2
		if part.kind=="flywheel":
			flags |= 4
		var ratio := 1.0
		var diff_sign := 0
		if parent_index>=0:
			var source = parts[edge.a]
			if edge.kind in ["diff_left","diff_right"]:
				diff_sign = 1 if edge.kind=="diff_left" else -1
			if edge.kind in ["gear","belt","cross_belt","chain"] and source.kind in ["gear","sprocket","pulley"] and part.kind in ["gear","sprocket","pulley"]:
				ratio *= source.pitch_radius()/maxf(part.pitch_radius(),0.01)
			if edge.kind in ["gear","cross_belt","bevel_drive"]:
				ratio *= -1.0
			if edge.kind=="bevel_drive":
				ratio *= float(source.teeth)*source.scale_factor/maxf(1.0,float(part.teeth)*part.scale_factor)
			if edge.kind=="worm_drive":
				ratio *= float(source.worm_starts)/maxf(1.0,float(part.teeth))
			if part.kind=="gearbox":
				ratio *= part.gear_ratio
			if part.kind=="brake":
				ratio *= 1.0-clampf(absf(part.live_input),0,1)
			if part.kind=="clutch" and (not part.enabled or absf(part.live_input)<0.1):
				ratio = 0.0
		var wheel_delta := 0.0
		var ports: Dictionary = diff_outputs.get(id,{})
		if ports.has("diff_left") and ports.has("diff_right"):
			var left = parts[ports.diff_left]
			var right = parts[ports.diff_right]
			if left.kind=="wheel" and right.kind=="wheel" and not left.freeze and not right.freeze:
				wheel_delta = left.angular_velocity.dot(left.global_basis.z)*60.0/TAU-right.angular_velocity.dot(right.global_basis.z)*60.0/TAU
		native_indices[i*5] = parent_index
		native_indices[i*5+1] = ring_index
		native_indices[i*5+2] = diff_sign
		native_indices[i*5+3] = flags
		native_indices[i*5+4] = maxi(1,int(branches.get(id,1)))
		native_values[i*9] = base
		native_values[i*9+1] = ratio
		native_values[i*9+2] = part.previous_rpm
		native_values[i*9+3] = part.sun_teeth
		native_values[i*9+4] = part.ring_teeth
		native_values[i*9+5] = part.diff_bias
		native_values[i*9+6] = wheel_delta
		native_values[i*9+7] = torque
		native_values[i*9+8] = part.mechanical_efficiency
	var result := PackedFloat64Array()
	if not ids.is_empty():
		result = native_solver.mechanical_step(native_indices,native_values,native_workers)
		if result.size()!=ids.size()*4:
			return false
	# Commit only after a valid result. Omitted nodes have no incoming RPM or torque.
	for id in parts:
		if not native_index.has(id):
			parts[id].rpm = 0.0
			parts[id].available_torque = 0.0
	for i in ids.size():
		var part = parts[ids[i]]
		part.rpm = result[i*4]
		part.available_torque = result[i*4+1]
		if part.kind=="planetary":
			part.sun_rpm = result[i*4+2]
			part.ring_rpm = result[i*4+3]
	return true

func speed(id: int, parts: Dictionary, incoming: Dictionary, powered: Dictionary, memo: Dictionary, ring_inputs: Dictionary = {}, diff_outputs: Dictionary = {}) -> float:
	if memo.has(id):
		return memo[id]
	var part = parts[id]
	var value := 0.0
	if part.kind == "motor" and powered.has(id):
		value = part.target_rpm * part.live_input * part.power * part.speed_factor
	elif incoming.has(id):
		var edge: Dictionary = incoming[id]
		var source = parts[edge.a]
		value = speed(edge.a,parts,incoming,powered,memo,ring_inputs,diff_outputs)
		if edge.kind in ["diff_left","diff_right"]:
			var offset: float = differential_offset(source,parts,diff_outputs,value)
			value += offset if edge.kind=="diff_left" else -offset
		if edge.kind in ["gear","belt","cross_belt","chain"] and source.kind in ["gear","sprocket","pulley"] and part.kind in ["gear","sprocket","pulley"]:
			var source_radius: float = source.pitch_radius()
			var target_radius: float = part.pitch_radius()
			value *= source_radius/maxf(target_radius,0.01)
		if edge.kind in ["gear","cross_belt","bevel_drive"]:
			value *= -1.0
		if edge.kind=="bevel_drive":
			value *= float(source.teeth)*source.scale_factor/maxf(1.0,float(part.teeth)*part.scale_factor)
		if edge.kind=="worm_drive":
			value *= float(source.worm_starts)/maxf(1.0,float(part.teeth))
		if part.kind == "gearbox":
			value *= part.gear_ratio
		if part.kind == "brake":
			value *= 1.0-clampf(absf(part.live_input),0,1)
		if part.kind == "clutch" and (not part.enabled or absf(part.live_input)<0.1):
			value = 0.0
	if part.kind == "planetary":
		part.sun_rpm = value
		var ring_edge: Dictionary = ring_inputs.get(id,{})
		part.ring_rpm = speed(ring_edge.a,parts,incoming,powered,memo,ring_inputs,diff_outputs) if not ring_edge.is_empty() else 0.0
		value = (part.sun_rpm*part.sun_teeth+part.ring_rpm*part.ring_teeth)/float(part.sun_teeth+part.ring_teeth)
	if part.kind == "flywheel":
		value = move_toward(part.previous_rpm,value,1.67)
	memo[id] = value
	return value

func wire_path(id: int, source: int, wires: Dictionary, seen: Dictionary) -> Array:
	if id == source:
		return [id]
	if seen.has(id):
		return []
	seen[id] = true
	for parent in wires.get(id,[]):
		var path := wire_path(parent,source,wires,seen)
		if not path.is_empty():
			path.append(id)
			return path
	return []

func apply_track_force(part) -> void:
	var up: Vector3 = part.global_basis.y.normalized()
	var forward: Vector3 = -part.global_basis.z.normalized()
	var origin: Vector3 = part.global_position
	var ray := PhysicsRayQueryParameters3D.create(origin,origin-up*0.48*part.scale_factor)
	ray.exclude = [part.get_rid()]
	var hit: Dictionary = part.get_world_3d().direct_space_state.intersect_ray(ray)
	if hit.is_empty():
		return
	var normal: Vector3 = hit.normal
	forward = (forward-normal*forward.dot(normal)).normalized()
	if forward.length_squared()<0.01:
		return
	var relative: float = part.linear_velocity.dot(forward)
	var force_limit: float = minf(part.thrust,part.available_torque/maxf(0.05,0.31*part.scale_factor))
	var force := forward*clampf((part.track_speed-relative)*part.mass*8.0,-force_limit,force_limit)
	part.apply_force(force,hit.position-origin)
	if hit.collider is RigidBody3D and not hit.collider.freeze:
		hit.collider.apply_force(-force,hit.position-hit.collider.global_position)

func differential_offset(part,parts: Dictionary,outputs: Dictionary,input_rpm: float) -> float:
	# Cinemática: média das duas saídas = entrada. Bias manual soma/subtrai.
	# Quando há duas rodas livres, usa diferença medida de rotação como realimentação.
	var ports: Dictionary = outputs.get(part.uid,{})
	var bias: float = clampf(part.diff_bias,-1,1)
	if ports.has("diff_left") and ports.has("diff_right"):
		var left = parts[ports.diff_left]
		var right = parts[ports.diff_right]
		if left.kind=="wheel" and right.kind=="wheel" and not left.freeze and not right.freeze:
			var left_rpm: float = left.angular_velocity.dot(left.global_basis.z)*60.0/TAU
			var right_rpm: float = right.angular_velocity.dot(right.global_basis.z)*60.0/TAU
			bias = clampf(bias+(left_rpm-right_rpm)/maxf(absf(input_rpm)*2.0,1.0)*0.5,-1,1)
	return absf(input_rpm)*bias

func torque_budget(id: int,parts: Dictionary,incoming: Dictionary,ring_inputs: Dictionary,branches: Dictionary,memo: Dictionary) -> float:
	if memo.has(id):
		return memo[id]
	var part = parts[id]
	var value := 0.0
	if part.kind=="motor" and part.enabled and absf(part.rpm)>0.001:
		value = part.motor_torque*clampf(part.power,0,4)*absf(part.live_input)
	else:
		var watts := 0.0
		for edge in [incoming.get(id,{}),ring_inputs.get(id,{})]:
			if edge.is_empty():
				continue
			var source = parts[edge.a]
			var torque := torque_budget(int(edge.a),parts,incoming,ring_inputs,branches,memo)
			watts += torque*absf(source.rpm)/maxi(1,int(branches.get(edge.a,1)))
		if absf(part.rpm)>0.001:
			value = watts/absf(part.rpm)*part.mechanical_efficiency
	memo[id] = clampf(value,0,1500)
	return memo[id]

func reflect_load(id: int,parts: Dictionary,incoming: Dictionary) -> void:
	var leaf = parts[id]
	var fraction := clampf(float(leaf.delivered_torque)/maxf(0.001,float(leaf.available_torque)),0,1)
	var current := id
	for i in parts.size():
		var part = parts[current]
		if part.kind=="motor":
			part.load_fraction = maxf(part.load_fraction,fraction)
			return
		if not incoming.has(current):
			return
		current = int(incoming[current].a)

func cable_route(a,b,parts: Dictionary) -> Array:
	var route: Array = [a]
	for edge in links:
		if edge.kind=="winch_guide" and edge.a==a.uid and parts.has(edge.b) and edge.b!=b.uid:
			route.append(parts[edge.b])
	route.append(b)
	return route

static func route_length(route: Array) -> float:
	var length := 0.0
	for i in range(1,route.size()):
		length += route[i-1].global_position.distance_to(route[i].global_position)
	return length

func update_winch(a,b,edge: Dictionary,delta: float,parts: Dictionary = {}) -> void:
	var route := cable_route(a,b,parts)
	var distance := route_length(route)
	var radius: float = maxf(0.03,a.drum_radius*a.scale_factor)
	if distance<0.001:
		return
	if bool(edge.get("route_pending",false)):
		edge.length = clampf(distance,a.cable_min,a.cable_max)
		edge.route_pending = false
	var length := clampf(float(edge.length),a.cable_min,a.cable_max)
	var motor_limit: float = minf(a.cable_strength,a.available_torque/radius)
	var powered: bool = a.enabled and absf(a.rpm)>0.1 and motor_limit>0
	var speed := 0.0
	var axes: Array[Vector3] = []
	for i in range(1,route.size()):
		var axis: Vector3 = (route[i].global_position-route[i-1].global_position).normalized()
		axes.append(axis)
		speed += (route[i].linear_velocity-route[i-1].linear_velocity).dot(axis)
	var estimated := maxf(0,(distance-length)*220.0+speed*15.0)
	if powered:
		var travel: float = a.rpm*TAU/60.0*radius*delta
		if travel<0 or estimated<motor_limit:
			length = clampf(length-travel,a.cable_min,a.cable_max)
	elif not a.cable_brake:
		length = clampf(maxf(length,distance),a.cable_min,a.cable_max)
	edge.length = length
	a.cable_length = length
	var limit: float = motor_limit if powered and not a.cable_brake else a.cable_strength
	if not powered and not a.cable_brake:
		limit = 0.0
	var tension := clampf((distance-length)*220.0+speed*15.0,0,limit) if distance>length else 0.0
	a.cable_tension = tension
	for i in axes.size():
		if not route[i].freeze:
			route[i].apply_central_force(axes[i]*tension)
		if not route[i+1].freeze:
			route[i+1].apply_central_force(-axes[i]*tension)

func remove_connection(index: int) -> bool:
	if index<0 or index>=links.size():
		return false
	var edge: Dictionary = links[index]
	links.remove_at(index)
	if edge.kind=="winch_guide":
		mark_route_pending(int(edge.a))
	return true

func mark_route_pending(id: int) -> void:
	for edge in links:
		if edge.kind=="winch_cable" and edge.a==id:
			edge.route_pending = true

func move_guide(index: int,direction: int) -> bool:
	if index<0 or index>=links.size() or direction==0:
		return false
	var edge: Dictionary = links[index]
	if edge.kind!="winch_guide":
		return false
	var step := 1 if direction>0 else -1
	var i := index+step
	while i>=0 and i<links.size():
		if links[i].kind=="winch_guide" and links[i].a==edge.a:
			var other: Dictionary = links[i]
			links[i] = edge
			links[index] = other
			mark_route_pending(int(edge.a))
			return true
		i += step
	return false

func connected_ids(seeds: Array,mechanical_only: bool = false) -> Dictionary:
	var adjacency := {}
	for edge in links:
		if mechanical_only and not (edge.kind in DRIVE or edge.kind in ["weld","hinge","pin","slider","spring","rope","physical_rope","actuator","damper","linear_drive","servo_joint","winch_cable","winch_guide","fluid_actuator","suspension"]):
			continue
		if not adjacency.has(edge.a):
			adjacency[edge.a] = []
		if not adjacency.has(edge.b):
			adjacency[edge.b] = []
		adjacency[edge.a].append(edge.b)
		adjacency[edge.b].append(edge.a)
	var result := {}
	var queue: Array = []
	for id in seeds:
		if not result.has(id):
			result[id] = true
			queue.append(id)
	var cursor := 0
	while cursor<queue.size():
		for other in adjacency.get(queue[cursor],[]):
			if not result.has(other):
				result[other] = true
				queue.append(other)
		cursor += 1
	return result
