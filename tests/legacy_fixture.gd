extends SceneTree
const Workshop = preload("res://src/workshop.gd")
const Catalog = preload("res://src/catalog.gd")
const PortableSave = preload("res://src/portable_save.gd")
func _initialize() -> void:
	call_deferred("run")
func run() -> void:
	var world = Workshop.new()
	root.add_child(world)
	await process_frame
	world.clear_world()
	var i := 0
	for kind in Catalog.ITEMS:
		world.spawn(kind,Vector3(i%10*2,2,(i/10)*2))
		i += 1
	world.valley_seed = 20261214
	world.snap_step = 0
	world.panel_config[0].name = "Tração"
	world.panel_config[0].mode = 1
	world.panel_config[0].value = 0.7
	var state: Dictionary = world.world_data()
	state["fixture_extra"] = {"preserve":true}
	state.parts[0]["fixture_part_extra"] = "não descartar"
	var error := PortableSave.validate(state)
	if not error.is_empty():
		push_error(error)
		quit(1)
		return
	var file := FileAccess.open(OS.get_environment("MSL_LEGACY_FIXTURE"),FileAccess.WRITE)
	if file==null:
		quit(1)
		return
	file.store_string(PortableSave.encode(state,"world"))
	file.close()
	print("LEGACY FIXTURE: PASS")
	quit(0)
