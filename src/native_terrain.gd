extends RefCounted
## Optional adapter. The regular project can run without native libraries.
var backend
var participants := 0
var failed := false

static func available() -> bool:
	return ClassDB.class_exists("MSLTerrain")

func prepare_backend() -> bool:
	if failed or not available():
		return false
	if backend==null:
		backend = ClassDB.instantiate("MSLTerrain")
		if backend==null or backend.abi_version()!=1:
			failed = true
			return false
	return true

func calculate(keys: Array,edits: Dictionary,workers: int) -> Array:
	participants = 0
	if keys.is_empty() or not prepare_backend():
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

func surface_step(cells: PackedFloat64Array,edges: PackedInt32Array,sills: PackedFloat64Array,delta: float,workers: int) -> PackedFloat64Array:
	participants = 0
	if not available():
		return PackedFloat64Array()
	if backend==null:
		backend = ClassDB.instantiate("MSLTerrain")
	if backend==null or backend.abi_version()!=1 or not backend.has_method("surface_step"):
		return PackedFloat64Array()
	var result: PackedFloat64Array = backend.surface_step(cells,edges,sills,delta,workers)
	participants = backend.last_participants()
	return result

func mechanical_step(indices: PackedInt32Array,values: PackedFloat64Array,workers: int) -> PackedFloat64Array:
	participants = 0
	if not available():
		return PackedFloat64Array()
	if backend==null:
		backend = ClassDB.instantiate("MSLTerrain")
	if backend==null or backend.abi_version()!=1 or not backend.has_method("mechanical_step"):
		return PackedFloat64Array()
	var result: PackedFloat64Array = backend.mechanical_step(indices,values,workers)
	participants = backend.last_participants()
	return result

func circuit_step(initial: PackedFloat64Array,endpoints: PackedInt32Array,models: PackedFloat64Array,workers: int) -> PackedFloat64Array:
	participants = 0
	if not available():
		return PackedFloat64Array()
	if backend==null:
		backend = ClassDB.instantiate("MSLTerrain")
	if backend==null or backend.abi_version()!=1 or not backend.has_method("circuit_step"):
		return PackedFloat64Array()
	var result: PackedFloat64Array = backend.circuit_step(initial,endpoints,models,workers)
	participants = backend.last_participants()
	return result

func fluid_step(indices: PackedInt32Array,values: PackedFloat64Array,delta: float,workers: int) -> PackedFloat64Array:
	participants = 0
	if not available():
		return PackedFloat64Array()
	if backend==null:
		backend = ClassDB.instantiate("MSLTerrain")
	if backend==null or backend.abi_version()!=1 or not backend.has_method("fluid_step"):
		return PackedFloat64Array()
	var result: PackedFloat64Array = backend.fluid_step(indices,values,delta,workers)
	participants = backend.last_participants()
	return result

func underground_step(volumes: PackedFloat64Array,neighbors: PackedInt32Array,wet: PackedInt32Array,gravity: PackedInt32Array,mode: int,delta: float,workers: int) -> PackedFloat64Array:
	participants = 0
	if not available():
		return PackedFloat64Array()
	if backend==null:
		backend = ClassDB.instantiate("MSLTerrain")
	if backend==null or backend.abi_version()!=1 or not backend.has_method("underground_step"):
		return PackedFloat64Array()
	var result: PackedFloat64Array = backend.underground_step(volumes,neighbors,wet,gravity,mode,delta,workers)
	participants = backend.last_participants()
	return result

func topology_rebuilds() -> int:
	if backend==null or not backend.has_method("topology_rebuilds"):
		return 0
	return backend.topology_rebuilds()
