extends SceneTree
const Workshop = preload("res://src/workshop.gd")
const Catalog = preload("res://src/catalog.gd")

func _initialize() -> void:
	call_deferred("run")

func check(condition: bool, description: String) -> bool:
	if not condition:
		push_error("TEST FAILURE: "+description)
	return condition

func run() -> void:
	var world = Workshop.new()
	root.add_child(world)
	await process_frame
	world.demo()
	world.toggle_run()
	await physics_frame
	await physics_frame
	var ok := check(is_equal_approx(world.parts[4].rpm,-60.0),"relação 12:24")
	ok = check(world.parts[5].screen.text == "-60 RPM","display") and ok
	world.parts[2].channel = 1
	world.channels[0] = -0.5
	await physics_frame
	await physics_frame
	ok = check(is_equal_approx(world.parts[4].rpm,30.0),"canal ao vivo") and ok
	world.reset_run()
	ok = check(not world.running and world.parts.size()==7,"reset") and ok
	world.select_part(world.parts[2])
	var assembly: Dictionary = world.assembly_data()
	ok = check(assembly.parts.size()==5,"montagem conectada") and ok
	var state: Dictionary = world.world_data()
	world.restore_world(state)
	ok = check(world.parts.size()==7 and world.network.links.size()==4,"serialização") and ok
	for kind in Catalog.ITEMS:
		world.spawn(kind,Vector3(10,2,10))
	await process_frame
	ok = check(world.parts.size()==7+Catalog.ITEMS.size(),"catálogo completo") and ok
	print("TEST RESULT: ", "PASS" if ok else "FAIL")
	quit(0 if ok else 1)
