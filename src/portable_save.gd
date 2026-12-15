extends RefCounted
const Catalog = preload("res://src/catalog.gd")
const Network = preload("res://src/network.gd")

# Validation uses plain records, never allocates scene nodes or changes the current world.
class PartRecord:
	extends RefCounted
	var uid: int
	var kind: String
	var fluid_medium: String

const MAGIC = "MechanicalSandbox-Livre"
const MAX_BYTES = 4194304
const MAX_PARTS = 180
const MAX_LINKS = 4096
const CONNECTIONS = ["wire","shaft","gear","belt","cross_belt","chain","rope","signal","weld","hinge","pin","slider","spring","actuator","hose","fluid_actuator","planet_ring","diff_left","diff_right","servo_joint","bevel_drive","worm_drive","linear_drive","damper","terminal_p","terminal_n","winch_cable","winch_guide","physical_rope","water_intake","water_outlet","suspension"]
const NUMBERS = ["teeth","rpm","channel","capacity","charge","voltage","thrust","logic","period","resistance","control_value","control_min","control_max","control_rest","threshold","gain","bias","camera_fov","camera_tilt","gear_ratio","tooth_pitch","gear_thickness","tooth_depth","motor_torque","efficiency","durability","health","drill_radius","drill_rate","pump_rate","pump_head","grip_reach","grip_force","cargo_limit","drum_radius","cable_min","cable_max","cable_strength","internal_resistance","capacitance","cap_voltage","worm_starts","linear_travel","crank_radius","damping","spring_rate","suspension_travel","suspension_force","sun_teeth","ring_teeth","diff_bias","servo_range","servo_torque","friction","bounce","roughness","metallic","pressure_limit","flow_limit","fluid_volume","fluid_capacity","stroke","piston_area","extension","duty","count_limit","current_limit","mass","scale"]

static func numeric(v) -> bool:
	return (v is int or v is float) and is_finite(float(v))

static func vec3(v) -> bool:
	if not v is Array or v.size()!=3:
		return false
	for n in v:
		if not numeric(n) or absf(float(n))>10000:
			return false
	return true

static func identifier(v) -> bool:
	return numeric(v) and float(v)==floorf(float(v)) and float(v)>0 and float(v)<=1000000

static func validate(data) -> String:
	if not data is Dictionary or data.get("version")!=1 or not data.get("parts") is Array or not data.get("links") is Array:
		return "Formato de oficina inválido."
	if data.parts.size()>MAX_PARTS or data.links.size()>MAX_LINKS:
		return "Arquivo excede os limites de peças ou conexões."
	var ids := {}
	var rope_count := 0
	var guides := {}
	var graph := Network.new()
	var unique_links := {}
	for row in data.parts:
		if not row is Dictionary or not row.get("kind") is String or not Catalog.ITEMS.has(row.kind) or not identifier(row.get("id")):
			return "Peça ou identificador inválido."
		var id := int(row.id)
		if ids.has(id):
			return "Identificador repetido."
		var record := PartRecord.new()
		record.uid = id
		record.kind = row.kind
		record.fluid_medium = "air" if row.kind in ["air_tank","compressor","pneumatic"] or (row.kind in ["valve","gauge"] and row.get("fluid_medium","oil")=="air") else "oil"
		ids[id] = record
		if not vec3(row.get("p")) or not vec3(row.get("r")) or (row.has("dimensions") and not vec3(row.dimensions)):
			return "Coordenadas ou dimensões inválidas."
		for key in NUMBERS:
			if row.has(key) and not numeric(row[key]):
				return "Propriedade numérica inválida: "+key
	for edge in data.links:
		if not edge is Dictionary or not identifier(edge.get("a")) or not identifier(edge.get("b")) or not edge.get("kind") is String:
			return "Conexão inválida."
		if not ids.has(int(edge.a)) or not ids.has(int(edge.b)) or edge.a==edge.b or not edge.kind in CONNECTIONS:
			return "Conexão desconhecida ou sem destino."
		if edge.has("length") and not numeric(edge.length):
			return "Comprimento inválido."
		var identity := "%d:%d:%s" % [int(edge.a),int(edge.b),str(edge.kind)]
		if unique_links.has(identity):
			return "Conexão duplicada."
		unique_links[identity] = true
		# Existing physical ropes may have moved while simulating; their creation
		# distance limit is not a reason to discard a previously valid link.
		var reason := graph.validate_connection(ids[int(edge.a)],ids[int(edge.b)],edge.kind,false)
		if not reason.is_empty():
			return "Conexão #%d → #%d (%s): %s" % [int(edge.a),int(edge.b),edge.kind,reason]
		graph.links.append({"a":int(edge.a),"b":int(edge.b),"kind":edge.kind})
		if edge.kind=="physical_rope":
			rope_count += 1
			if rope_count>4:
				return "Limite de quatro cordas físicas excedido."
		if edge.kind=="winch_guide":
			var origin := int(edge.a)
			guides[origin] = int(guides.get(origin,0))+1
			if guides[origin]>3:
				return "Limite de três polias-guia por guincho excedido."
		if edge.has("route_pending") and not edge.route_pending is bool:
			return "Estado da rota inválido."
		if edge.has("segmented") and not edge.segmented is bool:
			return "Modo de cabo inválido."
		if edge.has("cable"):
			if not edge.cable is Dictionary:
				return "Configuração de cabo inválida."
			for k in ["nodes","radius"]:
				if edge.cable.has(k) and not numeric(edge.cable[k]):
					return "Parâmetro de cabo inválido."
		if edge.has("rope"):
			if not edge.rope is Dictionary:
				return "Configuração de corda inválida."
			for k in ["segments","radius","density"]:
				if edge.rope.has(k) and not numeric(edge.rope[k]):
					return "Parâmetro de corda inválido."
		if edge.has("joint"):
			if not edge.joint is Dictionary:
				return "Configuração de junta inválida."
			for k in ["axis","lower","upper","break_impulse","break_distance"]:
				if edge.joint.has(k) and not numeric(edge.joint[k]):
					return "Propriedade de junta inválida."
			if edge.joint.has("pivot") and not vec3(edge.joint.pivot):
				return "Pivô inválido."
	for key in ["gravity","terrain","valley_seed","snap_step","performance"]:
		if data.has(key) and not numeric(data[key]):
			return "Configuração de mundo inválida."
	if data.has("wind") and not vec3(data.wind):
		return "Vento inválido."
	for key in ["terrain_edits","voxel_edits","flood_state","mine_water_state","cave_water_state","scenery_damage","weather","view"]:
		if data.has(key) and not data[key] is Dictionary:
			return "Dados de ambiente inválidos: "+key
	for key in ["panel","touch_layout"]:
		if data.has(key) and not data[key] is Array:
			return "Layout de controles inválido."
	if data.has("view"):
		for key in ["fov","speed","sensitivity","yaw","pitch","distance"]:
			if data.view.has(key) and not numeric(data.view[key]):
				return "Câmera inválida."
		for key in ["target","free"]:
			if data.view.has(key) and not vec3(data.view[key]):
				return "Posição de câmera inválida."
	if data.has("weather"):
		for key in ["mode","hour","day_minutes"]:
			if data.weather.has(key) and not numeric(data.weather[key]):
				return "Clima inválido."
	for key in ["panel","touch_layout"]:
		for row in data.get(key,[]):
			if not row is Dictionary:
				return "Entrada de controle inválida."
			for field in (["min","max","rest","mode","value"] if key=="panel" else ["x","y","size"]):
				if row.has(field) and not numeric(row[field]):
					return "Valor de controle inválido."
	if data.has("rainfall_mm_min") and (not numeric(data.rainfall_mm_min) or float(data.rainfall_mm_min)<0 or float(data.rainfall_mm_min)>120):
		return "Intensidade de chuva inválida."
	if data.has("rain_accumulation") and not data.rain_accumulation is bool:
		return "Estado de chuva inválido."
	var cave_table: Dictionary = data.get("cave_water_state",{})
	if cave_table.size()>88:
		return "Água da caverna excede o limite."
	for key in cave_table:
		if not key is String or not numeric(cave_table[key]) or float(cave_table[key])<0 or float(cave_table[key])>14:
			return "Volume da caverna inválido."
		var fields: PackedStringArray = key.split(":")
		if fields.size()!=2 or not fields[0].is_valid_int() or not fields[1].is_valid_int():
			return "Célula de caverna inválida."
		if int(fields[0])<0 or int(fields[0])>=22 or int(fields[1])<0 or int(fields[1])>=4:
			return "Célula de caverna fora dos limites."
	var voxel_table: Dictionary = data.get("voxel_edits",{})
	if voxel_table.size()>1008:
		return "Alterações da mina excedem o limite."
	for field in voxel_table:
		if not field is String or not voxel_table[field] is bool:
			return "Alteração da mina inválida."
	for key in ["terrain_edits","flood_state","mine_water_state","cave_water_state","scenery_damage"]:
		var table: Dictionary = data.get(key,{})
		if table.size()>37249:
			return "Dados de ambiente excedem o limite."
		for field in table:
			if not field is String or not numeric(table[field]):
				return "Valor de ambiente inválido."
	return ""

static func encode(data: Dictionary,kind: String) -> String:
	var payload := JSON.stringify(data)
	return JSON.stringify({"format":MAGIC,"schema":1,"kind":kind,"sha256":payload.sha256_text(),"payload":payload})

static func decode(raw: String) -> Dictionary:
	if raw.to_utf8_buffer().size()>MAX_BYTES:
		return {"error":"Arquivo muito grande (máximo 4 MiB)."}
	var envelope = JSON.parse_string(raw)
	if not envelope is Dictionary or envelope.get("format")!=MAGIC or envelope.get("schema")!=1:
		return {"error":"Pacote MechanicalSandbox inválido."}
	var kind = envelope.get("kind")
	var payload = envelope.get("payload")
	if not kind in ["world","assembly"] or not payload is String or not envelope.get("sha256") is String:
		return {"error":"Cabeçalho inválido."}
	if payload.sha256_text()!=envelope.sha256:
		return {"error":"Conteúdo incompleto ou alterado (SHA-256)."}
	var data = JSON.parse_string(payload)
	var error := validate(data)
	if not error.is_empty():
		return {"error":error}
	if kind=="assembly" and data.parts.is_empty():
		return {"error":"Montagem vazia."}
	return {"error":"","kind":kind,"data":data}

static func write_new(path: String,raw: String) -> bool:
	if FileAccess.file_exists(path) or raw.to_utf8_buffer().size()>MAX_BYTES:
		return false
	var temp := path+".tmp"
	var file := FileAccess.open(temp,FileAccess.WRITE)
	if file==null:
		return false
	file.store_string(raw)
	file.flush()
	var ok := file.get_error()==OK
	file.close()
	if not ok or FileAccess.file_exists(path):
		DirAccess.remove_absolute(temp)
		return false
	return DirAccess.rename_absolute(temp,path)==OK

static func read_text(path: String) -> Dictionary:
	var file := FileAccess.open(path,FileAccess.READ)
	if file==null:
		return {"error":"Não foi possível abrir o arquivo."}
	if file.get_length()>MAX_BYTES:
		return {"error":"Arquivo muito grande (máximo 4 MiB)."}
	return {"error":"","text":file.get_as_text()}
