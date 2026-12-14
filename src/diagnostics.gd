extends RefCounted
const Circuit = preload("res://src/circuit.gd")
const Catalog = preload("res://src/catalog.gd")
const Network = preload("res://src/network.gd")

static func inspect(parts: Dictionary,links: Array,running: bool) -> Dictionary:
	var connected := {}
	var incoming := {}
	var supply := {}
	var hoses := {}
	var joints := {}
	var warnings: Array[String] = []
	var terminals := Circuit.terminals(links)
	for edge in links:
		connected[edge.a] = true
		connected[edge.b] = true
		if edge.kind in Network.DRIVE:
			incoming[edge.b] = true
		elif edge.kind=="wire":
			supply[edge.b] = true
		elif edge.kind=="hose":
			hoses[edge.b] = true
		elif edge.kind in ["weld","pin","hinge","slider","servo_joint","fluid_actuator"]:
			joints[edge.a] = true
			joints[edge.b] = true
	var node_ids := {}
	var grounds := 0
	var total_current := 0.0
	var total_watts := 0.0
	var dynamic_count := 0
	var isolated_count := 0
	for id in parts:
		var part = parts[id]
		var name: String = part.part_name if not part.part_name.is_empty() else Catalog.ITEMS[part.kind].name
		var prefix := "#%d %s: " % [id,name]
		if not part.anchored:
			dynamic_count += 1
		if not connected.has(id):
			isolated_count += 1
		if terminals.has(id):
			var pair: Dictionary = terminals[id]
			for node_id in pair.values():
				node_ids[node_id] = true
			if pair.size()!=2:
				warnings.append(prefix+"terminal elétrico ausente.")
			elif pair.terminal_p==pair.terminal_n:
				warnings.append(prefix+"dois terminais no mesmo nó.")
		if part.kind in Circuit.LOADS and not supply.has(id) and not terminals.has(id):
			warnings.append(prefix+"sem alimentação elétrica.")
		if part.kind in ["wheel","track","propeller"] and not incoming.has(id):
			warnings.append(prefix+"sem transmissão (pode estar livre de propósito).")
		if part.kind in ["hydraulic","pneumatic","pump"] and not hoses.has(id):
			warnings.append(prefix+"sem entrada de fluido.")
		if part.kind=="fuse" and not part.enabled:
			warnings.append(prefix+"fusível aberto.")
		if part.kind=="controller" and not part.program_error.is_empty():
			warnings.append(prefix+part.program_error)
		if running and part.kind in ["battery","generator"]:
			total_current += part.amps
			total_watts += part.amps*part.voltage
		if running and part.kind in Circuit.LOADS and part.enabled and part.power<=0 and absf(part.live_input)>0.05 and (supply.has(id) or terminals.has(id)):
			warnings.append(prefix+"comando ativo, sem potência.")
	for id in node_ids:
		if parts.has(id) and parts[id].kind=="ground":
			grounds += 1
	if node_ids.size()>Circuit.MAX_NODES:
		warnings.append("Circuito excede o limite de %d nós." % Circuit.MAX_NODES)
	if not node_ids.is_empty() and grounds==0:
		warnings.append("Circuito sem referência de terra; tensões absolutas podem flutuar.")
	return {"parts":parts.size(),"connections":links.size(),"dynamic":dynamic_count,"isolated":isolated_count,"nodes":node_ids.size(),"current":total_current,"watts":total_watts,"warnings":warnings}
