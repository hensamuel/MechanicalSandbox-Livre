extends RefCounted
## Exact simulation stays separate. Compare against last *displayed* positions,
## so sub-millimetre movements accumulate and never drift indefinitely.
const HEIGHT_EPSILON = 0.005
var displayed := {}
var rebuilds := 0
var skipped := 0

func update(instance: MeshInstance3D,material: Material,faces: Dictionary) -> void:
	var changed := faces.size()!=displayed.size()
	if not changed:
		for key in faces:
			if not displayed.has(key):
				changed = true
				break
			var a: Vector3 = faces[key]
			var b: Vector3 = displayed[key]
			if a.x!=b.x or a.z!=b.z or absf(a.y-b.y)>=HEIGHT_EPSILON:
				changed = true
				break
	if not changed:
		skipped += 1
		return
	if faces.is_empty():
		instance.mesh = null
	else:
		var vertices := PackedVector3Array()
		var normals := PackedVector3Array()
		var indices := PackedInt32Array()
		vertices.resize(faces.size()*4)
		normals.resize(faces.size()*4)
		normals.fill(Vector3.UP)
		indices.resize(faces.size()*6)
		var i := 0
		for key in faces:
			var p: Vector3 = faces[key]
			var v := i*4
			var t := i*6
			vertices[v] = p+Vector3(-1,0,-1)
			vertices[v+1] = p+Vector3(1,0,-1)
			vertices[v+2] = p+Vector3(-1,0,1)
			vertices[v+3] = p+Vector3(1,0,1)
			indices[t] = v
			indices[t+1] = v+1
			indices[t+2] = v+2
			indices[t+3] = v+1
			indices[t+4] = v+3
			indices[t+5] = v+2
			i += 1
		var arrays := []
		arrays.resize(Mesh.ARRAY_MAX)
		arrays[Mesh.ARRAY_VERTEX] = vertices
		arrays[Mesh.ARRAY_NORMAL] = normals
		arrays[Mesh.ARRAY_INDEX] = indices
		var result := ArrayMesh.new()
		result.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES,arrays)
		result.surface_set_material(0,material)
		instance.mesh = result
	displayed = faces.duplicate()
	rebuilds += 1
