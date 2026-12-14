extends RefCounted
## Modelo inicial de transmissão ideal, sem contato entre dentes ou torque sob carga.
## Cada componente tem no máximo uma entrada de transmissão. Ciclos são rejeitados.
const Catalog = preload("res://src/catalog.gd")
const DRIVE = ["gear", "belt", "chain", "shaft"]
var links: Array[Dictionary] = []

func connect_parts(a, b, kind: String) -> String:
	if a == b:
		return "Escolha duas peças diferentes."
	for edge in links:
		if edge.a == a.uid and edge.b == b.uid and edge.kind == kind:
			return "Conexão já existe."
	if kind == "wire":
		if not a.kind in ["battery","switch","generator"] or not b.kind in ["motor","switch","lamp","servo","thruster","piston"]:
			return "Cabo: fonte/interruptor → consumidor."
		if wire_reaches(b.uid,a.uid,{}):
			return "Ciclo elétrico não suportado neste modelo."
	elif kind in DRIVE:
		if not Catalog.rotor(a.kind) or not Catalog.rotor(b.kind) or b.kind in ["motor","servo"]:
			return "Transmissão: motor/engrenagem → engrenagem/hélice."
		if kind == "gear" and (not a.kind in ["gear","sprocket"] or not b.kind in ["gear","sprocket"]):
			return "Engrenamento: duas engrenagens."
		for edge in links:
			if edge.kind in DRIVE and edge.b == b.uid:
				return "Esta peça já tem uma entrada mecânica."
		if reaches(b.uid, a.uid, {}):
			return "Ciclo de transmissão não permitido nesta versão."
	elif kind == "signal":
		if not (Catalog.rotor(a.kind) or a.kind in ["sensor","battery","switch"]) or b.kind != "display":
			return "Sinal: sensor, rotor, bateria ou interruptor → display."
		for edge in links:
			if edge.kind == "signal" and edge.b == b.uid:
				return "Display já conectado."
	elif kind not in ["rope","spring","weld","hinge","pin","slider","actuator"]:
		return "Conexão inválida."
	links.append({"a":a.uid,"b":b.uid,"kind":kind,"length":maxf(0.25,a.position.distance_to(b.position))})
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
	for i in range(links.size()-1,-1,-1):
		if links[i].a == id or links[i].b == id:
			links.remove_at(i)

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

func supply(id: int, parts: Dictionary, wires: Dictionary, seen: Dictionary) -> int:
	if seen.has(id):
		return -1
	seen[id] = true
	var part = parts[id]
	if part.kind == "battery" and part.enabled and part.charge > 0.0:
		return id
	if part.kind == "generator" and absf(part.rpm) > 10.0:
		return id
	if part.kind == "switch" and not part.enabled:
		return -1
	for source in wires.get(id,[]):
		var result := supply(source,parts,wires,seen)
		if result >= 0:
			return result
	return -1

func solve(parts: Dictionary, running: bool, delta: float = 0.0166667, channels: Array = [0.0,0.0,0.0,0.0]) -> void:
	var incoming := {}
	var powered := {}
	var wires := {}
	for edge in links:
		if edge.kind == "wire":
			if not wires.has(edge.b):
				wires[edge.b] = []
			wires[edge.b].append(edge.a)
		elif edge.kind in DRIVE:
			incoming[edge.b] = edge
	for id in parts:
		var part = parts[id]
		var source := supply(id,parts,wires,{})
		part.power = 1.0 if source >= 0 and running and part.enabled else 0.0
		if part.channel > 0:
			part.live_input = float(channels[clampi(part.channel-1,0,3)])
		else:
			part.live_input = 1.0
		if source >= 0 and running and part.kind in ["motor","servo","lamp","thruster","piston"] and part.enabled:
			powered[id] = true
			var battery = parts[source]
			if battery.kind == "battery":
				var watts := 3.0 if part.kind == "lamp" else 15.0 + 45.0*absf(part.live_input)
				battery.charge = maxf(0.0,battery.charge-watts*delta)
		part.rpm = 0.0
		if part.screen != null:
			part.screen.text = "0 RPM"
	if not running:
		return
	var memo := {}
	for id in parts:
		parts[id].rpm = speed(id, parts, incoming, powered, memo)
	for part in parts.values():
		if part.kind == "wheel" and not part.freeze:
			var axis: Vector3 = part.global_basis.z.normalized()
			var wanted: float = part.rpm * TAU / 60.0
			if incoming.has(part.uid):
				part.apply_torque(axis * clampf((wanted-part.angular_velocity.dot(axis))*6.0,-80.0,80.0))
		if part.kind == "propeller" and not part.freeze:
			part.apply_central_force(part.global_basis.y.normalized()*clampf(part.rpm/120.0,-5.0,5.0)*part.thrust)
		if part.kind == "thruster" and not part.freeze:
			part.apply_central_force(part.global_basis.y.normalized()*part.live_input*part.power*part.thrust)
		if part.kind == "servo" and part.power > 0:
			part.servo_angle = move_toward(part.servo_angle,part.live_input*PI/2.0,delta*4.0)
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
			match source.kind:
				"sensor": label.text = "%.2f m" % source.signal_value
				"battery": label.text = "%.0f%%" % (100.0*source.charge/maxf(source.capacity,1.0))
				"switch": label.text = "ON" if source.enabled else "OFF"
				_: label.text = "%d RPM" % roundi(source.rpm)
		elif edge.kind in ["rope","spring","actuator"]:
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
				var force := axis * clampf((distance-rest)*100.0 + relative_speed*6.0,0.0 if edge.kind == "rope" else -250.0,250.0)
				if not a.freeze:
					a.apply_central_force(force)
				if not b.freeze:
					b.apply_central_force(-force)

func speed(id: int, parts: Dictionary, incoming: Dictionary, powered: Dictionary, memo: Dictionary) -> float:
	if memo.has(id):
		return memo[id]
	var part = parts[id]
	var value := 0.0
	if part.kind == "motor" and powered.has(id):
		value = part.target_rpm * part.live_input
	elif incoming.has(id):
		var edge: Dictionary = incoming[id]
		var source = parts[edge.a]
		value = speed(edge.a,parts,incoming,powered,memo)
		if edge.kind in ["gear","belt","chain"] and source.kind in ["gear","sprocket","pulley"] and part.kind in ["gear","sprocket","pulley"]:
			value *= float(source.teeth) / float(part.teeth)
		if edge.kind == "gear":
			value *= -1.0
	memo[id] = value
	return value
