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
		if a.kind != "battery" or b.kind != "motor":
			return "Cabo: bateria → motor."
	elif kind in DRIVE:
		if not Catalog.rotor(a.kind) or not Catalog.rotor(b.kind) or b.kind == "motor":
			return "Transmissão: motor/engrenagem → engrenagem/hélice."
		if kind == "gear" and (a.kind != "gear" or b.kind != "gear"):
			return "Engrenamento: duas engrenagens."
		for edge in links:
			if edge.kind in DRIVE and edge.b == b.uid:
				return "Esta peça já tem uma entrada mecânica."
		if reaches(b.uid, a.uid, {}):
			return "Ciclo de transmissão não permitido nesta versão."
	elif kind == "signal":
		if not Catalog.rotor(a.kind) or b.kind != "display":
			return "Sinal: rotor → display."
		for edge in links:
			if edge.kind == "signal" and edge.b == b.uid:
				return "Display já conectado."
	elif kind != "rope":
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

func solve(parts: Dictionary, running: bool) -> void:
	var incoming := {}
	var powered := {}
	for edge in links:
		if edge.kind == "wire":
			powered[edge.b] = true
		elif edge.kind in DRIVE:
			incoming[edge.b] = edge
	for part in parts.values():
		part.rpm = 0.0
		if part.screen != null:
			part.screen.text = "0 RPM"
	if not running:
		return
	var memo := {}
	for id in parts:
		parts[id].rpm = speed(id, parts, incoming, powered, memo)
	for edge in links:
		if edge.kind == "signal":
			parts[edge.b].screen.text = "%d RPM" % roundi(parts[edge.a].rpm)
		elif edge.kind == "rope":
			var a = parts[edge.a]
			var b = parts[edge.b]
			var direction: Vector3 = b.position - a.position
			var distance := direction.length()
			if distance > edge.length and distance > 0.001:
				var axis := direction / distance
				var relative_speed: float = (b.linear_velocity - a.linear_velocity).dot(axis)
				var force := axis * clampf((distance-edge.length)*100.0 + relative_speed*6.0,0.0,250.0)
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
		value = part.target_rpm
	elif incoming.has(id):
		var edge: Dictionary = incoming[id]
		var source = parts[edge.a]
		value = speed(edge.a,parts,incoming,powered,memo)
		if edge.kind in ["gear","belt","chain"] and source.kind == "gear" and part.kind == "gear":
			value *= float(source.teeth) / float(part.teeth)
		if edge.kind == "gear":
			value *= -1.0
	memo[id] = value
	return value
