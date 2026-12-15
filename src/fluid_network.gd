extends RefCounted
const KINDS = ["reservoir","air_tank","pump","compressor","valve","hydraulic","pneumatic","gauge"]
# ABI order is independent of the editor catalog.
const NATIVE_KINDS = ["reservoir","pump","compressor","air_tank","valve","hydraulic","pneumatic","gauge"]
const SOURCES = ["pump","compressor","air_tank","valve"]
const TARGETS = ["air_tank","valve","hydraulic","pneumatic","gauge"]

static func medium(part) -> String:
	return part.fluid_medium

static func validate(a,b,kind: String,links: Array) -> String:
	if kind == "fluid_actuator":
		if not a.kind in ["hydraulic","pneumatic"]:
			return "Escolha um cilindro e a peça que ele movimentará."
		for edge in links:
			if edge.kind == kind and edge.a == a.uid:
				return "O cilindro já tem uma peça acionada."
		return ""
	if a.kind == "reservoir" and b.kind == "pump":
		pass
	elif not a.kind in SOURCES or not b.kind in TARGETS:
		return "Mangueira: fonte → válvula, reservatório de ar, cilindro ou manômetro."
	if medium(a) != medium(b):
		return "Não misture ar e óleo. Ajuste o tipo da válvula/manômetro."
	for edge in links:
		if edge.kind == "hose" and edge.b == b.uid:
			return "A peça já possui uma entrada de fluido."
	var pending := [b.uid]
	var seen := {}
	while not pending.is_empty():
		var id = pending.pop_back()
		if id == a.uid:
			return "Ciclo de mangueira não permitido neste modelo."
		if seen.has(id):
			continue
		seen[id] = true
		for edge in links:
			if edge.kind == "hose" and edge.a == id:
				pending.append(edge.b)
	return ""

static func supply(id: int,parts: Dictionary,incoming: Dictionary,memo: Dictionary) -> Vector2:
	if memo.has(id):
		return memo[id]
	var part = parts[id]
	var result := Vector2.ZERO
	var parent := int(incoming.get(id,-1))
	var upstream := Vector2.ZERO
	if parent>=0 and parts.has(parent):
		upstream = supply(parent,parts,incoming,memo)
	if part.enabled:
		match part.kind:
			"reservoir":
				if part.fluid_volume>0.001:
					result = Vector2(0.01,part.flow_limit)
			"pump":
				if parent>=0 and parts[parent].kind=="reservoir" and upstream.y>0 and part.power>0:
					var command := clampf(absf(part.live_input)*part.power,0,1)
					result = Vector2(part.pressure_limit*command,minf(part.flow_limit,upstream.y)*command)
			"compressor":
				var command := clampf(absf(part.live_input)*part.power,0,1)
				result = Vector2(part.pressure_limit*command,part.flow_limit*command)
			"air_tank":
				result = Vector2(part.pressure,part.flow_limit if part.pressure>0.001 else 0.0)
			"valve":
				var opening := clampf(absf(part.live_input),0,1)
				result = Vector2(upstream.x*opening,minf(upstream.y,part.flow_limit)*opening)
			"hydraulic","pneumatic","gauge":
				result = upstream
	memo[id] = result
	return result

static func root_source(id: int,parts: Dictionary,incoming: Dictionary) -> int:
	var current := id
	for i in parts.size():
		if parts[current].kind in ["air_tank","pump","compressor"]:
			return current
		if not incoming.has(current):
			return -1
		current = int(incoming[current])
	return -1

static func solve(parts: Dictionary,links: Array,delta: float,running: bool,native = null,workers: int = 1) -> bool:
	var incoming := {}
	var actuators := {}
	for edge in links:
		if edge.kind == "hose":
			incoming[edge.b] = edge.a
		elif edge.kind == "fluid_actuator":
			actuators[edge.a] = edge
	if not running:
		return false
	if native!=null and solve_native(parts,incoming,actuators,delta,native,workers):
		return true
	var memo := {}
	for id in parts:
		var part = parts[id]
		if not part.kind in KINDS:
			continue
		if part.kind == "air_tank":
			var parent := int(incoming.get(id,-1))
			if parent>=0 and part.enabled:
				var source := supply(parent,parts,incoming,memo)
				if source.x>part.pressure:
					part.fluid_volume = minf(part.fluid_capacity,part.fluid_volume+source.y*delta)
			part.pressure = part.pressure_limit*part.fluid_volume/maxf(part.fluid_capacity,0.001)
			memo.erase(id)
	# Share each source's available flow across cylinders. Gauges are zero-flow probes.
	memo.clear()
	var demand := {}
	for id in actuators:
		var root := root_source(id,parts,incoming)
		if root>=0:
			demand[root] = int(demand.get(root,0))+1
	var consumption := {}
	for id in parts:
		var part = parts[id]
		if not part.kind in KINDS:
			continue
		var state := supply(id,parts,incoming,memo)
		part.pressure = state.x
		if part.kind == "gauge":
			if part.screen!=null:
				part.screen.text = "%.0f kPa" % state.x
			continue
		if not part.kind in ["hydraulic","pneumatic"]:
			continue
		part.fluid_force = 0.0
		if not actuators.has(id):
			continue
		var edge: Dictionary = actuators[id]
		var other = parts[edge.b]
		var axis: Vector3 = other.global_position-part.global_position
		var distance := axis.length()
		if distance<0.001:
			continue
		axis /= distance
		var root := root_source(id,parts,incoming)
		var flow := state.y/maxi(1,int(demand.get(root,1)))
		var old: float = part.extension
		var target: float = part.stroke if state.x>0.01 and part.live_input>0 else 0.0
		var rate := flow*0.001/maxf(part.piston_area,0.0001) if state.x>0.01 else 0.35
		part.extension = move_toward(old,target,rate*delta)
		var used: float = absf(part.extension-old)*float(part.piston_area)*1000.0
		if root>=0:
			consumption[root] = float(consumption.get(root,0))+used
		var desired: float = float(edge.length)+part.extension
		var relative: float = (other.linear_velocity-part.linear_velocity).dot(axis)
		var limit := minf(part.thrust,state.x*1000.0*part.piston_area) if state.x>0.01 else minf(part.thrust,20.0)
		var stiffness := 350.0 if part.kind=="hydraulic" else 120.0
		var force := clampf((desired-distance)*stiffness-relative*8.0,-limit,limit)
		part.fluid_force = force
		if not part.freeze:
			part.apply_central_force(-axis*force)
		if not other.freeze:
			other.apply_central_force(axis*force)
	for root in consumption:
		var source = parts[root]
		if source.kind=="air_tank":
			source.fluid_volume = maxf(0.0,source.fluid_volume-float(consumption[root]))
			source.pressure = source.pressure_limit*source.fluid_volume/maxf(source.fluid_capacity,0.001)
		# Oil returns to the reservoir implicitly; fluid volume is not consumed by cycling.
	return false

static func solve_native(parts: Dictionary,incoming: Dictionary,actuators: Dictionary,delta: float,native,workers: int) -> bool:
	var ids: Array = []
	var index := {}
	for id in parts:
		if parts[id].kind in KINDS:
			index[id] = ids.size()
			ids.append(id)
	if ids.is_empty():
		return false
	var indices := PackedInt32Array()
	var values := PackedFloat64Array()
	indices.resize(ids.size()*3)
	values.resize(ids.size()*10)
	for i in ids.size():
		var id = ids[i]
		var part = parts[id]
		var parent: int = index.get(incoming.get(id,-1),-1)
		if incoming.has(id) and parent<0:
			return false
		var flags := 1 if part.enabled else 0
		if actuators.has(id):
			flags |= 2
			if not parts.has(actuators[id].b):
				return false
			var other = parts[actuators[id].b]
			if other.global_position.distance_to(part.global_position)>=0.001:
				flags |= 4
		indices[i*3] = parent
		indices[i*3+1] = NATIVE_KINDS.find(part.kind)
		indices[i*3+2] = flags
		values[i*10] = part.fluid_volume
		values[i*10+1] = part.fluid_capacity
		values[i*10+2] = part.pressure
		values[i*10+3] = part.pressure_limit
		values[i*10+4] = part.flow_limit
		values[i*10+5] = part.power
		values[i*10+6] = part.live_input
		values[i*10+7] = part.extension
		values[i*10+8] = part.stroke
		values[i*10+9] = part.piston_area
	var result: PackedFloat64Array = native.fluid_step(indices,values,delta,workers)
	if result.size()!=ids.size()*3:
		return false
	for i in ids.size():
		var id = ids[i]
		var part = parts[id]
		part.pressure = result[i*3]
		part.fluid_volume = result[i*3+1]
		part.extension = result[i*3+2]
		if part.kind=="gauge":
			if part.screen!=null:
				part.screen.text = "%.0f kPa" % part.pressure
			continue
		if not part.kind in ["hydraulic","pneumatic"]:
			continue
		part.fluid_force = 0.0
		if not actuators.has(id):
			continue
		var edge: Dictionary = actuators[id]
		var other = parts[edge.b]
		var axis: Vector3 = other.global_position-part.global_position
		var distance := axis.length()
		if distance<0.001:
			continue
		axis /= distance
		var desired: float = float(edge.length)+part.extension
		var relative: float = (other.linear_velocity-part.linear_velocity).dot(axis)
		var limit := minf(part.thrust,part.pressure*1000.0*part.piston_area) if part.pressure>0.01 else minf(part.thrust,20.0)
		var stiffness := 350.0 if part.kind=="hydraulic" else 120.0
		var force := clampf((desired-distance)*stiffness-relative*8.0,-limit,limit)
		part.fluid_force = force
		if not part.freeze:
			part.apply_central_force(-axis*force)
		if not other.freeze:
			other.apply_central_force(axis*force)
	return true
