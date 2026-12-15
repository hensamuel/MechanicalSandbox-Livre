extends SceneTree
const Terrain = preload("res://src/terrain_batch.gd")

func _initialize() -> void:
	var keys: Array = []
	for x in range(-192,192,24):
		for z in range(-192,192,24):
			keys.append(Vector2i(x,z))
	var edits := {"0:0":-3.0,"-28:0":-1.0,"62:-42":2.0}
	var samples := []
	for key in [Vector2i(0,0),Vector2i(-24,0),Vector2i(-48,0),Vector2i(24,24),Vector2i(24,0),Vector2i(48,-48),Vector2i(-192,168)]:
		var arrays := Terrain.generate(key,edits)
		var vertices: PackedVector3Array = arrays[Mesh.ARRAY_VERTEX]
		var normals: PackedVector3Array = arrays[Mesh.ARRAY_NORMAL]
		var colors: PackedColorArray = arrays[Mesh.ARRAY_COLOR]
		var flat := []
		for i in vertices.size():
			var v := vertices[i]
			var n := normals[i]
			var c := colors[i]
			flat.append_array([v.x,v.y,v.z,n.x,n.y,n.z,c.r,c.g,c.b,c.a])
		samples.append({"key":[key.x,key.y],"values":flat})
	var stats := []
	for workers in [1,2,3,6,8,12]:
		if workers>OS.get_processor_count():
			continue
		var times: Array[float] = []
		for i in 8:
			var start := Time.get_ticks_usec()
			var batch := Terrain.new()
			var results: Array = batch.calculate(keys,{},workers)
			if results.size()!=256:
				quit(1)
				return
			if i>=2:
				times.append((Time.get_ticks_usec()-start)/1000.0)
		times.sort()
		stats.append({"workers":workers,"median_ms":(times[2]+times[3])*0.5,"p95_ms":times[5]})
	var file := FileAccess.open("res://native-reference.json",FileAccess.WRITE)
	if file==null:
		quit(1)
		return
	file.store_string(JSON.stringify({"samples":samples,"benchmark":stats}))
	file.close()
	quit()
