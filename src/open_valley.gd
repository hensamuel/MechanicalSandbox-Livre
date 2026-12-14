extends Node3D
const Catalog = preload("res://src/catalog.gd")
const Quarry = preload("res://src/voxel_quarry.gd")
const SurfaceWater = preload("res://src/surface_water.gd")
const SIZE = 192
const HALF = 96
const WIDE_HALF = 192
const SECTOR = 24
const STEP = 2
const WATER = -0.35
const LAKE_CENTER = Vector2(62,-42)
const LAKE_RADIUS = Vector2(16,12)
const LAKE_LEVEL = -0.1
const LANDMARKS = [Vector3(0,1,0),Vector3(-19,1,0),Vector3(18,1,0),Vector3(40,1,0),Vector3(64,1,25),Vector3(21,2,35),Vector3(62,1,-28)]
const LABELS = ["Área de construção","Margem do rio","Entrada da caverna","Interior da caverna","Colinas","Mina volumétrica","Lago"]
var scenery := {}
var damage := {}
var terrain_material: StandardMaterial3D
var water_material: StandardMaterial3D
var sector_count := 0
var active_sectors := 0
var half_extent := HALF
var total_sectors := 64
var streaming := false
var selective_collision := false
var collision_set := {}
var seed_value := 2026
var edits := {}
var quarry
var flood
var flood_enabled := false
var sectors := {}
var dirty := {}
const MAX_EDITS = 37249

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

static func water_at(position: Vector3) -> Dictionary:
	if lake_ratio(position.x,position.z)<1.0 and height_at(position.x,position.z)<LAKE_LEVEL:
		return {"level":LAKE_LEVEL,"velocity":Vector3.ZERO}
	if absf(position.z)>HALF or absf(position.x-river_x(position.z))>5.8:
		return {}
	if height_at(position.x,position.z)>=WATER:
		return {}
	return {"level":WATER,"velocity":Vector3(cos(position.z*0.055)*0.44,0,1).normalized()*2.2}

static func cave_open(x: float,z: float) -> bool:
	return absf(z)<4.0 and ((x>19 and x<27) or (x>53 and x<61))

func build(seed_number: int,removed: Dictionary,terrain_edits: Dictionary = {},voxel_edits = {},wide: bool = false,water_state = {},dynamic_water: bool = false) -> void:
	flood_enabled = dynamic_water
	half_extent = WIDE_HALF if wide else HALF
	streaming = wide
	total_sectors = int(pow(float(2*half_extent)/SECTOR,2))
	edits = sanitize_edits(terrain_edits,half_extent)
	seed_value = seed_number
	damage = removed.duplicate(true)
	terrain_material = Catalog.material(Color.WHITE)
	terrain_material.vertex_color_use_as_albedo = true
	terrain_material.cull_mode = BaseMaterial3D.CULL_DISABLED
	water_material = Catalog.material(Color(0.18,0.48,0.66,0.73))
	water_material.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	water_material.cull_mode = BaseMaterial3D.CULL_DISABLED
	water_material.roughness = 0.25
	if streaming:
		update_stream([Vector3.ZERO],2)
	else:
		for x in range(-half_extent,half_extent,SECTOR):
			for z in range(-half_extent,half_extent,SECTOR):
				build_sector(x,z)
	build_river()
	build_lake()
	flood = SurfaceWater.new()
	add_child(flood)
	flood.setup(water_material)
	flood.restore(water_state)
	flood.refresh_cells(self)
	flood.visible = flood_enabled
	if flood_enabled:
		flood.rebuild_visual(self)
	build_cave()
	quarry = Quarry.new()
	add_child(quarry)
	quarry.build(voxel_edits)
	build_scenery()
	if streaming:
		build_outer_scenery()
	update_collision_regions([],false)

func terrain_vertex(surface: SurfaceTool,x: float,z: float) -> void:
	var y := vertex_height(x,z)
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
	surface.set_color(color.lightened(maxf(0,variation)).darkened(maxf(0,-variation)))
	surface.add_vertex(Vector3(x,y,z))

func build_sector(sx: int,sz: int) -> void:
	var surface := SurfaceTool.new()
	surface.begin(Mesh.PRIMITIVE_TRIANGLES)
	surface.set_material(terrain_material)
	for x in range(sx,sx+SECTOR,STEP):
		for z in range(sz,sz+SECTOR,STEP):
			if cave_open(x+STEP*0.5,z+STEP*0.5) or quarry_area(x+STEP*0.5,z+STEP*0.5):
				continue
			terrain_vertex(surface,x,z)
			terrain_vertex(surface,x+STEP,z)
			terrain_vertex(surface,x,z+STEP)
			terrain_vertex(surface,x+STEP,z)
			terrain_vertex(surface,x+STEP,z+STEP)
			terrain_vertex(surface,x,z+STEP)
	var mesh: ArrayMesh = null
	# The quarry occupies one complete heightfield sector.
	if not quarry_area(sx+SECTOR*0.5,sz+SECTOR*0.5):
		surface.generate_normals()
		mesh = surface.commit()
	var key := Vector2i(sx,sz)
	if sectors.has(key):
		var previous: StaticBody3D = sectors[key]
		remove_child(previous)
		previous.queue_free()
	else:
		sector_count += 1
	var body := StaticBody3D.new()
	body.set_meta("editable_terrain",true)
	body.name = "Setor_%d_%d" % [sx,sz]
	add_child(body)
	if mesh!=null and mesh.get_surface_count()>0:
		var visual := MeshInstance3D.new()
		visual.mesh = mesh
		body.add_child(visual)
		var shape := mesh.create_trimesh_shape()
		if shape!=null:
			shape.backface_collision = true
			var collision := CollisionShape3D.new()
			collision.shape = shape
			body.add_child(collision)
	sectors[key] = body
	if selective_collision and not collision_set.has(key):
		body.collision_layer = 0
		body.collision_mask = 0

func build_river() -> void:
	var surface := SurfaceTool.new()
	surface.begin(Mesh.PRIMITIVE_TRIANGLES)
	surface.set_material(water_material)
	for z in range(-half_extent,half_extent,STEP):
		var a := river_x(z)
		var b := river_x(z+STEP)
		for point in [Vector3(a-5.8,WATER,z),Vector3(a+5.8,WATER,z),Vector3(b-5.8,WATER,z+STEP),
			Vector3(a+5.8,WATER,z),Vector3(b+5.8,WATER,z+STEP),Vector3(b-5.8,WATER,z+STEP)]:
			surface.add_vertex(point)
	surface.generate_normals()
	var mesh := MeshInstance3D.new()
	mesh.name = "Rio"
	mesh.mesh = surface.commit()
	add_child(mesh)

func solid(position: Vector3,size: Vector3,color: Color) -> StaticBody3D:
	var body := StaticBody3D.new()
	add_child(body)
	body.position = position
	var shape := BoxShape3D.new()
	shape.size = size
	var collision := CollisionShape3D.new()
	collision.shape = shape
	body.add_child(collision)
	Catalog.box(body,size,color)
	return body

func build_cave() -> void:
	# A passagem possui solo, paredes e teto com colisões próprias.
	# As aberturas no terreno evitam uma camada invisível na entrada.
	var rock := Color("#77776f")
	var floor := solid(Vector3(40,-0.3,0),Vector3(44,0.6,8),Color("#686c64"))
	floor.name = "Piso_caverna"
	for side in [-1,1]:
		solid(Vector3(40,1.8,4.2*side),Vector3(33,3.6,0.8),rock)
	solid(Vector3(40,3.9,0),Vector3(29,0.6,8.8),rock)
	# Marcadores discretos nas entradas, sem bloquear a passagem.
	for x in [20,60]:
		for z in [-5,5]:
			solid(Vector3(x,0.65,z),Vector3(0.6,1.3,0.6),Color("#a09a83"))

func build_scenery() -> void:
	var rng := RandomNumberGenerator.new()
	rng.seed = seed_value
	for i in 84:
		var x := rng.randf_range(-88,88)
		var z := rng.randf_range(-88,88)
		if Vector2(x,z).length()<16 or absf(x-river_x(z))<12 or (x>15 and x<65 and absf(z)<13) or (x>=22 and x<=50 and z>=22 and z<=50) or lake_ratio(x,z)<1.25:
			continue
		var key := str(i)
		var scale_value := rng.randf_range(0.7,1.5)
		if float(damage.get(key,0))>=1:
			continue
		var y := surface_height(x,z)
		var tree := i%3!=0
		var size := Vector3(0.48,3.0,0.48)*scale_value if tree else Vector3(1.7,1.1,1.4)*scale_value
		var body := solid(Vector3(x,y+size.y*0.5,z),size,Color("#796348") if tree else Color("#8e9188"))
		body.set_meta("scenery_id",key)
		body.set_meta("scenery_color",Color("#796348") if tree else Color("#8e9188"))
		if tree:
			Catalog.box(body,Vector3(1.8,1.5,1.8)*scale_value,Color("#567a4d"),Vector3(0,size.y*0.45,0))
		scenery[key] = body

func damage_prop(key: String,amount: float) -> Dictionary:
	if not scenery.has(key):
		return {}
	var value := clampf(float(damage.get(key,0))+amount,0,1)
	damage[key] = value
	if value<1:
		return {}
	var body: StaticBody3D = scenery[key]
	var result := {"position":body.global_position,"color":body.get_meta("scenery_color")}
	scenery.erase(key)
	remove_child(body)
	body.queue_free()
	return result

static func edit_key(x: int,z: int) -> String:
	return "%d:%d" % [x,z]

static func sanitize_edits(raw: Dictionary,extent: int = HALF) -> Dictionary:
	var clean := {}
	for key in raw:
		if clean.size()>=MAX_EDITS:
			break
		if not key is String:
			continue
		var coords: PackedStringArray = key.split(":")
		if coords.size()!=2 or not coords[0].is_valid_int() or not coords[1].is_valid_int():
			continue
		var x := int(coords[0])
		var z := int(coords[1])
		if absi(x)>extent or absi(z)>extent or x%STEP!=0 or z%STEP!=0:
			continue
		if raw[key] is float or raw[key] is int:
			clean[edit_key(x,z)] = clampf(float(raw[key]),-12,6)
	return clean

func vertex_height(x: float,z: float) -> float:
	return height_at(x,z)+float(edits.get(edit_key(roundi(x),roundi(z)),0))

func surface_height(x: float,z: float) -> float:
	var x0 := floori(x/STEP)*STEP
	var z0 := floori(z/STEP)*STEP
	var u := (x-x0)/STEP
	var v := (z-z0)/STEP
	var a := vertex_height(x0,z0)
	var b := vertex_height(x0+STEP,z0)
	var c := vertex_height(x0,z0+STEP)
	var d := vertex_height(x0+STEP,z0+STEP)
	return a+(b-a)*u+(c-a)*v if u+v<=1 else d+(c-d)*(1-u)+(b-d)*(1-v)

func river_sample(position: Vector3) -> Dictionary:
	var base := base_water_sample(position)
	if not base.is_empty():
		return base
	if flood_enabled and is_instance_valid(flood):
		return flood.sample(position)
	return {}

func base_water_sample(position: Vector3) -> Dictionary:
	if lake_ratio(position.x,position.z)<1.0 and surface_height(position.x,position.z)<LAKE_LEVEL:
		return {"level":LAKE_LEVEL,"velocity":Vector3.ZERO}
	if absf(position.z)>half_extent or absf(position.x-river_x(position.z))>5.8 or surface_height(position.x,position.z)>=WATER:
		return {}
	return {"level":WATER,"velocity":Vector3(cos(position.z*0.055)*0.44,0,1).normalized()*2.2}

func mark_vertex(x: int,z: int) -> void:
	# A vertex at a sector boundary belongs to both adjacent meshes.
	var sx := floori(float(x)/SECTOR)*SECTOR
	var sz := floori(float(z)/SECTOR)*SECTOR
	for dx in [0,-SECTOR] if x%SECTOR==0 else [0]:
		for dz in [0,-SECTOR] if z%SECTOR==0 else [0]:
			var key := Vector2i(sx+int(dx),sz+int(dz))
			if sectors.has(key):
				dirty[key] = true

func sculpt(center: Vector3,radius: float,amount: float) -> bool:
	var changed := false
	for x in range(maxi(-half_extent,ceili((center.x-radius)/STEP)*STEP),mini(half_extent,floori((center.x+radius)/STEP)*STEP)+1,STEP):
		for z in range(maxi(-half_extent,ceili((center.z-radius)/STEP)*STEP),mini(half_extent,floori((center.z+radius)/STEP)*STEP)+1,STEP):
			# Protect the separate cave structure and its portals.
			if (x>=16 and x<=64 and absf(z)<9) or (x>=24 and x<=48 and z>=24 and z<=48):
				continue
			var dist := Vector2(x-center.x,z-center.z).length()
			if dist>=radius:
				continue
			var key := edit_key(x,z)
			var old := float(edits.get(key,0))
			var next := clampf(old+amount*(1.0-dist/radius),-12,6)
			if not is_equal_approx(old,next):
				edits[key] = next
				mark_vertex(x,z)
				changed = true
	if changed and is_instance_valid(flood):
		flood.dirty = true
	return changed

func flush_edits(limit: int = 4) -> void:
	var keys := dirty.keys()
	for i in mini(limit,keys.size()):
		var key: Vector2i = keys[i]
		dirty.erase(key)
		if sectors.has(key):
			build_sector(key.x,key.y)
	# Re-seat props on the updated terrain; no extra simulated rigid bodies.
	if not keys.is_empty():
		for body in scenery.values():
			var shape: BoxShape3D = body.get_child(0).shape
			body.position.y = surface_height(body.position.x,body.position.z)+shape.size.y*0.5

static func quarry_area(x: float,z: float) -> bool:
	return x>=24 and x<48 and z>=24 and z<48

func build_lake() -> void:
	var surface := SurfaceTool.new()
	surface.begin(Mesh.PRIMITIVE_TRIANGLES)
	surface.set_material(water_material)
	var center := Vector3(LAKE_CENTER.x,LAKE_LEVEL,LAKE_CENTER.y)
	for i in 64:
		var a := TAU*float(i)/64.0
		var b := TAU*float(i+1)/64.0
		surface.add_vertex(center)
		surface.add_vertex(center+Vector3(cos(a)*LAKE_RADIUS.x,0,sin(a)*LAKE_RADIUS.y))
		surface.add_vertex(center+Vector3(cos(b)*LAKE_RADIUS.x,0,sin(b)*LAKE_RADIUS.y))
	surface.generate_normals()
	var visual := MeshInstance3D.new()
	visual.name = "Lago"
	visual.mesh = surface.commit()
	add_child(visual)

func update_collision_regions(points: Array,enabled: bool) -> void:
	selective_collision = enabled
	var wanted := {}
	if enabled:
		# Keep a 3x3 neighbourhood around every machine, character and camera focus.
		# Meshes remain visible; only distant heightfield collisions are disabled.
		for point in points:
			var sx := floori(float(point.x)/SECTOR)*SECTOR
			var sz := floori(float(point.z)/SECTOR)*SECTOR
			for dx in [-SECTOR,0,SECTOR]:
				for dz in [-SECTOR,0,SECTOR]:
					var key := Vector2i(sx+dx,sz+dz)
					if sectors.has(key):
						wanted[key] = true
	else:
		for key in sectors:
			wanted[key] = true
	collision_set = wanted
	active_sectors = wanted.size()
	for key in sectors:
		var body: StaticBody3D = sectors[key]
		var layer := 1 if wanted.has(key) else 0
		if body.collision_layer!=layer:
			body.collision_layer = layer
			body.collision_mask = layer

func region_keys(points: Array,radius: int) -> Dictionary:
	var wanted := {}
	for point in points:
		var sx := floori(float(point.x)/SECTOR)*SECTOR
		var sz := floori(float(point.z)/SECTOR)*SECTOR
		for dx in range(-radius,radius+1):
			for dz in range(-radius,radius+1):
				var key := Vector2i(sx+dx*SECTOR,sz+dz*SECTOR)
				if key.x>=-half_extent and key.x<half_extent and key.y>=-half_extent and key.y<half_extent:
					wanted[key] = true
	return wanted

func update_stream(points: Array,radius: int = 2,machines: Array = []) -> void:
	if not streaming:
		return
	var wanted := region_keys(points,radius)
	wanted.merge(region_keys(machines,1),true)
	# Retain an extra ring until it leaves the larger neighbourhood.
	var retain := region_keys(points,radius+1)
	retain.merge(region_keys(machines,2),true)
	for key in wanted:
		if not sectors.has(key):
			build_sector(key.x,key.y)
	for key in sectors.keys():
		if retain.has(key):
			continue
		var body: StaticBody3D = sectors[key]
		remove_child(body)
		body.queue_free()
		sectors.erase(key)
		dirty.erase(key)
	sector_count = sectors.size()
	if flood_enabled and is_instance_valid(flood):
		flood.rebuild_visual(self)

func build_outer_scenery() -> void:
	var rng := RandomNumberGenerator.new()
	rng.seed = seed_value+193741
	for i in 160:
		var x := rng.randf_range(-184,184)
		var z := rng.randf_range(-184,184)
		var scale_value := rng.randf_range(0.7,1.6)
		var id := "outer_%d" % i
		if (absf(x)<100 and absf(z)<100) or absf(x-river_x(z))<12 or float(damage.get(id,0))>=1:
			continue
		var tree := i%3!=0
		var size := Vector3(0.48,3.0,0.48)*scale_value if tree else Vector3(1.7,1.1,1.4)*scale_value
		var color := Color("#796348") if tree else Color("#8e9188")
		var body := solid(Vector3(x,surface_height(x,z)+size.y*0.5,z),size,color)
		body.set_meta("scenery_id",id)
		body.set_meta("scenery_color",color)
		if tree:
			Catalog.box(body,Vector3(1.8,1.5,1.8)*scale_value,Color("#567a4d"),Vector3(0,size.y*0.45,0))
		scenery[id] = body

func set_flood_enabled(value: bool) -> void:
	flood_enabled = value
	flood.visible = value
	if value:
		flood.dirty = true
		flood.refresh_cells(self)
		flood.rebuild_visual(self)

func water_step(delta: float) -> void:
	if flood_enabled:
		flood.step(self,delta)
