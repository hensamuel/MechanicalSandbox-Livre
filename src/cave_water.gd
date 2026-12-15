extends Node3D
## Finite shallow cells on the existing cave floor, independent of the voxel mine.
const TerrainBatch = preload("res://src/terrain_batch.gd")
const WIDTH = 22
const DEPTH = 4
const AREA = 4.0
const MAX_VOLUME = 14.0
var water := {}
var visual: MeshInstance3D
var material: StandardMaterial3D
var dirty := true

static func cell_at(p: Vector3) -> Vector2i:
	return Vector2i(floori((p.x-18.0)/2.0),floori((p.z+4.0)/2.0))

static func valid(c: Vector2i) -> bool:
	return c.x>=0 and c.x<WIDTH and c.y>=0 and c.y<DEPTH

static func contains(p: Vector3) -> bool:
	return valid(cell_at(p)) and p.y>=-0.1 and p.y<3.6

static func center(c: Vector2i) -> Vector3:
	return Vector3(19.0+2.0*c.x,0,-3.0+2.0*c.y)

func setup(mat: StandardMaterial3D,raw) -> void:
	material = mat
	visual = MeshInstance3D.new()
	add_child(visual)
	if raw is Dictionary:
		for k in raw:
			if not k is String:
				continue
			var fields: PackedStringArray = k.split(":")
			if fields.size()!=2 or not fields[0].is_valid_int() or not fields[1].is_valid_int():
				continue
			var c := Vector2i(int(fields[0]),int(fields[1]))
			if valid(c) and (raw[k] is float or raw[k] is int) and is_finite(float(raw[k])):
				put(c,clampf(float(raw[k]),0,MAX_VOLUME))
	rebuild()

func amount(c: Vector2i) -> float:
	return float(water.get(c,0.0))

func put(c: Vector2i,v: float) -> void:
	if absf(amount(c)-v)>0.000000001:
		dirty = true
	if v<=0:
		water.erase(c)
	else:
		water[c] = v

func level(c: Vector2i) -> float:
	return amount(c)/AREA

func serialize() -> Dictionary:
	var result := {}
	for c in water:
		result["%d:%d" % [c.x,c.y]] = water[c]
	return result

func volume() -> float:
	var total := 0.0
	for c in water:
		total += amount(c)
	return total

func available(p: Vector3) -> float:
	var c := cell_at(p)
	return amount(c) if contains(p) and p.y<=level(c) else 0.0

func room(p: Vector3) -> float:
	return MAX_VOLUME-amount(cell_at(p)) if contains(p) else 0.0

func sample(p: Vector3) -> Dictionary:
	var c := cell_at(p)
	if not contains(p) or amount(c)<=0.000001:
		return {}
	return {"level":level(c),"velocity":Vector3.ZERO}

func add(p: Vector3,v: float) -> float:
	var c := cell_at(p)
	var moved := minf(maxf(0,v),room(p))
	if moved>0:
		put(c,amount(c)+moved)
	return moved

func take(p: Vector3,v: float) -> float:
	var c := cell_at(p)
	var moved := minf(maxf(0,v),available(p))
	if moved>0:
		put(c,amount(c)-moved)
	return moved

func rain(depth: float) -> float:
	var total := 0.0
	if depth<=0:
		return total
	for x in WIDTH:
		for z in DEPTH:
			var c := Vector2i(x,z)
			var p := center(c)
			# Only the actual terrain openings receive direct rainfall.
			if TerrainBatch.cave_open(p.x,p.z):
				total += add(p,depth*AREA)
	return total

func step(delta: float) -> void:
	# Each unordered face exactly once; bounded sequential relaxation.
	for x in WIDTH:
		for z in DEPTH:
			var c := Vector2i(x,z)
			for d in [Vector2i.RIGHT,Vector2i.DOWN]:
				var n: Vector2i = c+d
				if not valid(n):
					continue
				var diff := amount(c)-amount(n)
				var moved := diff*minf(0.25,maxf(0,delta)*0.65)
				if moved>0:
					moved = minf(moved,minf(amount(c),MAX_VOLUME-amount(n)))
				else:
					moved = -minf(-moved,minf(amount(n),MAX_VOLUME-amount(c)))
				if absf(moved)>0.000000001:
					put(c,amount(c)-moved)
					put(n,amount(n)+moved)
	rebuild()

func rebuild() -> void:
	if not dirty:
		return
	dirty = false
	var st := SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	st.set_material(material)
	var count := 0
	for c in water:
		if amount(c)<0.015:
			continue
		var p := center(c)
		var y := maxf(0.005,level(c))
		var a := Vector3(p.x-1,y,p.z-1)
		var b := Vector3(p.x+1,y,p.z-1)
		var d := Vector3(p.x-1,y,p.z+1)
		var e := Vector3(p.x+1,y,p.z+1)
		for v in [a,b,d,b,e,d]:
			st.set_normal(Vector3.UP)
			st.add_vertex(v)
		count += 1
	visual.mesh = st.commit() if count>0 else null
