extends SceneTree
const Terrain = preload("res://src/terrain_batch.gd")
const Native = preload("res://src/native_terrain.gd")
const Valley = preload("res://src/open_valley.gd")
const Workshop = preload("res://src/workshop.gd")
const Circuit = preload("res://src/circuit.gd")
const Fluids = preload("res://src/fluid_network.gd")
const Quarry = preload("res://src/voxel_quarry.gd")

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
	for v in [valley,fallback]:
		v.quarry.carve(Vector3i(3,3,5))
		v.mine_water.add(Quarry.cell_center(Vector3i(3,4,5)),4.0)
		v.cave_water.add(Vector3(39,0,1),4.0)
	for tick in 20:
		valley.mine_water.step(0.25,native,3)
		valley.cave_water.step(0.25,native,3)
		fallback.mine_water.step(0.25)
		fallback.cave_water.step(0.25)
		if valley.mine_water.last_backend!="C++" or valley.cave_water.last_backend!="C++":
			printerr("BRIDGE FAIL: água subterrânea sem núcleo")
			quit(11)
			return
		for pair in [[valley.mine_water,fallback.mine_water],[valley.cave_water,fallback.cave_water]]:
			if pair[0].water.keys()!=pair[1].water.keys():
				printerr("BRIDGE FAIL: ordem de células subterrâneas ",tick)
				quit(12)
				return
			for c in pair[0].water:
				if absf(pair[0].amount(c)-pair[1].amount(c))>0.00000001:
					printerr("BRIDGE FAIL: volume subterrâneo ",tick," ",c)
					quit(13)
					return
	print("BRIDGE UNDERGROUND: PASS")
	# Direct comparison on identical scene snapshots. No physics frame between backends.
	world.circuit_demo()
	var saved: Dictionary = world.world_data()
	var ports: Dictionary = world.network.topology().terminals
	for i in 8:
		Circuit.solve(world.parts,ports,0.0166667,{})
	var reference := {}
	for id in world.parts:
		var p = world.parts[id]
		reference[id] = [p.measured_voltage,p.amps,p.cap_voltage,p.charge]
	world.restore_world(saved)
	ports = world.network.topology().terminals
	for i in 8:
		if not Circuit.solve(world.parts,ports,0.0166667,{},native,3):
			printerr("BRIDGE FAIL: circuito sem núcleo")
			quit(14)
			return
	for id in world.parts:
		var p = world.parts[id]
		var values := [p.measured_voltage,p.amps,p.cap_voltage,p.charge]
		for j in values.size():
			if absf(values[j]-reference[id][j])>0.00001:
				printerr("BRIDGE FAIL: circuito ",id," ",j)
				quit(15)
				return
	print("BRIDGE CIRCUIT: PASS")
	world.fluid_demo()
	saved = world.world_data()
	world.parts[3].power = 1.0
	world.parts[3].live_input = 1.0
	world.parts[4].live_input = 0.75
	world.parts[5].live_input = 1.0
	for i in 8:
		Fluids.solve(world.parts,world.network.links,0.0166667,true)
	reference.clear()
	for id in world.parts:
		var p = world.parts[id]
		reference[id] = [p.pressure,p.fluid_volume,p.extension,p.fluid_force]
	world.restore_world(saved)
	world.parts[3].power = 1.0
	world.parts[3].live_input = 1.0
	world.parts[4].live_input = 0.75
	world.parts[5].live_input = 1.0
	for i in 8:
		if not Fluids.solve(world.parts,world.network.links,0.0166667,true,native,3):
			printerr("BRIDGE FAIL: fluidos sem núcleo")
			quit(16)
			return
	for id in world.parts:
		var p = world.parts[id]
		var values := [p.pressure,p.fluid_volume,p.extension,p.fluid_force]
		for j in values.size():
			if absf(values[j]-reference[id][j])>0.00001:
				printerr("BRIDGE FAIL: fluidos ",id," ",j," esperado=",reference[id][j]," atual=",values[j])
				quit(17)
				return
	print("BRIDGE FLUID: PASS")
	# A compressor, a charged tank and two pneumatic cylinders sharing the same flow.
	world.clear_world()
	var compressor = world.spawn("compressor",Vector3(-4,2,0))
	var tank = world.spawn("air_tank",Vector3(-2,2,0))
	var cylinder_a = world.spawn("pneumatic",Vector3(0,2,0))
	var load_a = world.spawn("block",Vector3(0,3,0))
	var cylinder_b = world.spawn("pneumatic",Vector3(2,2,0))
	var load_b = world.spawn("block",Vector3(2,3,0))
	for connection in [[compressor,tank,"hose"],[tank,cylinder_a,"hose"],[tank,cylinder_b,"hose"],[cylinder_a,load_a,"fluid_actuator"],[cylinder_b,load_b,"fluid_actuator"]]:
		if not world.network.connect_parts(connection[0],connection[1],connection[2]).is_empty():
			printerr("BRIDGE FAIL: montagem pneumática inválida")
			quit(18)
			return
	tank.fluid_volume = tank.fluid_capacity*0.5
	tank.pressure = tank.pressure_limit*0.5
	compressor.power = 1.0
	compressor.live_input = 1.0
	cylinder_a.live_input = 1.0
	cylinder_b.live_input = 1.0
	saved = world.world_data()
	for i in 8:
		Fluids.solve(world.parts,world.network.links,0.0166667,true)
	reference.clear()
	for id in world.parts:
		var p = world.parts[id]
		reference[id] = [p.pressure,p.fluid_volume,p.extension,p.fluid_force]
	world.restore_world(saved)
	world.parts[1].power = 1.0
	world.parts[1].live_input = 1.0
	world.parts[3].live_input = 1.0
	world.parts[5].live_input = 1.0
	for i in 8:
		if not Fluids.solve(world.parts,world.network.links,0.0166667,true,native,3):
			printerr("BRIDGE FAIL: pneumática sem núcleo")
			quit(19)
			return
	for id in world.parts:
		var p = world.parts[id]
		var values := [p.pressure,p.fluid_volume,p.extension,p.fluid_force]
		for j in values.size():
			if absf(values[j]-reference[id][j])>0.00001:
				printerr("BRIDGE FAIL: pneumática ",id," ",j," esperado=",reference[id][j]," atual=",values[j])
				quit(20)
				return
	print("BRIDGE PNEUMATIC: PASS")
	var prefetch = preload("res://src/native_prefetch.gd").new()
	var prefetch_keys := [Vector2i(-24,0),Vector2i(0,0),Vector2i(24,0)]
	var prefetch_edits := {"0:0":-1.0}
	prefetch.launch(prefetch_keys,prefetch_edits,2)
	prefetch_edits["0:0"] = -3.0
	var prefetched: Array = prefetch.collect()
	var expected_prefetch: Array = native.calculate(prefetch_keys,{"0:0":-1.0},1)
	if not prefetch.used_native or prefetched!=expected_prefetch:
		printerr("BRIDGE FAIL: pré-cálculo nativo ou snapshot")
		quit(21)
		return
	print("BRIDGE PREFETCH: PASS")
	world.clear_world()
	var inert = world.spawn("block",Vector3.ZERO)
	inert.rpm = 123.0
	inert.available_torque = 45.0
	world.network.native_enabled = true
	world.network.solve_mechanical(world.parts,world.network.topology(),{})
	if world.network.mechanical_backend!="Inativo" or inert.rpm!=0 or inert.available_torque!=0 or not world.network.native_ids.is_empty():
		printerr("BRIDGE FAIL: montagem passiva")
		quit(22)
		return
	var flywheel = world.spawn("flywheel",Vector3(2,0,0))
	flywheel.previous_rpm = 50.0
	world.network.solve_mechanical(world.parts,world.network.topology(),{})
	if world.network.mechanical_backend!="C++" or world.network.native_ids.size()!=1 or absf(flywheel.rpm-48.33)>0.00001:
		printerr("BRIDGE FAIL: inércia isolada")
		quit(23)
		return
	print("BRIDGE PASSIVE: PASS")
	print("BRIDGE RESULT: PASS")
	quit()
