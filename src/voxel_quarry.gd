extends Node3D
## Região volumétrica finita; apenas faces expostas e colisões por setor.
const Catalog = preload("res://src/catalog.gd")
const ORIGIN = Vector3(24,-8,24)
const CELL = 2.0
const SIZE = Vector3i(12,7,12)
const CHUNK = 4
const DIRS = [Vector3i.RIGHT,Vector3i.LEFT,Vector3i.UP,Vector3i.DOWN,Vector3i.FORWARD,Vector3i.BACK]
var removed := {}
var topology_revision := 0
var stability_dirty := true
var unsupported: Array[Vector3i] = []
var meshes := {}
var dirty := {}
var material: StandardMaterial3D

static func key(c: Vector3i) -> String:
	return "%d:%d:%d" % [c.x,c.y,c.z]

static func inside(c: Vector3i) -> bool:
	return c.x>=0 and c.y>=0 and c.z>=0 and c.x<SIZE.x and c.y<SIZE.y and c.z<SIZE.z

static func initial_solid(c: Vector3i) -> bool:
	if not inside(c):
		return false
	# Base contínua e duas passagens ramificadas iniciais.
	if c.y==0:
		return true
	if c.y in [4,5] and ((c.z in [5,6] and c.x<=9) or (c.x in [7,8] and c.z>=5)):
		return false
	return c.y<=5+(1 if c.x>=5 and c.x<=9 and c.z>=3 and c.z<=9 else 0)

func occupied(c: Vector3i) -> bool:
	return initial_solid(c) and not removed.has(key(c))

func build(raw) -> void:
	topology_revision += 1
	removed.clear()
	if raw is Dictionary:
		for k in raw:
			if not k is String:
				continue
			var fields: PackedStringArray = k.split(":")
			if fields.size()!=3 or not fields[0].is_valid_int() or not fields[1].is_valid_int() or not fields[2].is_valid_int():
				continue
			var c := Vector3i(int(fields[0]),int(fields[1]),int(fields[2]))
			if c.y>0 and initial_solid(c):
				removed[key(c)] = true
	material = Catalog.material(Color.WHITE)
	material.vertex_color_use_as_albedo = true
	material.cull_mode = BaseMaterial3D.CULL_DISABLED
	for x in range(0,SIZE.x,CHUNK):
		for y in range(0,SIZE.y,CHUNK):
			for z in range(0,SIZE.z,CHUNK):
				rebuild(Vector3i(x,y,z))

static func cell_at(point: Vector3) -> Vector3i:
	var p := (point-ORIGIN)/CELL
	return Vector3i(floori(p.x),floori(p.y),floori(p.z))

static func cell_center(c: Vector3i) -> Vector3:
	return ORIGIN+(Vector3(c)+Vector3.ONE*0.5)*CELL

static func chunk_at(c: Vector3i) -> Vector3i:
	return Vector3i(floori(float(c.x)/CHUNK)*CHUNK,floori(float(c.y)/CHUNK)*CHUNK,floori(float(c.z)/CHUNK)*CHUNK)

func mark(c: Vector3i) -> void:
	if inside(c):
		dirty[chunk_at(c)] = true

func carve(c: Vector3i) -> bool:
	if c.y<=0 or not occupied(c):
		return false
	removed[key(c)] = true
	topology_revision += 1
	stability_dirty = true
	mark(c)
	for d in DIRS:
		mark(c+d)
	return true

func carve_hit(point: Vector3,normal: Vector3) -> Dictionary:
	var c := cell_at(point-normal*0.08)
	if not carve(c):
		return {}
	return {"center":cell_center(c),"volume":CELL*CELL*CELL}

func flush(limit: int = 4) -> void:
	var keys := dirty.keys()
	for i in mini(keys.size(),limit):
		var c: Vector3i = keys[i]
		dirty.erase(c)
		rebuild(c)

func add_face(st: SurfaceTool,c: Vector3i,d: Vector3i) -> void:
	var n := Vector3(d)
	var helper := Vector3.UP if absf(n.y)<0.9 else Vector3.RIGHT
	var u := helper.cross(n).normalized()*CELL*0.5
	var v := n.cross(u).normalized()*CELL*0.5
	var center := cell_center(c)+n*CELL*0.5
	var color := Color("#969187") if c.y>=5 else Color("#77746d")
	if (c.x+c.y+c.z)%5==0:
		color = color.darkened(0.10)
	for p in [center-u-v,center+u+v,center+u-v,center-u-v,center-u+v,center+u+v]:
		st.set_normal(n)
		st.set_color(color)
		st.add_vertex(p)

func rebuild(chunk: Vector3i) -> void:
	if meshes.has(chunk):
		var old: StaticBody3D = meshes[chunk]
		remove_child(old)
		old.queue_free()
		meshes.erase(chunk)
	var st := SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	st.set_material(material)
	var faces := 0
	for x in range(chunk.x,mini(chunk.x+CHUNK,SIZE.x)):
		for y in range(chunk.y,mini(chunk.y+CHUNK,SIZE.y)):
			for z in range(chunk.z,mini(chunk.z+CHUNK,SIZE.z)):
				var c := Vector3i(x,y,z)
				if not occupied(c):
					continue
				for d in DIRS:
					if not occupied(c+d):
						add_face(st,c,d)
						faces += 1
	if faces==0:
		return
	var mesh := st.commit()
	var body := StaticBody3D.new()
	body.set_meta("voxel_terrain",true)
	add_child(body)
	var visual := MeshInstance3D.new()
	visual.mesh = mesh
	body.add_child(visual)
	var collider := CollisionShape3D.new()
	var shape := mesh.create_trimesh_shape()
	shape.backface_collision = true
	collider.shape = shape
	body.add_child(collider)
	meshes[chunk] = body

func scan_support() -> void:
	# A solid cell is supported if a face-connected path reaches the protected base.
	var supported := {}
	var queue: Array[Vector3i] = []
	for x in SIZE.x:
		for z in SIZE.z:
			var c := Vector3i(x,0,z)
			supported[c] = true
			queue.append(c)
	var cursor := 0
	while cursor<queue.size():
		var current := queue[cursor]
		cursor += 1
		for d in DIRS:
			var next: Vector3i = current+d
			if not supported.has(next) and occupied(next):
				supported[next] = true
				queue.append(next)
	unsupported.clear()
	for y in range(1,SIZE.y):
		for x in SIZE.x:
			for z in SIZE.z:
				var c := Vector3i(x,y,z)
				if occupied(c) and not supported.has(c):
					unsupported.append(c)
	stability_dirty = false

func collapse_step(limit: int = 3) -> Array[Vector3]:
	if stability_dirty:
		scan_support()
	var fallen: Array[Vector3] = []
	for i in mini(limit,unsupported.size()):
		var c: Vector3i = unsupported.pop_front()
		if carve(c):
			fallen.append(cell_center(c))
	return fallen
