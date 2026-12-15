extends Node3D
## Sparse shallow surface cells, not a 3D fluid solver.
const STEP = 2.0
const MAX_CELLS = 2048
const DIRS = [Vector2i.RIGHT,Vector2i.LEFT,Vector2i.UP,Vector2i.DOWN]
var cells := {}
var depths := {}
var flow := {}
var pump_cells := {}
var beds := {}
var sources := {}
var dirty := true
var visual: MeshInstance3D
var material: StandardMaterial3D
var native_graph_dirty := true
var native_keys: Array = []
var native_edges := PackedInt32Array()
var native_sills := PackedFloat64Array()
var native_packed := PackedFloat64Array()
var last_backend := "GDScript"
var native_participants := 0

func setup(mat: StandardMaterial3D) -> void:
	material = mat
	visual = MeshInstance3D.new()
	add_child(visual)

static func cell_at(p: Vector3) -> Vector2i:
	return Vector2i(floori(p.x/STEP),floori(p.z/STEP))

static func center(c: Vector2i) -> Vector3:
	return Vector3((c.x+0.5)*STEP,0,(c.y+0.5)*STEP)

func serialize() -> Dictionary:
	var result := {}
	for c in depths:
		if float(depths[c])>0.001:
			result["%d:%d" % [c.x,c.y]] = depths[c]
	return result

func restore(raw) -> void:
	depths.clear()
	pump_cells.clear()
	if raw is Dictionary:
		for key in raw:
			if depths.size()>=MAX_CELLS:
				break
			if not key is String:
				continue
			var fields: PackedStringArray = key.split(":")
			if fields.size()!=2 or not fields[0].is_valid_int() or not fields[1].is_valid_int():
				continue
			if not (raw[key] is float or raw[key] is int):
				continue
			var c := Vector2i(int(fields[0]),int(fields[1]))
			if absi(c.x)>96 or absi(c.y)>96:
				continue
			var value := clampf(float(raw[key]),0,24)
			if value>0.001:
				depths[c] = value
	dirty = true

func refresh_cells(valley) -> void:
	native_graph_dirty = true
	cells.clear()
	beds.clear()
	sources.clear()
	# Only edited terrain and its immediate neighbourhood participate.
	for c in depths:
		add_cell(valley,c)
	for c in pump_cells:
		add_cell(valley,c)
	for key in valley.edits:
		if cells.size()>=MAX_CELLS:
			break
		var fields: PackedStringArray = key.split(":")
		var v := Vector2i(int(fields[0])/2,int(fields[1])/2)
		for x in range(-2,2):
			for z in range(-2,2):
				add_cell(valley,v+Vector2i(x,z))
	for c in depths.keys():
		if not cells.has(c) or sources.has(c):
			depths.erase(c)
	dirty = false

func add_cell(valley,c: Vector2i) -> void:
	if cells.has(c) or cells.size()>=MAX_CELLS:
		return
	var pos := center(c)
	if absf(pos.x)>=valley.half_extent or absf(pos.z)>=valley.half_extent:
		return
	if (pos.x>=16 and pos.x<=64 and absf(pos.z)<9) or valley.quarry_area(pos.x,pos.z):
		return
	cells[c] = true
	native_graph_dirty = true
	beds[c] = valley.surface_height(pos.x,pos.z)
	var base: Dictionary = valley.base_water_sample(pos)
	if not base.is_empty():
		sources[c] = float(base.level)

func head(c: Vector2i) -> float:
	return float(sources[c]) if sources.has(c) else float(beds[c])+float(depths.get(c,0))

func step(valley,delta: float) -> void:
	if dirty:
		refresh_cells(valley)
	flow.clear()
	last_backend = "GDScript"
	native_participants = 0
	if valley.native_terrain_enabled and native_step(valley,delta):
		rebuild_visual(valley)
		return
	for c in cells:
		for d in [Vector2i.RIGHT,Vector2i.DOWN]:
			var n: Vector2i = c+d
			if not cells.has(n) or (sources.has(c) and sources.has(n)):
				continue
			var hc := head(c)
			var hn := head(n)
			if absf(hc-hn)<0.003:
				continue
			var donor: Vector2i = c if hc>hn else n
			var receiver: Vector2i = n if hc>hn else c
			var mid := (center(c)+center(n))*0.5
			var sill: float = valley.surface_height(mid.x,mid.z)
			var driving := head(donor)-maxf(head(receiver),sill)
			if driving<=0:
				continue
			var moved := minf(driving*delta*0.65,0.3)
			if not sources.has(donor):
				moved = minf(moved,float(depths.get(donor,0)))
			if not sources.has(receiver):
				moved = minf(moved,24.0-float(depths.get(receiver,0)))
			if moved<=0.00001:
				continue
			if not sources.has(donor):
				depths[donor] = maxf(0,float(depths.get(donor,0))-moved)
			if not sources.has(receiver):
				depths[receiver] = float(depths.get(receiver,0))+moved
			var velocity := (center(receiver)-center(donor)).normalized()*minf(2.5,moved/maxf(delta,0.001)*2)
			flow[donor] = Vector3(flow.get(donor,Vector3.ZERO))+velocity
			flow[receiver] = Vector3(flow.get(receiver,Vector3.ZERO))+velocity
	rebuild_visual(valley)

func sample(p: Vector3) -> Dictionary:
	var c := cell_at(p)
	if not beds.has(c) or float(depths.get(c,0))<0.015:
		return {}
	return {"level":float(beds[c])+float(depths[c]),"velocity":Vector3(flow.get(c,Vector3.ZERO)).limit_length(3.0)}

func volume() -> float:
	var total := 0.0
	for c in depths:
		total += float(depths[c])*STEP*STEP
	return total

func rebuild_visual(valley) -> void:
	var st := SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	st.set_material(material)
	var count := 0
	for c in depths:
		if not beds.has(c) or float(depths[c])<0.015:
			continue
		var p := center(c)
		var sector := Vector2i(floori(p.x/24)*24,floori(p.z/24)*24)
		if not valley.sectors.has(sector):
			continue
		var y := float(beds[c])+float(depths[c])
		var a := Vector3(p.x-1,y,p.z-1)
		var b := Vector3(p.x+1,y,p.z-1)
		var d := Vector3(p.x-1,y,p.z+1)
		var e := Vector3(p.x+1,y,p.z+1)
		for vertex in [a,b,d,b,e,d]:
			st.set_normal(Vector3.UP)
			st.add_vertex(vertex)
		count += 1
	visual.mesh = st.commit() if count>0 else null

func register_pump_area(valley,point: Vector3) -> Vector2i:
	var cell := cell_at(point)
	for x in range(-1,2):
		for z in range(-1,2):
			var c := cell+Vector2i(x,z)
			add_cell(valley,c)
			if cells.has(c):
				pump_cells[c] = true
	return cell

func transfer(valley,intake: Vector3,outlet: Vector3,requested: float) -> float:
	if requested<=0:
		return 0
	if dirty:
		refresh_cells(valley)
	var a := register_pump_area(valley,intake)
	var b := register_pump_area(valley,outlet)
	if a==b or not cells.has(a) or not cells.has(b):
		return 0
	if intake.y>head(a) or intake.y<float(beds[a])-0.15:
		return 0
	if outlet.y<float(beds[b])-0.15 or outlet.y>float(beds[b])+5.0:
		return 0
	var amount := requested
	if not sources.has(a):
		amount = minf(amount,float(depths.get(a,0))*STEP*STEP)
	if not sources.has(b):
		amount = minf(amount,(24.0-float(depths.get(b,0)))*STEP*STEP)
	if amount<=0:
		return 0
	if not sources.has(a):
		depths[a] = maxf(0,float(depths.get(a,0))-amount/(STEP*STEP))
	if not sources.has(b):
		depths[b] = float(depths.get(b,0))+amount/(STEP*STEP)
	return amount

func available_at(valley,point: Vector3) -> float:
	if dirty:
		refresh_cells(valley)
	var c := register_pump_area(valley,point)
	if not cells.has(c) or point.y>head(c) or point.y<float(beds[c])-0.15:
		return 0
	return 1000000.0 if sources.has(c) else float(depths.get(c,0))*STEP*STEP

func room_at(valley,point: Vector3) -> float:
	if dirty:
		refresh_cells(valley)
	var c := register_pump_area(valley,point)
	if not cells.has(c) or point.y<float(beds[c])-0.15 or point.y>float(beds[c])+5:
		return 0
	return 1000000.0 if sources.has(c) else (24.0-float(depths.get(c,0)))*STEP*STEP

func take_at(valley,point: Vector3,v: float) -> float:
	var moved := minf(maxf(0,v),available_at(valley,point))
	var c := cell_at(point)
	if moved>0 and not sources.has(c):
		depths[c] = maxf(0,float(depths.get(c,0))-moved/(STEP*STEP))
	return moved

func add_at(valley,point: Vector3,v: float) -> float:
	var moved := minf(maxf(0,v),room_at(valley,point))
	var c := cell_at(point)
	if moved>0 and not sources.has(c):
		depths[c] = float(depths.get(c,0))+moved/(STEP*STEP)
	return moved

func rain(valley,depth: float) -> float:
	if depth<=0:
		return 0
	if dirty:
		refresh_cells(valley)
	var total := 0.0
	for c in cells:
		if sources.has(c):
			continue
		var added := minf(depth,24.0-float(depths.get(c,0)))
		if added>0:
			depths[c] = float(depths.get(c,0))+added
			total += added*STEP*STEP
	return total

func rebuild_native_graph(valley) -> void:
	native_keys = cells.keys()
	native_edges.clear()
	native_sills.clear()
	var indices := {}
	for i in native_keys.size():
		indices[native_keys[i]] = i
	for i in native_keys.size():
		var c: Vector2i = native_keys[i]
		for d in [Vector2i.RIGHT,Vector2i.DOWN]:
			var n: Vector2i = c+d
			if not indices.has(n) or (sources.has(c) and sources.has(n)):
				continue
			native_edges.append(i)
			native_edges.append(indices[n])
			native_edges.append(0 if d==Vector2i.RIGHT else 1)
			var mid := (center(c)+center(n))*0.5
			native_sills.append(valley.surface_height(mid.x,mid.z))
	native_graph_dirty = false

func native_step(valley,delta: float) -> bool:
	if not valley.native_terrain.available() or cells.is_empty():
		return false
	if native_graph_dirty:
		rebuild_native_graph(valley)
	native_packed.resize(native_keys.size()*4)
	for i in native_keys.size():
		var c: Vector2i = native_keys[i]
		native_packed[i*4] = float(beds[c])
		native_packed[i*4+1] = float(depths.get(c,0))
		native_packed[i*4+2] = float(sources.get(c,0))
		native_packed[i*4+3] = 1.0 if sources.has(c) else 0.0
	var workers: int = preload("res://src/terrain_batch.gd").worker_count(valley.worker_mode,OS.get_processor_count(),OS.has_feature("mobile"))
	var result: PackedFloat64Array = valley.native_terrain.surface_step(native_packed,native_edges,native_sills,delta,workers)
	if result.size()!=native_packed.size():
		return false
	var inserted: Array = []
	for i in native_keys.size():
		var c: Vector2i = native_keys[i]
		var first := int(result[i*4+3])
		if not sources.has(c):
			if depths.has(c):
				depths[c] = result[i*4]
			elif first!=4294967295:
				inserted.append([first,i])
		if first!=4294967295:
			flow[c] = Vector3(result[i*4+1],0,result[i*4+2])
	# Keep insertion order of newly wetted cells consistent with the original edge scan.
	inserted.sort_custom(func(a,b): return a[0]<b[0] or (a[0]==b[0] and a[1]<b[1]))
	for item in inserted:
		var i: int = item[1]
		depths[native_keys[i]] = result[i*4]
	last_backend = "C++"
	native_participants = valley.native_terrain.participants
	return true
