extends RefCounted
const PATH = "user://recuperacao"
const SLOT_A = PATH+"/oficina-a.json"
const SLOT_B = PATH+"/oficina-b.json"

static func read_slot(path: String) -> Dictionary:
	if not FileAccess.file_exists(path):
		return {}
	var file := FileAccess.open(path,FileAccess.READ)
	if file==null:
		return {}
	var parsed = JSON.parse_string(file.get_as_text())
	if not parsed is Dictionary or not parsed.get("world") is Dictionary or not parsed.has("sequence"):
		return {}
	var data: Dictionary = parsed.world
	if int(data.get("version",0))!=1 or not data.get("parts") is Array or not data.get("links") is Array:
		return {}
	return parsed

static func newest() -> Dictionary:
	var a := read_slot(SLOT_A)
	var b := read_slot(SLOT_B)
	return a if int(a.get("sequence",-1))>=int(b.get("sequence",-1)) else b

static func write(data: Dictionary) -> bool:
	if DirAccess.make_dir_recursive_absolute(PATH)!=OK:
		return false
	var old := newest()
	var sequence := int(old.get("sequence",0))+1
	var path := SLOT_A if sequence%2==0 else SLOT_B
	var temp := path+".tmp"
	var file := FileAccess.open(temp,FileAccess.WRITE)
	if file==null:
		return false
	file.store_string(JSON.stringify({"sequence":sequence,"world":data}))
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
