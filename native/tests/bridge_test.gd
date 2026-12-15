extends SceneTree
const Terrain = preload("res://src/terrain_batch.gd")
const Native = preload("res://src/native_terrain.gd")
const Valley = preload("res://src/open_valley.gd")
const Workshop = preload("res://src/workshop.gd")

func _initialize() -> void:
	call_deferred("run")

func run() -> void:
	var native := Native.new()
	var keys: Array = [Vector2i(0,0),Vector2i(-24,0),Vector2i(-48,0),Vector2i(24,24),Vector2i(24,0),Vector2i(48,-48),Vector2i(-192,168)]
	var edits := {"0:0":-3.0,"-28:0":-1.0,"62:-42":2.0}
	var actual := native.calculate(keys,edits,3)
	if actual.size()!=keys.size():
		printerr("BRIDGE FAIL: extensão não carregada ou lote inválido")
		quit(1)
		return
	for i in keys.size():
		var expected := Terrain.generate(keys[i],edits)
		for field in [Mesh.ARRAY_VERTEX,Mesh.ARRAY_NORMAL,Mesh.ARRAY_COLOR]:
			if actual[i][field].size()!=expected[field].size():
				quit(2)
				return
			for j in expected[field].size():
				if not actual[i][field][j].is_equal_approx(expected[field][j]):
					printerr("BRIDGE FAIL: divergência ",keys[i]," ",field," ",j)
					quit(3)
					return
	var all_keys: Array = []
	for x in range(-192,192,24):
		for z in range(-192,192,24):
			all_keys.append(Vector2i(x,z))
	for workers in [1,3]:
		var native_times: Array[float] = []
		var script_times: Array[float] = []
		for i in 6:
			var start := Time.get_ticks_usec()
			var packed := native.calculate(all_keys,{},workers)
			var native_ms := (Time.get_ticks_usec()-start)/1000.0
			start = Time.get_ticks_usec()
			var script := Terrain.new().calculate(all_keys,{},workers)
			var script_ms := (Time.get_ticks_usec()-start)/1000.0
			if packed.size()!=256 or script.size()!=256:
				quit(4)
				return
			if i>0:
				native_times.append(native_ms)
				script_times.append(script_ms)
		native_times.sort()
		script_times.sort()
		print("BRIDGE BENCH workers=",workers," native_ms=",native_times[2]," gdscript_ms=",script_times[2]," participants=",native.participants)
	var valley := Valley.new()
	root.add_child(valley)
	valley.build(2026,{})
	if valley.native_batches<1 or valley.last_batch_backend!="C++":
		printerr("BRIDGE FAIL: vale não utilizou núcleo")
		quit(5)
		return
	# Direct batch on a new valley exercises fallback without changing saves.
	var fallback := Valley.new()
	root.add_child(fallback)
	fallback.native_terrain_enabled = false
	fallback.build(2026,{})
	if fallback.native_batches!=0 or fallback.last_batch_backend!="GDScript":
		quit(6)
		return
	valley.set_flood_enabled(true)
	fallback.set_flood_enabled(true)
	for v in [valley,fallback]:
		v.sculpt(Vector3(0,0,0),5,-2)
		v.flood.refresh_cells(v)
		v.flood.depths[Vector2i(0,0)] = 1.8
		v.flood.depths[Vector2i(-1,0)] = 0.8
	for tick in 20:
		valley.flood.step(valley,0.25)
		fallback.flood.step(fallback,0.25)
		if valley.flood.last_backend!="C++":
			printerr("BRIDGE FAIL: água superficial sem núcleo")
			quit(7)
			return
		for c in valley.flood.cells:
			var a: float = valley.flood.depths.get(c,0)
			var b: float = fallback.flood.depths.get(c,0)
			if absf(a-b)>0.00001 or not Vector3(valley.flood.flow.get(c,Vector3.ZERO)).is_equal_approx(Vector3(fallback.flood.flow.get(c,Vector3.ZERO))):
				printerr("BRIDGE FAIL: divergência hídrica ",tick," ",c," ",a," ",b)
				quit(8)
				return
	print("BRIDGE WATER: PASS — 20 passos equivalentes")
	var world = Workshop.new()
	root.add_child(world)
	await process_frame
	world.demo()
	var net = world.network
	var motor = world.parts[2]
	motor.power = 1.0
	motor.live_input = 1.0
	var powered := {2:true}
	var graph: Dictionary = net.topology()
	net.native_enabled = false
	net.solve_mechanical(world.parts,graph,powered)
	var expected := {}
	for id in world.parts:
		expected[id] = Vector2(world.parts[id].rpm,world.parts[id].available_torque)
	net.native_enabled = true
	net.native_workers = 3
	net.solve_mechanical(world.parts,graph,powered)
	if net.mechanical_backend!="C++":
		printerr("BRIDGE FAIL: transmissão sem núcleo")
		quit(9)
		return
	for id in world.parts:
		if not Vector2(world.parts[id].rpm,world.parts[id].available_torque).is_equal_approx(expected[id]):
			printerr("BRIDGE FAIL: divergência mecânica ",id)
			quit(10)
			return
	print("BRIDGE MECHANICAL: PASS")
	print("BRIDGE RESULT: PASS")
	quit()
