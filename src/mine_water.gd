extends Node3D
## Finite water volumes in air cells of the excavatable mine.
const Quarry = preload("res://src/voxel_quarry.gd")
const CAPACITY = 8.0
const AREA = 4.0
var water := {}
var quarry
var visual: MeshInstance3D
var material: StandardMaterial3D
var last_backend := "GDScript"
var native_neighbors := PackedInt32Array()
var native_revision := -1

func setup(region,mat: StandardMaterial3D,raw) -> void:
	quarry = region
	material = mat
	visual = MeshInstance3D.new()
	add_child(visual)
	if raw is Dictionary:
		for k in raw:
			if not k is String:
				continue
			var fields: PackedStringArray = k.split(":")
			if fields.size()!=3 or not fields[0].is_valid_int() or not fields[1].is_valid_int() or not fields[2].is_valid_int():
				continue
			var c := Vector3i(int(fields[0]),int(fields[1]),int(fields[2]))
			if valid(c) and (raw[k] is float or raw[k] is int) and is_finite(float(raw[k])):
				put(c,clampf(float(raw[k]),0,CAPACITY))
	rebuild()

func valid(c: Vector3i) -> bool:
	return Quarry.inside(c) and not quarry.occupied(c)

func amount(c: Vector3i) -> float:
	return float(water.get(c,0.0))

func put(c: Vector3i,v: float) -> void:
	if v<=0:
		water.erase(c)
	else:
		water[c] = v

func serialize() -> Dictionary:
	var result := {}
	for c in water:
		result[Quarry.key(c)] = water[c]
	return result

func volume() -> float:
	var total := 0.0
	for c in water:
		total += amount(c)
	return total

func level(c: Vector3i) -> float:
	return Quarry.cell_center(c).y-1.0+amount(c)/AREA

func sample(point: Vector3) -> Dictionary:
	var c := Quarry.cell_at(point)
	if not valid(c) or amount(c)<=0.000001:
		return {}
	return {"level":level(c),"velocity":Vector3.ZERO}

func available(point: Vector3) -> float:
	var c := Quarry.cell_at(point)
	return amount(c) if valid(c) and point.y<=level(c) else 0.0

func room(point: Vector3) -> float:
	var c := Quarry.cell_at(point)
	return CAPACITY-amount(c) if valid(c) else 0.0

func add(point: Vector3,v: float) -> float:
	var c := Quarry.cell_at(point)
	var moved := minf(maxf(0,v),room(point))
	if moved>0:
		put(c,amount(c)+moved)
	return moved

func take(point: Vector3,v: float) -> float:
	var c := Quarry.cell_at(point)
	var moved := minf(maxf(0,v),available(point))
	if moved>0:
		put(c,amount(c)-moved)
	return moved

func move_volume(a: Vector3i,b: Vector3i,v: float) -> void:
	var moved := minf(maxf(0,v),minf(amount(a),CAPACITY-amount(b)))
	if moved>0:
		put(a,amount(a)-moved)
		put(b,amount(b)+moved)

func step(delta: float,native = null,workers: int = 1) -> void:
	last_backend = "GDScript"
	if native!=null and native_step(delta,native,workers):
		last_backend = "C++"
		rebuild()
		return
	# Gravity first, then lateral equalization. No pressurized upward transport.
	var active: Array = water.keys()
	active.sort_custom(func(a,b): return a.y<b.y)
	for c in active:
		var below: Vector3i = c+Vector3i.DOWN
		if valid(below):
			move_volume(c,below,delta*8.0)
	active = water.keys()
	for c in active:
		for d in [Vector3i.RIGHT,Vector3i.LEFT,Vector3i.FORWARD,Vector3i.BACK]:
			var n: Vector3i = c+d
			if valid(n) and amount(c)>amount(n):
				move_volume(c,n,(amount(c)-amount(n))*minf(0.5,delta*0.65))
	rebuild()

static func native_index(c: Vector3i) -> int:
	return (c.x*Quarry.SIZE.y+c.y)*Quarry.SIZE.z+c.z

static func native_cell(i: int) -> Vector3i:
	return Vector3i(i/(Quarry.SIZE.y*Quarry.SIZE.z),(i/Quarry.SIZE.z)%Quarry.SIZE.y,i%Quarry.SIZE.z)

func native_step(delta: float,native,workers: int) -> bool:
	var count: int = Quarry.SIZE.x*Quarry.SIZE.y*Quarry.SIZE.z
	if native_revision!=quarry.topology_revision or native_neighbors.size()!=count*5:
		native_neighbors.resize(count*5)
		native_neighbors.fill(-1)
		var dirs := [Vector3i.DOWN,Vector3i.RIGHT,Vector3i.LEFT,Vector3i.FORWARD,Vector3i.BACK]
		for i in count:
			var c := native_cell(i)
			if not valid(c):
				continue
			for j in 5:
				var n: Vector3i = c+dirs[j]
				if valid(n):
					native_neighbors[i*5+j] = native_index(n)
		native_revision = quarry.topology_revision
	var values := PackedFloat64Array()
	values.resize(count)
	var wet := PackedInt32Array()
	var gravity := PackedInt32Array()
	var active: Array = water.keys()
	for c in active:
		if not valid(c):
			return false
		var i := native_index(c)
		values[i] = amount(c)
		wet.append(i)
	active.sort_custom(func(a,b): return a.y<b.y)
	for c in active:
		gravity.append(native_index(c))
	var result: PackedFloat64Array = native.underground_step(values,native_neighbors,wet,gravity,1,delta,workers)
	if result.size()!=count*2:
		return false
	var next := {}
	for j in count:
		var i := int(result[count+j])
		if i<0:
			break
		next[native_cell(i)] = result[i]
	water = next
	return true

func rebuild() -> void:
	var st := SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	st.set_material(material)
	var faces := 0
	for c in water:
		if amount(c)<0.015:
			continue
		# Fully submerged faces between vertically adjacent wet cells are omitted.
		if amount(c)>=CAPACITY-0.001 and amount(c+Vector3i.UP)>0.015:
			continue
		var p := Quarry.cell_center(c)
		var y := minf(level(c),p.y+0.995)
		var a := Vector3(p.x-1,y,p.z-1)
		var b := Vector3(p.x+1,y,p.z-1)
		var d := Vector3(p.x-1,y,p.z+1)
		var e := Vector3(p.x+1,y,p.z+1)
		for v in [a,b,d,b,e,d]:
			st.set_normal(Vector3.UP)
			st.add_vertex(v)
		faces += 1
	visual.mesh = st.commit() if faces>0 else null

func rain(depth: float) -> float:
	var total := 0.0
	if depth<=0:
		return total
	for x in Quarry.SIZE.x:
		for z in Quarry.SIZE.z:
			var c := Vector3i(x,Quarry.SIZE.y-1,z)
			if valid(c):
				total += add(Quarry.cell_center(c),depth*AREA)
	return total
