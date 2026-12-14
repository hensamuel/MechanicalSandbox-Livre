extends RefCounted
const PortableSave = preload("res://src/portable_save.gd")
const PATH = "user://recuperacao"
const SLOT_A = PATH+"/oficina-a.json"
const SLOT_B = PATH+"/oficina-b.json"

static func read_slot(path: String) -> Dictionary:
	if not FileAccess.file_exists(path):
		return {}
	var result := PortableSave.read_text(path)
	if not result.error.is_empty():
		return {}
	var parsed = JSON.parse_string(result.text)
	if not parsed is Dictionary or not PortableSave.identifier(parsed.get("sequence")):
		return {}
	var data
	if parsed.has("payload"):
		if not parsed.payload is String or not parsed.get("sha256") is String or parsed.payload.sha256_text()!=parsed.sha256:
			return {}
		data = JSON.parse_string(parsed.payload)
	else:
		# Legacy recovery slots remain readable.
		data = parsed.get("world")
	if not PortableSave.validate(data).is_empty():
		return {}
	return {"sequence":int(parsed.sequence),"world":data}

static func newest() -> Dictionary:
	var a := read_slot(SLOT_A)
	var b := read_slot(SLOT_B)
	return a if int(a.get("sequence",-1))>=int(b.get("sequence",-1)) else b

static func write(data: Dictionary) -> bool:
	if not PortableSave.validate(data).is_empty():
		return false
	if DirAccess.make_dir_recursive_absolute(PATH)!=OK:
		return false
	var old := newest()
	var sequence := int(old.get("sequence",0))+1
	var path := SLOT_A if sequence%2==0 else SLOT_B
	var temp := path+".tmp"
	var payload := JSON.stringify(data)
	var raw := JSON.stringify({"sequence":sequence,"payload":payload,"sha256":payload.sha256_text()})
	if raw.to_utf8_buffer().size()>PortableSave.MAX_BYTES:
		return false
	var file := FileAccess.open(temp,FileAccess.WRITE)
	if file==null:
		return false
	file.store_string(raw)
	file.flush()
	var result := file.get_error()
	file.close()
	if result!=OK:
		return false
	# The other slot remains intact if a replacement is interrupted.
	if FileAccess.file_exists(path):
		if DirAccess.remove_absolute(path)!=OK:
			return false
	return DirAccess.rename_absolute(temp,path)==OK
