extends RefCounted
## Workers receive only immutable input data and produce independent packed arrays.
## Scene nodes, ArrayMesh, SurfaceTool and physics shapes are main-thread only.
const SECTOR = 24
const STEP = 2
const WATER = -0.35
const LAKE_CENTER = Vector2(62,-42)
const LAKE_RADIUS = Vector2(16,12)
const LAKE_LEVEL = -0.1
var keys: Array = []
var edits: Dictionary = {}
var results: Array = []
var lock := Mutex.new()
var group := -1

static func river_x(z: float) -> float:
	return -27.0+sin(z*0.055)*8.0

static func height_at(x: float,z: float) -> float:
	var dist := Vector2(x,z).length()
	var hills := (sin(x*0.08)*cos(z*0.07)*2.7+sin(z*0.14+x*0.025)*1.3+2.0)*smoothstep(12,40,dist)
	var hill := 8.0*maxf(0,1.0-absf(x-40)/20.0)*maxf(0,1.0-absf(z)/16.0)
	if x>=16 and x<=64 and absf(z)<7:
		hills = 0.0
	var bank := absf(x-river_x(z))
	if bank<11:
		return lerpf(-2.5,hills,smoothstep(4.8,11.0,bank))
	var lake := lake_ratio(x,z)
	if lake<1.3:
		return lerpf(-3.0,hills+hill,smoothstep(0.62,1.3,lake))
	return hills+hill

static func lake_ratio(x: float,z: float) -> float:
	return ((Vector2(x,z)-LAKE_CENTER)/LAKE_RADIUS).length()

static func cave_open(x: float,z: float) -> bool:
	return absf(z)<4.0 and ((x>19 and x<27) or (x>53 and x<61))

static func quarry_area(x: float,z: float) -> bool:
	return x>=24 and x<48 and z>=24 and z<48

static func vertex_color(x: float,z: float,y: float) -> Color:
	var color := Color("#778e58")
	if lake_ratio(x,z)<1.2:
		color = Color("#a49a73") if y>LAKE_LEVEL else Color("#667b73")
	elif absf(x-river_x(z))<10:
		color = Color("#a49a73") if y>WATER else Color("#667b73")
	elif x>23 and x<57 and absf(z)<15:
		color = Color("#7f8075")
	elif y>3.5:
		color = Color("#879078")
	var variation := sin(x*0.18+z*0.27)*0.035
	return color.lightened(maxf(0,variation)).darkened(maxf(0,-variation))

static func vertex(x: int,z: int,heights: Dictionary) -> Vector3:
	return Vector3(x,height_at(x,z)+float(heights.get("%d:%d" % [x,z],0)),z)

static func generate(key: Vector2i,heights: Dictionary) -> Array:
	var vertices := PackedVector3Array()
	var normals := PackedVector3Array()
	var colors := PackedColorArray()
	# One height and color computation per grid vertex, reused by adjacent triangles.
	var side := int(SECTOR/STEP)+1
	var grid := PackedVector3Array()
	var palette := PackedColorArray()
	grid.resize(side*side)
	palette.resize(side*side)
	for i in side:
		for j in side:
			var pos := vertex(key.x+i*STEP,key.y+j*STEP,heights)
			grid[i*side+j] = pos
			palette[i*side+j] = vertex_color(pos.x,pos.z,pos.y)
	for x in range(key.x,key.x+SECTOR,STEP):
		for z in range(key.y,key.y+SECTOR,STEP):
			if cave_open(x+STEP*0.5,z+STEP*0.5) or quarry_area(x+STEP*0.5,z+STEP*0.5):
				continue
			var i := int((x-key.x)/STEP)
			var j := int((z-key.y)/STEP)
			var a := i*side+j
			var b := a+side
			var c := a+1
			var d := b+1
			for triangle in [[a,b,c],[b,d,c]]:
				var n: Vector3 = (grid[triangle[2]]-grid[triangle[0]]).cross(grid[triangle[1]]-grid[triangle[0]]).normalized()
				for index in triangle:
					vertices.append(grid[index])
					normals.append(n)
					colors.append(palette[index])
	var arrays: Array = []
	arrays.resize(Mesh.ARRAY_MAX)
	arrays[Mesh.ARRAY_VERTEX] = vertices
	arrays[Mesh.ARRAY_NORMAL] = normals
	arrays[Mesh.ARRAY_COLOR] = colors
	return arrays

func run(index: int) -> void:
	var result := generate(keys[index],edits)
	lock.lock()
	results[index] = result
	lock.unlock()

func prepare(input: Array,heights: Dictionary) -> void:
	keys = input.duplicate()
	edits = heights.duplicate()
	results.resize(keys.size())

func launch(input: Array,heights: Dictionary,workers: int) -> void:
	prepare(input,heights)
	group = WorkerThreadPool.add_group_task(run,keys.size(),mini(workers,keys.size()),false,"Pré-cálculo do vale")

func completed() -> bool:
	return group>=0 and WorkerThreadPool.is_group_task_completed(group)

func collect() -> Array:
	if group>=0:
		WorkerThreadPool.wait_for_group_task_completion(group)
		group = -1
	return results

func calculate(input: Array,heights: Dictionary,workers: int) -> Array:
	prepare(input,heights)
	if workers<=1 or keys.size()<4:
		for i in keys.size():
			run(i)
	else:
		var group := WorkerThreadPool.add_group_task(run,keys.size(),mini(workers,keys.size()),false,"Geometria do vale")
		WorkerThreadPool.wait_for_group_task_completion(group)
	return results

static func worker_count(mode: int,cores: int,mobile: bool) -> int:
	# 0 = auto, 1 = serial, 2 = conservative, 3 = performance.
	if mode==1:
		return 1
	var available := maxi(1,cores-2)
	if mode==2:
		return mini(2,available)
	if mode==3:
		return mini(6 if mobile else (16 if cores>=20 else 12),available)
	return mini(3 if mobile else (12 if cores>=20 else 8),available)

# Visual LOD only. Keep 2 m vertices on the sector perimeter to match the full mesh.
# The interior uses a 4 m grid; boundary quads are triangulated around their centre.
static func coarse_eligible(key: Vector2i,heights: Dictionary) -> bool:
	# Exclude cave portals, quarry, river banks, lake, and every edited vertex.
	for x in range(key.x,key.x+SECTOR+1,STEP):
		for z in range(key.y,key.y+SECTOR+1,STEP):
			if heights.has("%d:%d" % [x,z]):
				return false
			if absf(x-river_x(z))<13 or lake_ratio(x,z)<1.5:
				return false
			if x>=16 and x<=64 and absf(z)<=12:
				return false
			if x>=24 and x<=48 and z>=24 and z<=48:
				return false
	return true

static func coarse_generate(key: Vector2i,heights: Dictionary) -> Array:
	var vertices := PackedVector3Array()
	var normals := PackedVector3Array()
	var colors := PackedColorArray()
	for x in range(key.x,key.x+SECTOR,4):
		for z in range(key.y,key.y+SECTOR,4):
			var a := vertex(x,z,heights)
			var b := vertex(x+4,z,heights)
			var c := vertex(x+4,z+4,heights)
			var d := vertex(x,z+4,heights)
			var triangles: Array = []
			if x==key.x or x+4==key.x+SECTOR or z==key.y or z+4==key.y+SECTOR:
				var ring: Array[Vector3] = [a]
				if z==key.y:
					ring.append(vertex(x+2,z,heights))
				ring.append(b)
				if x+4==key.x+SECTOR:
					ring.append(vertex(x+4,z+2,heights))
				ring.append(c)
				if z+4==key.y+SECTOR:
					ring.append(vertex(x+2,z+4,heights))
				ring.append(d)
				if x==key.x:
					ring.append(vertex(x,z+2,heights))
				var mid := vertex(x+2,z+2,heights)
				for i in ring.size():
					triangles.append([mid,ring[i],ring[(i+1)%ring.size()]])
			else:
				triangles = [[a,b,d],[b,c,d]]
			for t in triangles:
				var n: Vector3 = (t[2]-t[0]).cross(t[1]-t[0]).normalized()
				for v in t:
					vertices.append(v)
					normals.append(n)
					colors.append(vertex_color(v.x,v.z,v.y))
	var arrays: Array = []
	arrays.resize(Mesh.ARRAY_MAX)
	arrays[Mesh.ARRAY_VERTEX] = vertices
	arrays[Mesh.ARRAY_NORMAL] = normals
	arrays[Mesh.ARRAY_COLOR] = colors
	return arrays
