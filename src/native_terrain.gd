extends RefCounted
## Optional adapter. The regular project can run without native libraries.
var backend
var participants := 0
var failed := false

static func available() -> bool:
	return ClassDB.class_exists("MSLTerrain")

func calculate(keys: Array,edits: Dictionary,workers: int) -> Array:
	participants = 0
	if failed or keys.is_empty() or not available():
		return []
	if backend==null:
		backend = ClassDB.instantiate("MSLTerrain")
		if backend==null or backend.abi_version()!=1:
			failed = true
			return []
	var packed_keys := PackedInt32Array()
	var coords := PackedInt32Array()
	var values := PackedFloat32Array()
	for key in keys:
		packed_keys.append(key.x)
		packed_keys.append(key.y)
	for key in edits:
		var fields: PackedStringArray = key.split(":")
		if fields.size()!=2:
			return []
		coords.append(int(fields[0]))
		coords.append(int(fields[1]))
		values.append(float(edits[key]))
	var raw: Array = backend.generate_batch(packed_keys,coords,values,workers)
	if raw.size()!=keys.size():
		failed = true
		return []
	var result := []
	for row in raw:
		var arrays := []
		arrays.resize(Mesh.ARRAY_MAX)
		arrays[Mesh.ARRAY_VERTEX] = row[0]
		arrays[Mesh.ARRAY_NORMAL] = row[1]
		arrays[Mesh.ARRAY_COLOR] = row[2]
		result.append(arrays)
	participants = backend.last_participants()
	return result
