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
	if "--fallback" in OS.get_cmdline_user_args():
		world.terrain_native = false
		if is_instance_valid(world.valley):
			world.valley.native_terrain_enabled = false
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
	world.clear_world()
	var battery = world.spawn("battery",Vector3(-3,0.25,0))
	var motor = world.spawn("motor",Vector3(-1,0.25,0))
	var lever = world.spawn("lever",Vector3(1,0.2,0))
	var comparator = world.spawn("comparator",Vector3(2,0.2,0))
	var lamp = world.spawn("led",Vector3(3,0.2,0))
	var lens = world.spawn("camera",Vector3(4,1,0))
	world.network.connect_parts(battery,motor,"wire")
	world.network.connect_parts(lever,motor,"signal")
	world.network.connect_parts(lever,comparator,"signal")
	world.network.connect_parts(comparator,lamp,"signal")
	world.network.connect_parts(battery,lamp,"wire")
	lever.set_control(-0.5)
	world.toggle_run()
	await physics_frame
	await physics_frame
	ok = check(is_equal_approx(motor.rpm,-60.0),"alavanca bipolar") and ok
	lever.set_control(0.75)
	await physics_frame
	await physics_frame
	ok = check(lamp.power>0.0,"comparador aciona LED") and ok
	world.select_part(lens)
	world.view_selected_camera()
	ok = check(root.get_camera_3d()==lens.camera_node,"câmera embarcada") and ok
	world.set_camera_mode(1)
	ok = check(root.get_camera_3d()==world.camera,"câmera livre") and ok
	world.toggle_run()
	world.panel_config[0].name = "Tração"
	world.panel_config[0].mode = 1
	world.panel_config[0].value = 0.8
	var saved: Dictionary = world.world_data()
	world.restore_world(saved)
	ok = check(world.panel_config[0].name=="Tração" and is_zero_approx(world.channels[0]),"painel persistente e retorno") and ok
	world.clear_world()
	var source = world.spawn("battery",Vector3(-4,2,0))
	var drive = world.spawn("motor",Vector3(-2,2,0))
	var p1 = world.spawn("pulley",Vector3(0,2,0))
	var p2 = world.spawn("pulley",Vector3(2,2,0))
	var reducer = world.spawn("gearbox",Vector3(4,2,0))
	world.network.connect_parts(source,drive,"wire")
	world.network.connect_parts(drive,p1,"shaft")
	world.network.connect_parts(p1,p2,"cross_belt")
	world.network.connect_parts(p2,reducer,"shaft")
	reducer.gear_ratio = 0.25
	world.panel_config[0].mode = 0
	world.toggle_run()
	await physics_frame
	await physics_frame
	ok = check(is_equal_approx(reducer.rpm,-30.0),"correia cruzada e redução") and ok
	world.touch_panel_enabled = true
	world.refresh_ui()
	await process_frame
	var overlay = world.touch_panel
	var left: Vector2 = overlay.center_at(0)
	var right: Vector2 = overlay.center_at(1)
	ok = check(overlay.begin_touch(10,left) and overlay.begin_touch(11,right),"dois dedos independentes") and ok
	overlay.move_touch(10,left+Vector2(overlay.radius_at(0),0))
	overlay.move_touch(11,right+Vector2(0,-overlay.radius_at(1)))
	ok = check(world.channels[0]>0.99 and world.channels[3]>0.99,"joysticks simultâneos") and ok
	overlay.end_touch(10)
	ok = check(is_zero_approx(world.channels[0]) and world.channels[3]>0.99,"soltar apenas um dedo") and ok
	overlay.end_touch(11)
	world.toggle_run()
	world.toggle_touch_edit()
	await process_frame
	var old_x: float = overlay.layout[0].x
	overlay.begin_touch(12,overlay.center_at(0))
	overlay.move_touch(12,overlay.center_at(0)+Vector2(35,0))
	overlay.end_touch(12)
	ok = check(overlay.layout[0].x>old_x,"mover controle") and ok
	var layout_state: Dictionary = world.world_data()
	world.restore_world(layout_state)
	ok = check(is_equal_approx(float(world.touch_layout[0].x),float(layout_state.touch_layout[0].x)),"persistência do layout") and ok
	world.clear_world()
	world.fluid_demo()
	world.channels[0] = 1.0
	world.toggle_run()
	await physics_frame
	await physics_frame
	await physics_frame
	ok = check(world.parts[5].pressure>0.0 and world.parts[5].extension>0.0,"hidráulica pressurizada") and ok
	ok = check(world.parts[7].screen.text.ends_with("kPa"),"manômetro") and ok
	world.channels[0] = 0.0
	await physics_frame
	await physics_frame
	ok = check(is_zero_approx(world.parts[5].pressure),"válvula fechada") and ok
	world.toggle_run()
	var fluid_state: Dictionary = world.world_data()
	world.restore_world(fluid_state)
	ok = check(world.network.links.size()==6 and world.parts[5].kind=="hydraulic","persistência de mangueiras") and ok
	var air = world.spawn("air_tank",Vector3(5,1,0))
	ok = check(not world.network.connect_parts(world.parts[3],air,"hose").is_empty(),"mistura de fluido rejeitada") and ok
	world.clear_world()
	var key = world.spawn("button",Vector3(0,1,0))
	var counter = world.spawn("counter",Vector3(1,1,0))
	var filter = world.spawn("filter",Vector3(2,1,0))
	world.network.connect_parts(key,counter,"signal")
	world.network.connect_parts(key,filter,"signal")
	world.toggle_run()
	key.set_control(1.0)
	await physics_frame
	await physics_frame
	await physics_frame
	ok = check(counter.pulse_count==1 and filter.filter_state>0 and filter.filter_state<1,"contador de borda e filtro RC") and ok
	key.set_control(0.0)
	await physics_frame
	await physics_frame
	key.set_control(1.0)
	await physics_frame
	await physics_frame
	ok = check(counter.pulse_count==2,"segundo pulso") and ok
	world.clear_world()
	var cell = world.spawn("battery",Vector3(-6,2,0))
	var m1 = world.spawn("motor",Vector3(-4,2,0))
	var m2 = world.spawn("motor",Vector3(-4,2,2))
	var planetary = world.spawn("planetary",Vector3(-2,2,0))
	var differential = world.spawn("differential",Vector3(0,2,0))
	var l = world.spawn("axle",Vector3(2,2,0))
	var r = world.spawn("axle",Vector3(4,2,0))
	world.network.connect_parts(cell,m1,"wire")
	world.network.connect_parts(cell,m2,"wire")
	world.network.connect_parts(m1,planetary,"shaft")
	world.network.connect_parts(m2,planetary,"planet_ring")
	world.network.connect_parts(planetary,differential,"shaft")
	world.network.connect_parts(differential,l,"diff_left")
	world.network.connect_parts(differential,r,"diff_right")
	m2.target_rpm = 40.0
	differential.diff_bias = 0.5
	world.toggle_run()
	await physics_frame
	await physics_frame
	ok = check(is_equal_approx(planetary.rpm,60.0),"planetária com duas entradas") and ok
	ok = check(is_equal_approx(l.rpm,90.0) and is_equal_approx(r.rpm,30.0),"diferencial conserva média") and ok
	ok = check(not world.network.connect_parts(l,planetary,"planet_ring").is_empty(),"porta ocupada") and ok
	world.toggle_run()
	world.clear_world()
	var power_cell = world.spawn("battery",Vector3(-3,2,0))
	var servo = world.spawn("servo",Vector3(0,2,0))
	var arm = world.spawn("beam",Vector3(0.7,2.49,0))
	arm.gravity_scale = 0
	world.network.connect_parts(power_cell,servo,"wire")
	world.network.connect_parts(servo,arm,"servo_joint")
	servo.servo_range = 60
	servo.servo_torque = 40
	world.toggle_run()
	for i in 35:
		await physics_frame
	ok = check(world.servo_joints.size()==1 and absf(servo.servo_measured)>0.05,"servo movimenta corpo físico") and ok
	world.toggle_run()
	world.snap_step = 0.25
	var snap_point: Vector3 = world.snap_on_face(Vector3(0.31,1.1,0.61),Vector3.UP,0.5)
	ok = check(is_equal_approx(snap_point.y,1.602) and is_equal_approx(snap_point.x,0.25),"encaixe na face") and ok
	arm.finish_color = "ab83db"
	arm.surface_friction = 0.4
	arm.apply_surface()
	var mechanical_state: Dictionary = world.world_data()
	world.restore_world(mechanical_state)
	ok = check(world.parts[3].finish_color=="ab83db" and is_equal_approx(world.parts[3].physics_material_override.friction,0.4),"superfície persistente") and ok
	world.clear_world()
	var power_source = world.spawn("battery",Vector3(-6,2,0))
	var prime = world.spawn("motor",Vector3(-4,2,0))
	var worm = world.spawn("worm",Vector3(-2,2,0))
	var driven = world.spawn("gear",Vector3(0,2,0),24)
	var bevel_a = world.spawn("bevel",Vector3(2,2,0),12)
	var bevel_b = world.spawn("bevel",Vector3(4,2,0),24)
	var crank = world.spawn("crank",Vector3(6,2,0))
	world.network.connect_parts(power_source,prime,"wire")
	world.network.connect_parts(prime,worm,"shaft")
	world.network.connect_parts(worm,driven,"worm_drive")
	world.network.connect_parts(prime,bevel_a,"shaft")
	world.network.connect_parts(bevel_a,bevel_b,"bevel_drive")
	world.network.connect_parts(prime,crank,"shaft")
	world.toggle_run()
	await physics_frame
	await physics_frame
	await physics_frame
	ok = check(is_equal_approx(driven.rpm,5.0),"redução sem-fim 1:24") and ok
	ok = check(is_equal_approx(bevel_b.rpm,-60.0),"relação cônica") and ok
	ok = check(absf(crank.linear_position)>0.001,"curso excêntrico") and ok
	world.toggle_run()
	world.clear_world()
	var block = world.spawn("block",Vector3(0,2,0))
	var beam = world.spawn("beam",Vector3(2,2,0))
	block.apply_dimensions(Vector3(2,0.5,1))
	world.network.connect_parts(block,beam,"weld")
	world.select_part(block)
	world.toggle_multi()
	world.toggle_selected(beam)
	world.move_selected(Vector3(1,0,0))
	ok = check(is_equal_approx(block.position.x,1.0) and is_equal_approx(beam.position.x,3.0),"movimento de conjunto") and ok
	world.duplicate_group()
	ok = check(world.parts.size()==4 and world.network.links.size()==2,"duplicação preserva conexões internas") and ok
	ok = check(world.parts[1].dimensions==Vector3(2,0.5,1),"dimensões persistentes") and ok
	var Recovery = preload("res://src/recovery.gd")
	ok = check(Recovery.write(world.world_data()),"gravar recuperação") and ok
	ok = check(Recovery.newest().world.parts.size()==4,"ler recuperação") and ok
	world.clear_world()
	var cell9 = world.spawn("battery",Vector3(-4,2,0))
	var motor9 = world.spawn("motor",Vector3(-2,2,0))
	var gear9a = world.spawn("gear",Vector3(0,2,0),12)
	var gear9b = world.spawn("gear",Vector3(2,2,0),24)
	var volt9 = world.spawn("voltmeter",Vector3(4,2,0))
	motor9.motor_torque = 20
	gear9a.rebuild_gear(20,0.03,0.35,0.12)
	gear9b.rebuild_gear(40,0.03,0.35,0.12)
	gear9b.mechanical_efficiency = 0.8
	world.network.connect_parts(cell9,motor9,"wire")
	world.network.connect_parts(motor9,gear9a,"shaft")
	world.network.connect_parts(gear9a,gear9b,"gear")
	world.network.connect_parts(motor9,volt9,"signal")
	world.toggle_run()
	await physics_frame
	await physics_frame
	ok = check(is_equal_approx(gear9b.rpm,-60.0) and is_equal_approx(gear9b.available_torque,32.0),"torque com redução e perdas") and ok
	ok = check(volt9.screen.text=="12.00 V","medição tensão") and ok
	world.toggle_run()
	var state9: Dictionary = world.world_data()
	world.restore_world(state9)
	ok = check(world.parts[3].teeth==20 and is_equal_approx(world.parts[3].gear_thickness,0.35),"engrenagem paramétrica persistente") and ok
	world.select_part(world.parts[3])
	world.gizmo_mode = 1
	world.update_gizmo()
	await process_frame
	var handle: Vector2 = world.gizmo.endpoints[0]
	var direction: Vector2 = (handle-world.gizmo.origin).normalized()
	var old_position: Vector3 = world.parts[3].position
	ok = check(world.begin_gizmo(handle,99),"selecionar gizmo") and ok
	world.drag_gizmo(handle+direction*70)
	world.end_gizmo()
	ok = check(world.parts[3].position.x>old_position.x and is_equal_approx(world.parts[3].position.y,old_position.y),"arrasto restrito a X") and ok
	world.set_performance(0)
	ok = check(Engine.max_fps==30,"perfil econômico") and ok
	world.set_performance(1)
	world.clear_world()
	var cell10 = world.spawn("battery",Vector3(-4,2,0))
	var pos10 = world.spawn("circuit_node",Vector3(-2,2,0))
	var neg10 = world.spawn("ground",Vector3(-2,2,2))
	var resistor10 = world.spawn("resistor",Vector3(0,2,0))
	var mid10 = world.spawn("circuit_node",Vector3(2,2,0))
	var lamp10 = world.spawn("lamp",Vector3(4,2,0))
	resistor10.resistance = 4
	lamp10.resistance = 4
	for entry in [[cell10,pos10,neg10],[resistor10,pos10,mid10],[lamp10,mid10,neg10]]:
		ok = check(world.network.connect_parts(entry[0],entry[1],"terminal_p").is_empty(),"terminal positivo") and ok
		ok = check(world.network.connect_parts(entry[0],entry[2],"terminal_n").is_empty(),"terminal negativo") and ok
	ok = check(not world.network.connect_parts(cell10,lamp10,"wire").is_empty(),"modelos elétricos separados") and ok
	world.toggle_run()
	await physics_frame
	await physics_frame
	ok = check(absf(lamp10.amps-12.0/8.1)<0.02 and absf(lamp10.measured_voltage-48.0/8.1)<0.02,"divisor resistivo nodal") and ok
	world.toggle_run()
	world.clear_world()
	world.circuit_demo()
	world.channels[0] = -1.0
	world.toggle_run()
	for i in 8:
		await physics_frame
	var cap10 = world.parts[6]
	var before10: float = cap10.cap_voltage
	ok = check(before10>0 and before10<12,"capacitor carrega") and ok
	world.channels[0] = 1.0
	for i in 15:
		await physics_frame
	ok = check(world.parts[8].amps>0.001 and world.parts[11].program_error.is_empty(),"controlador aciona transistor") and ok
	world.toggle_run()
	var circuit_state: Dictionary = world.world_data()
	world.restore_world(circuit_state)
	ok = check(world.parts[11].program=="a 0.5 >" and world.network.links.size()==13,"persistência circuito") and ok
	var Controller = preload("res://src/controller.gd")
	ok = check(Controller.evaluate("a 2 * b +",[0.25,0.1],0).value>0.59,"programa aritmético") and ok
	ok = check(not Controller.evaluate("a xyz",[0],0).error.is_empty(),"programa inválido isolado") and ok
	world.clear_world()
	world.load_example(3)
	world.channels[0] = 1.0
	world.toggle_run()
	await physics_frame
	await physics_frame
	ok = check(is_equal_approx(world.parts[4].rpm,-80.0),"exemplo de correia") and ok
	world.toggle_run()
	world.load_example(4)
	world.channels[0] = 1.0
	world.toggle_run()
	for i in 4:
		await physics_frame
	ok = check(world.parts[5].power>0 and is_zero_approx(world.parts[6].power),"exemplo de sinalização") and ok
	world.toggle_run()
	var orphan = world.spawn("motor",Vector3(6,2,0))
	var Diagnostics = preload("res://src/diagnostics.gd")
	var report: Dictionary = Diagnostics.inspect(world.parts,world.network.links,false)
	ok = check(report.isolated==1 and report.warnings.size()>0,"diagnóstico de peça sem alimentação") and ok
	world.open_connection_picker()
	world.choose_connection("terminal_n")
	ok = check(world.link_kind=="terminal_n" and world.tool=="link","seleção direta de conexão") and ok
	world.open_tool_picker()
	world.choose_tool("select")
	ok = check(world.tool=="select","seleção direta de ferramenta") and ok
	var Catalog10 = preload("res://src/catalog.gd")
	var temp := Node3D.new()
	root.add_child(temp)
	var mesh_a = Catalog10.box(temp,Vector3.ONE,Color.RED)
	var mesh_b = Catalog10.box(temp,Vector3.ONE,Color.BLUE)
	ok = check(mesh_a.mesh==mesh_b.mesh and mesh_a.material_override!=mesh_b.material_override,"malhas compartilhadas e materiais independentes") and ok
	temp.queue_free()
	world.clear_world()
	world.set_terrain(2)
	ok = check(world.terrain_root.get_child_count()==3,"rampa com colisão") and ok
	var test_body = world.spawn("block",Vector3(0,2,0))
	var test_arm = world.spawn("beam",Vector3(1,2,0))
	world.network.connect_parts(test_body,test_arm,"hinge")
	world.network.links.back().joint = {"custom":true,"pivot":[0.5,0,0],"axis":1,"limited":true,"lower":-30,"upper":45,"exclude_collision":true}
	world.select_part(test_body)
	world.paint_material = 2
	world.paint_color = Color("#8855cc")
	world.paint_selection()
	ok = check(is_equal_approx(test_body.surface_friction,1.0) and test_body.finish_color=="8855cc","pintura e material físico") and ok
	var terrain_state: Dictionary = world.world_data()
	world.restore_world(terrain_state)
	ok = check(world.terrain_mode==2 and world.parts[1].finish_color=="8855cc","terreno e pintura persistentes") and ok
	world.toggle_run()
	var hinge = world.joints[0]
	ok = check(hinge.get_flag(HingeJoint3D.FLAG_USE_LIMIT) and is_equal_approx(hinge.get_param(HingeJoint3D.PARAM_LIMIT_UPPER),deg_to_rad(45.0)),"limites de junta") and ok
	world.toggle_run()
	world.load_example(5)
	ok = check(world.parts.size()==9 and world.terrain_mode==1,"montagem veículo") and ok
	world.channels[1] = 0.75
	world.channels[3] = 0.75
	world.toggle_run()
	for i in 8:
		await physics_frame
	var driven_wheels := 0
	for part in world.parts.values():
		if part.kind=="wheel" and absf(part.rpm)>1 and part.available_torque>0:
			driven_wheels += 1
	ok = check(driven_wheels==4 and world.joints.size()==8,"quatro rodas acionadas e juntas") and ok
	world.toggle_run()
	world.clear_world()
	world.choose_item("gear")
	world.favorite_keys.erase("gear")
	world.toggle_favorite("gear")
	ok = check(world.favorite_keys.has("gear") and world.recent_keys[0]=="gear","favoritos e recentes") and ok
	world.open_catalog_browser()
	await process_frame
	ok = check(is_instance_valid(world.catalog_preview.model) and world.catalog_preview.model.kind=="gear","prévia 3D do catálogo") and ok
	world.catalog_dialog.hide()
	world.preview_place = true
	world.choose_item("block")
	world.update_camera()
	await physics_frame
	var pos13: Vector2 = world.camera.unproject_position(Vector3.ZERO)
	world.update_ghost(pos13)
	ok = check(world.ghost_valid and world.parts.is_empty(),"prévia sem peça física na oficina") and ok
	world.commit_ghost()
	ok = check(world.parts.size()==1 and not world.ghost_valid,"confirmar colocação") and ok
	world.open_home()
	ok = check(world.home_panel.visible,"tela inicial") and ok
	world.home_panel.hide()
	world.clear_world()
	world.set_terrain(4)
	ok = check(world.valley.sector_count==64 and world.floor_body.collision_layer==0,"vale por setores e piso antigo desativado") and ok
	var Valley = preload("res://src/open_valley.gd")
	ok = check(Valley.height_at(Valley.river_x(0),0)<Valley.WATER and not Valley.water_at(Vector3(Valley.river_x(0),-1,0)).is_empty(),"rio com leito e corrente") and ok
	ok = check(Valley.water_at(Vector3.ZERO).is_empty() and Valley.cave_open(22,0),"água localizada e entrada da caverna") and ok
	var piece14 = world.spawn("block",Vector3(0,3,0))
	var piece14b = world.spawn("beam",Vector3(2,3,0))
	world.network.connect_parts(piece14,piece14b,"weld")
	world.set_destruction(true)
	world.toggle_run()
	world.queue_impact(piece14.uid,null,250)
	world.consume_impacts()
	ok = check(world.parts.size()==1 and world.network.links.is_empty() and world.joints.is_empty() and world.destruction.debris.size()==4,"impacto destrói peça e remove junta") and ok
	world.reset_run()
	ok = check(world.parts.size()==2 and world.network.links.size()==1 and world.destruction.debris.is_empty(),"reset recupera montagem destruída") and ok
	var key14: String = world.valley.scenery.keys()[0]
	world.valley.damage_prop(key14,1.0)
	var state14: Dictionary = world.world_data()
	world.restore_world(state14)
	ok = check(world.terrain_mode==4 and not world.valley.scenery.has(key14) and float(world.valley.damage[key14])==1.0,"destruição de cenário persistente") and ok
	world.visit_landmark(3)
	ok = check(world.camera_mode==1 and world.free_position.x==40,"exploração de caverna") and ok
	world.clear_world()
	world.set_terrain(4)
	var ground_before: float = world.valley.surface_height(0,0)
	ok = check(world.valley.sculpt(Vector3.ZERO,4,-2),"escavação modifica dados") and ok
	ok = check(world.valley.dirty.size()==4,"vértice compartilhado invalida quatro setores") and ok
	world.valley.flush_edits(16)
	ok = check(world.valley.sector_count==64 and is_equal_approx(world.valley.surface_height(0,0),ground_before-2),"reconstrução de setores") and ok
	await physics_frame
	await physics_frame
	var ray15 := PhysicsRayQueryParameters3D.create(Vector3(0,10,0),Vector3(0,-15,0),1)
	var hit15 := world.get_world_3d().direct_space_state.intersect_ray(ray15)
	ok = check(not hit15.is_empty() and absf(float(hit15.get("position",Vector3.ZERO).y)-(ground_before-2))<0.1,"colisão acompanha escavação") and ok
	var saved15: Dictionary = world.world_data()
	world.restore_world(saved15)
	ok = check(is_equal_approx(world.valley.surface_height(0,0),ground_before-2),"escavação persistente") and ok
	ok = check(not world.valley.sculpt(Vector3(40,0,0),2,-2),"caverna protegida") and ok
	var cell15 = world.spawn("battery",Vector3(5,2,0))
	var motor15 = world.spawn("motor",Vector3(3,2,0))
	var drill15 = world.spawn("drill",Vector3(0,ground_before-1.25,0))
	drill15.anchored = true
	world.network.connect_parts(cell15,motor15,"wire")
	ok = check(world.network.connect_parts(motor15,drill15,"shaft").is_empty(),"broca recebe transmissão") and ok
	world.toggle_run()
	for i in 20:
		await physics_frame
	ok = check(drill15.rpm>5 and drill15.available_torque>0 and world.valley.surface_height(0,0)<ground_before-2,"broca escava por rotação") and ok
	world.reset_run()
	ok = check(is_equal_approx(world.valley.surface_height(0,0),ground_before-2),"reset desfaz escavação da simulação") and ok
	world.clear_world()
	world.set_terrain(4)
	world.target = Vector3(0,1,0)
	await physics_frame
	world.enter_explorer()
	ok = check(world.camera_mode==4 and is_instance_valid(world.explorer),"personagem explorável") and ok
	for i in 30:
		await physics_frame
	var start16: Vector3 = world.explorer.global_position
	world.camera_move = Vector3.FORWARD
	for i in 30:
		await physics_frame
	ok = check(world.explorer.global_position.distance_to(start16)>0.5,"movimento físico do personagem") and ok
	world.leave_explorer()
	ok = check(world.camera_mode==1 and not is_instance_valid(world.explorer),"retorno à câmera livre") and ok
	world.weather.mode = 2
	world.weather.hour = 23
	world.weather.cycling = true
	var weather16: Dictionary = world.world_data()
	world.restore_world(weather16)
	ok = check(world.weather.mode==2 and is_equal_approx(world.weather.hour,23.0) and world.weather.cycling,"clima persistente") and ok
	world.clear_world()
	world.set_terrain(0)
	var a16 = world.spawn("block",Vector3(0,3,0))
	var b16 = world.spawn("beam",Vector3(2,3,0))
	world.network.connect_parts(a16,b16,"weld")
	world.network.links.back().joint = {"breakable":true,"break_impulse":30,"break_distance":0.4}
	world.set_destruction(false)
	world.toggle_run()
	ok = check(world.joint_stress.size()==1 and a16.impact_enabled,"junta monitorada sem destruição de peças") and ok
	world.queue_impact(a16.uid,null,40)
	world.consume_impacts()
	ok = check(world.joints.is_empty() and world.network.links.is_empty() and world.parts.size()==2,"rompimento sem destruir corpos") and ok
	world.reset_run()
	ok = check(world.network.links.size()==1 and world.network.links[0].joint.breakable,"reset de junta quebrável") and ok
	world.clear_world()
	world.set_terrain(4)
	var Quarry = preload("res://src/voxel_quarry.gd")
	var c17 := Vector3i(3,5,3)
	ok = check(world.valley.quarry.occupied(c17),"rocha volumétrica inicial") and ok
	var center17: Vector3 = Quarry.cell_center(c17)
	ok = check(world.excavate_voxel(center17+Vector3.UP,Vector3.UP,false),"remoção volumétrica") and ok
	world.valley.quarry.flush(16)
	ok = check(not world.valley.quarry.occupied(c17) and world.valley.quarry.occupied(c17+Vector3i.DOWN),"escavação preserva piso inferior") and ok
	ok = check(world.parts.size()==1 and world.parts[1].kind=="rubble","fragmento físico") and ok
	var state17: Dictionary = world.world_data()
	world.restore_world(state17)
	ok = check(not world.valley.quarry.occupied(c17) and world.parts[1].kind=="rubble","mina e material persistentes") and ok
	ok = check(not world.valley.quarry.carve(Vector3i(1,0,1)),"base da mina protegida") and ok
	world.toggle_run()
	world.excavate_voxel(Quarry.cell_center(c17+Vector3i.RIGHT)+Vector3.UP,Vector3.UP,true)
	world.reset_run()
	ok = check(world.valley.quarry.occupied(c17+Vector3i.RIGHT) and world.parts.size()==1,"reset da mineração") and ok
	world.clear_world()
	world.set_terrain(0)
	var battery18 = world.spawn("battery",Vector3(-3,1,0))
	var grip18 = world.spawn("gripper",Vector3(0,1.6,0))
	grip18.anchored = true
	grip18.channel = 1
	var cargo18 = world.spawn("rubble",Vector3(0,0.8,0))
	var bucket18 = world.spawn("bucket",Vector3(6,1,0))
	ok = check(bucket18.cargo_shapes.size()==4,"caçamba com colisões separadas") and ok
	bucket18.apply_scale(2)
	ok = check(is_equal_approx(bucket18.cargo_shapes[0].shape.size.y,1.34),"escala da caçamba") and ok
	ok = check(world.network.connect_parts(battery18,grip18,"wire").is_empty(),"alimentação da garra") and ok
	world.channels[0] = 1.0
	world.toggle_run()
	grip18.grip_closed = 1
	world.network.solve(world.parts,true,0.016,world.channels)
	world.handling.tick(world.parts,world.network.links,0.016,world.world_gravity)
	ok = check(world.handling.grips.get(grip18.uid,-1)==cargo18.uid,"garra captura carga livre") and ok
	world.channels[0] = 0
	world.network.solve(world.parts,true,0.016,world.channels)
	world.handling.tick(world.parts,world.network.links,0.016,world.world_gravity)
	ok = check(world.handling.grips.is_empty(),"garra solta ao desligar") and ok
	world.toggle_run()
	var motor18 = world.spawn("motor",Vector3(-4,2,4))
	var belt18 = world.spawn("conveyor",Vector3(0,1,4))
	ok = check(world.network.connect_parts(battery18,motor18,"wire").is_empty() and world.network.connect_parts(motor18,belt18,"shaft").is_empty(),"transmissão da esteira") and ok
	world.toggle_run()
	await physics_frame
	await physics_frame
	ok = check(belt18.rpm>0 and belt18.available_torque>0,"esteira recebe torque") and ok
	world.toggle_run()
	world.set_terrain(4)
	var lake18: Dictionary = world.valley.river_sample(Vector3(62,-1,-42))
	ok = check(not lake18.is_empty() and lake18.velocity==Vector3.ZERO and world.valley.surface_height(62,-42)<float(lake18.level),"lago com leito e água parada") and ok
	world.clear_world()
	world.set_terrain(0)
	var cell19 = world.spawn("battery",Vector3(-4,4,0))
	var motor19 = world.spawn("motor",Vector3(-2,4,0))
	var winch19 = world.spawn("winch",Vector3(0,5,0))
	var hook19 = world.spawn("hook",Vector3(0,2,0))
	winch19.anchored = true
	world.network.connect_parts(cell19,motor19,"wire")
	world.network.connect_parts(motor19,winch19,"shaft")
	ok = check(world.network.connect_parts(winch19,hook19,"winch_cable").is_empty(),"cabo do guincho") and ok
	var length19: float = world.network.links.back().length
	world.toggle_run()
	for i in 8:
		await physics_frame
	ok = check(world.network.links.back().length<length19 and winch19.available_torque>0,"guincho recolhe cabo") and ok
	world.reset_run()
	ok = check(is_equal_approx(world.network.links.back().length,length19),"reset restaura comprimento do cabo") and ok
	world.clear_world()
	world.set_terrain(4)
	world.valley.update_collision_regions([Vector3.ZERO],true)
	ok = check(world.valley.active_sectors==9 and world.valley.sectors[Vector2i(-96,-96)].collision_layer==0,"colisão seletiva próxima") and ok
	world.valley.update_collision_regions([Vector3.ZERO,Vector3(-80,0,-80)],true)
	ok = check(world.valley.active_sectors>9 and world.valley.sectors[Vector2i(-96,-96)].collision_layer==1,"setor distante protegido por máquina") and ok
	world.valley.update_collision_regions([],false)
	ok = check(world.valley.active_sectors==64,"restaurar colisões completas") and ok
	world.clear_world()
	world.wide_valley = false
	world.set_terrain(4)
	ok = check(world.valley.sector_count==64 and world.valley.sectors[Vector2i(24,24)].get_child_count()==0,"setor vazio da mina não cria colisão nula") and ok
	world.valley.sculpt(Vector3.ZERO,4,-1)
	world.valley.flush_edits(16)
	world.expand_valley()
	ok = check(world.valley.total_sectors==256 and world.valley.sector_count<256 and world.valley.streaming,"vale ampliado com carregamento seletivo") and ok
	ok = check(is_equal_approx(world.valley.surface_height(0,0),-1.0),"expansão preserva escavação") and ok
	world.valley.update_stream([Vector3(150,0,150)],2,[Vector3.ZERO])
	ok = check(world.valley.sectors.has(Vector2i(144,144)) and world.valley.sectors.has(Vector2i(0,0)) and not world.valley.sectors.has(Vector2i(-96,-96)),"carregamento remoto e proteção da máquina") and ok
	world.valley.sculpt(Vector3(150,0,150),4,-1)
	world.valley.flush_edits(16)
	var edited20: float = world.valley.surface_height(150,150)
	world.valley.update_stream([Vector3(-150,0,-150)],2)
	ok = check(not world.valley.sectors.has(Vector2i(144,144)),"descarregamento efetivo") and ok
	world.valley.update_stream([Vector3(150,0,150)],2)
	ok = check(world.valley.sectors.has(Vector2i(144,144)) and is_equal_approx(world.valley.surface_height(150,150),edited20),"recarregamento preserva edição") and ok
	var saved20: Dictionary = world.world_data()
	world.restore_world(saved20)
	ok = check(world.wide_valley and world.valley.total_sectors==256 and is_equal_approx(world.valley.surface_height(150,150),edited20),"persistência do vale ampliado") and ok
	world.clear_world()
	world.wide_valley = false
	world.set_terrain(4)
	world.set_dynamic_water(true)
	# A trench touching the river and a separate isolated pit.
	world.valley.sculpt(Vector3(-20,0,0),8,-8)
	world.valley.sculpt(Vector3(0,0,0),4,-3)
	world.valley.flush_edits(16)
	for i in 40:
		world.valley.water_step(0.25)
	var flood21: Dictionary = world.valley.river_sample(Vector3(-19,-2,1))
	ok = check(not flood21.is_empty() and world.valley.flood.volume()>0,"rio inunda vala conectada") and ok
	ok = check(world.valley.river_sample(Vector3(1,-2,1)).is_empty(),"depressão isolada permanece seca") and ok
	var saved21: Dictionary = world.world_data()
	var vol21: float = world.valley.flood.volume()
	world.restore_world(saved21)
	ok = check(world.dynamic_water and absf(world.valley.flood.volume()-vol21)<0.1,"água persistente") and ok
	world.set_dynamic_water(false)
	ok = check(world.valley.river_sample(Vector3(-19,-2,1)).is_empty(),"desativar água dinâmica") and ok
	var Batch22 = preload("res://src/terrain_batch.gd")
	var batch_keys := [Vector2i(0,0),Vector2i(24,24),Vector2i(-24,0),Vector2i(48,-48)]
	var batch_serial = Batch22.new().calculate(batch_keys,{"0:0":-2.0},1)
	var batch_parallel = Batch22.new().calculate(batch_keys,{"0:0":-2.0},3)
	ok = check(batch_serial==batch_parallel,"geometria serial e paralela equivalentes") and ok
	ok = check(batch_parallel[1][Mesh.ARRAY_VERTEX].is_empty(),"setor vazio preservado no worker") and ok
	ok = check(Batch22.worker_count(0,8,true)==3 and Batch22.worker_count(3,16,false)==12 and Batch22.worker_count(3,2,true)==1,"perfis de CPU adaptativos") and ok
	world.set_cpu_profile(2)
	ok = check(world.valley.worker_mode==2,"perfil aplicado ao terreno existente") and ok
	world.set_cpu_profile(0)
	world.update_safe_layout()
	ok = check(world.safe_top.offset_left>=24 and world.safe_bottom.offset_right<=-24,"margens de interface") and ok
	world.clear_world()
	world.set_terrain(0)
	var Portable23 = preload("res://src/portable_save.gd")
	var p23 = world.spawn("block",Vector3(2,3,4))
	world.select_part(p23)
	var raw23: String = Portable23.encode(world.world_data(),"world")
	var decoded23: Dictionary = Portable23.decode(raw23)
	ok = check(decoded23.error.is_empty() and decoded23.data.parts.size()==1,"pacote portátil com checksum") and ok
	var bad23: Dictionary = JSON.parse_string(raw23)
	bad23.payload += " "
	ok = check(not Portable23.decode(JSON.stringify(bad23)).error.is_empty(),"checksum rejeita alteração") and ok
	var invalid23: Dictionary = world.world_data()
	invalid23.parts[0].p = ["x",0,0]
	world.restore_world(invalid23)
	ok = check(world.parts.size()==1 and world.parts[1].position==Vector3(2,3,4),"arquivo inválido preserva oficina") and ok
	var assembly23: Dictionary = Portable23.decode(Portable23.encode(world.assembly_data(),"assembly"))
	world.insert_assembly_data(assembly23.data)
	ok = check(world.parts.size()==2,"importação de montagem com remapeamento") and ok
	var path23 := "user://teste-portatil-23.msl"
	if FileAccess.file_exists(path23):
		DirAccess.remove_absolute(path23)
	ok = check(Portable23.write_new(path23,raw23) and not Portable23.write_new(path23,raw23),"escrita protegida contra sobrescrita") and ok
	DirAccess.remove_absolute(path23)
	world.clear_world()
	world.wide_valley = true
	world.set_terrain(4)
	ok = check(world.valley.scenery_specs.size()>world.valley.scenery.size(),"cenário distante descarregado") and ok
	var prop23: String = ""
	for key23 in world.valley.scenery_specs:
		if not world.valley.scenery.has(key23):
			prop23 = key23
			break
	if not prop23.is_empty():
		var spec23: Dictionary = world.valley.scenery_specs[prop23]
		world.valley.update_stream([Vector3(spec23.x,0,spec23.z)],2)
		ok = check(world.valley.scenery.has(prop23),"objeto de cenário carregado por setor") and ok
		world.valley.damage_prop(prop23,1.0)
		world.valley.update_stream([Vector3.ZERO],2)
		world.valley.update_stream([Vector3(spec23.x,0,spec23.z)],2)
		ok = check(not world.valley.scenery.has(prop23),"objeto destruído não reaparece") and ok
	ok = check(world.frame_p95()>=0 and world.valley.last_install_usec>=0,"métricas de diagnóstico") and ok
	world.valley.collect_prefetch(true)
	world.valley.prefetch_cache.clear()
	world.valley.worker_mode = 3
	if OS.get_processor_count()>3:
		var candidates24: Array = []
		for x24 in range(-192,192,24):
			for z24 in range(-192,192,24):
				var key24 := Vector2i(x24,z24)
				if not world.valley.sectors.has(key24):
					candidates24.append(key24)
		ok = check(not candidates24.is_empty(),"setores para pré-cálculo") and ok
		world.valley.start_prefetch(candidates24)
		world.valley.collect_prefetch(true)
		ok = check(world.valley.prefetch_cache.size()>0 and world.valley.prefetch_cache.size()<=32,"pré-cálculo assíncrono limitado") and ok
		var cached24: Vector2i = world.valley.prefetch_cache.keys()[0]
		var hits24: int = world.valley.prefetch_hits
		world.valley.build_batch([cached24])
		ok = check(world.valley.prefetch_hits==hits24+1 and world.valley.sectors.has(cached24),"uso de setor pré-calculado") and ok
		world.valley.start_prefetch(candidates24)
		world.valley.sculpt(Vector3.ZERO,4,-1)
		world.valley.collect_prefetch(true)
		ok = check(world.valley.prefetch_cache.is_empty(),"invalidação de pré-cálculo após escavação") and ok
	world.clear_world()
	world.wide_valley = false
	world.set_terrain(4)
	var isolated25 := Vector3i(0,5,0)
	world.valley.quarry.carve(Vector3i(0,4,0))
	world.valley.quarry.carve(Vector3i(1,5,0))
	world.valley.quarry.carve(Vector3i(0,5,1))
	world.valley.quarry.scan_support()
	ok = check(isolated25 in world.valley.quarry.unsupported,"rocha isolada sem caminho à base") and ok
	world.geological_stability = true
	world.toggle_run()
	world.update_quarry_collapse()
	ok = check(not world.valley.quarry.occupied(isolated25) and world.collapsed_cells>0 and world.parts.size()>0,"desmoronamento com fragmentos") and ok
	world.reset_run()
	ok = check(world.valley.quarry.occupied(isolated25),"reset restaura rocha desmoronada") and ok
	world.clear_world()
	world.set_terrain(0)
	var end_a25 = world.spawn("block",Vector3(0,5,0))
	var end_b25 = world.spawn("block",Vector3(3,5,0))
	end_a25.anchored = true
	end_b25.anchored = true
	ok = check(world.network.connect_parts(end_a25,end_b25,"physical_rope").is_empty(),"conexão de corda física") and ok
	world.toggle_run()
	ok = check(world.physical_ropes.body_count()==5 and world.physical_ropes.ropes[0].joints.size()==6,"segmentos e juntas físicos") and ok
	await physics_frame
	world.toggle_run()
	ok = check(world.physical_ropes.body_count()==0 and world.parts.size()==2,"limpeza dos segmentos ao pausar") and ok
	world.clear_world()
	world.set_terrain(4)
	world.set_dynamic_water(true)
	world.valley.sculpt(Vector3.ZERO,4,-2)
	world.valley.flush_edits(16)
	var source25 := Vector3(-27,-1,0)
	var destination25 := Vector3(1,0,1)
	var before25: float = world.valley.flood.volume()
	var moved25: float = world.valley.flood.transfer(world.valley,source25,destination25,0.4)
	ok = check(is_equal_approx(moved25,0.4) and absf(world.valley.flood.volume()-before25-0.4)<0.001,"transferência da fonte para escavação") and ok
	var reverse25: float = world.valley.flood.transfer(world.valley,Vector3(1,-0.8,1),source25,0.1)
	ok = check(reverse25>=0,"bomba não cria volume negativo") and ok
	var battery25 = world.spawn("battery",Vector3(-10,3,0))
	var motor25 = world.spawn("motor",Vector3(-8,3,0))
	var pump25 = world.spawn("water_pump",Vector3(-6,3,0))
	var intake25 = world.spawn("water_port",source25)
	var outlet25 = world.spawn("water_port",destination25)
	for piece25 in [battery25,motor25,pump25,intake25,outlet25]:
		piece25.anchored = true
	world.network.connect_parts(battery25,motor25,"wire")
	ok = check(world.network.connect_parts(motor25,pump25,"shaft").is_empty() and world.network.connect_parts(pump25,intake25,"water_intake").is_empty() and world.network.connect_parts(pump25,outlet25,"water_outlet").is_empty(),"conexões da bomba ambiental") and ok
	world.toggle_run()
	world.network.solve(world.parts,true,0.016,world.channels)
	world.update_water_pumps(0.25)
	ok = check(pump25.pump_measured>0,"bomba acionada por transmissão transfere água") and ok
	world.reset_run()
	world.load_example(6)
	ok = check(world.terrain_mode==4 and world.dynamic_water and world.parts.size()==5 and world.network.links.size()==4,"exemplo de bombeamento") and ok
	world.load_example(7)
	ok = check(world.parts.size()==2 and world.network.links[0].kind=="physical_rope","exemplo de corda") and ok
	world.load_example(8)
	ok = check(world.parts.size()==100 and world.terrain_mode==0,"cenário de benchmark") and ok
	world.toggle_run()
	world.start_benchmark()
	world.benchmark_frames.assign([10.0,20.0,30.0,40.0])
	world.benchmark_elapsed = 0.1
	world.finish_benchmark()
	ok = check(is_equal_approx(float(world.benchmark_report.fps_medio),40.0) and float(world.benchmark_report.quadro_p95_ms)==40.0,"cálculo de métricas do benchmark") and ok
	world.toggle_run()
	world.clear_world()
	world.wide_valley = false
	world.set_terrain(4)
	world.set_dynamic_water(true)
	world.set_underground_water(true)
	var Quarry26 = preload("res://src/voxel_quarry.gd")
	var upper26 := Vector3i(3,4,5)
	var lower26 := Vector3i(3,3,5)
	world.valley.quarry.carve(lower26)
	world.valley.quarry.flush(18)
	var origin26: Vector3 = Quarry26.cell_center(upper26)
	var below26: Vector3 = Quarry26.cell_center(lower26)
	ok = check(is_equal_approx(world.valley.mine_water.add(origin26,4),4.0),"entrada volumétrica na mina") and ok
	for i in 8:
		world.valley.mine_water.step(0.25)
	ok = check(world.valley.mine_water.amount(lower26)>0 and absf(world.valley.mine_water.volume()-4.0)<0.001,"gravidade e conservação da água subterrânea") and ok
	var moved26: float = world.valley.pump_transfer(Vector3(-27,-1,0),origin26,2.0)
	ok = check(is_equal_approx(moved26,2.0) and absf(world.valley.mine_water.volume()-6.0)<0.001,"bomba transfere rio para mina") and ok
	var water_save26: Dictionary = world.world_data()
	world.restore_world(water_save26)
	ok = check(world.underground_water and absf(world.valley.mine_water.volume()-6.0)<0.001,"persistência da água subterrânea") and ok
	var drained26: float = world.valley.pump_transfer(below26-Vector3.UP*0.99,Vector3(-27,-1,0),0.25)
	ok = check(drained26>0 and absf(world.valley.mine_water.volume()-(6.0-drained26))<0.001,"drenagem da mina para rio") and ok
	world.set_underground_water(false)
	ok = check(world.valley.river_sample(below26).is_empty(),"água subterrânea desativável") and ok
	world.set_graphics_profile(0)
	ok = check(world.weather.rain_detail==0 and not world.sun_light.shadow_enabled and world.valley.foliage_range==40.0,"perfil gráfico leve") and ok
	world.set_graphics_profile(2)
	ok = check(world.sun_light.shadow_enabled and world.weather.rain_detail==160 and world.valley.foliage_range==160.0,"perfil gráfico detalhado") and ok
	world.set_graphics_profile(1)
	var Touch26 = preload("res://src/touch_controls.gd")
	ok = check(Touch26.filter_axis(Vector2(0.05,0),0.1)==Vector2.ZERO and Touch26.filter_axis(Vector2.RIGHT,0.1).is_equal_approx(Vector2.RIGHT),"zona morta com alcance completo") and ok
	world.control_deadzone = 0.12
	world.control_scale = 1.2
	world.interface_margin = 32
	world.save_touch_style()
	ok = check(is_equal_approx(world.touch_panel.deadzone,0.12) and is_equal_approx(world.touch_panel.size_multiplier,1.2) and world.safe_top.offset_left>=32,"ergonomia local aplicada") and ok
	world.control_deadzone = 0
	world.control_scale = 1
	world.interface_margin = 24
	world.save_touch_style()
	world.clear_world()
	world.set_terrain(0)
	var winch27 = world.spawn("winch",Vector3(0,3,0))
	var pulley27 = world.spawn("pulley",Vector3(0,6,0))
	var weight27 = world.spawn("weight",Vector3(4,6,0))
	winch27.anchored = true
	pulley27.anchored = true
	weight27.anchored = true
	ok = check(world.network.connect_parts(winch27,pulley27,"winch_guide").is_empty() and world.network.connect_parts(winch27,weight27,"winch_cable").is_empty(),"rota de guincho com polia") and ok
	var cable27: Dictionary = world.network.links.back()
	var route27: Array = world.network.cable_route(winch27,weight27,world.parts)
	ok = check(route27.size()==3 and is_equal_approx(world.network.route_length(route27),7.0),"comprimento da rota guiada") and ok
	world.network.update_winch(winch27,weight27,cable27,0.016,world.parts)
	ok = check(is_equal_approx(float(cable27.length),7.0) and not cable27.route_pending,"ajuste automático do cabo") and ok
	var state27: Dictionary = world.world_data()
	world.restore_world(state27)
	ok = check(world.network.links.size()==2 and is_equal_approx(float(world.network.links.back().length),7.0) and not world.network.links.back().route_pending,"persistência da rota") and ok
	world.clear_world()
	var a27 = world.spawn("block",Vector3(0,5,0))
	var b27 = world.spawn("weight",Vector3(3,5,0))
	a27.anchored = true
	b27.anchored = true
	world.network.connect_parts(a27,b27,"physical_rope")
	world.network.links.back().rope = {"segments":8,"radius":0.08,"density":0.25,"self_collision":true}
	world.network.links.back().length = 4.0
	var rope_state27: Dictionary = world.world_data()
	world.restore_world(rope_state27)
	world.toggle_run()
	ok = check(world.physical_ropes.body_count()==8 and world.physical_ropes.ropes[0].bodies[0].collision_mask==9,"corda personalizável com colisão") and ok
	world.reset_run()
	ok = check(world.network.links.back().rope.segments==8 and is_equal_approx(float(world.network.links.back().length),4.0),"configuração de corda persistente") and ok
	world.clear_world()
	world.set_terrain(4)
	var Batch28 = preload("res://src/terrain_batch.gd")
	var key28 := Vector2i(-96,-96)
	var full28: Array = Batch28.generate(key28,{})
	var coarse28: Array = Batch28.coarse_generate(key28,{})
	ok = check(Batch28.coarse_eligible(key28,{}) and coarse28[Mesh.ARRAY_VERTEX].size()<full28[Mesh.ARRAY_VERTEX].size(),"LOD reduz triângulos") and ok
	var border28 := {}
	for v28 in coarse28[Mesh.ARRAY_VERTEX]:
		border28[v28] = true
	var seam28 := true
	for v28 in full28[Mesh.ARRAY_VERTEX]:
		if (v28.x==-96 or v28.x==-72 or v28.z==-96 or v28.z==-72) and not border28.has(v28):
			seam28 = false
	ok = check(seam28 and not Batch28.coarse_eligible(key28,{"-96:-96":-1}),"bordas LOD coincidentes e terreno editado protegido") and ok
	world.valley.configure_lod(true,48)
	world.valley.update_lod(Vector3(90,0,90),[],64)
	var triangles28: Vector2i = world.valley.triangle_counts()
	ok = check(world.valley.lod_low.size()>0 and triangles28.x<triangles28.y,"LOD visual aplicado") and ok
	var collider28: CollisionShape3D = world.valley.sectors[key28].get_child(1)
	var shape28 = collider28.shape
	world.valley.update_lod(Vector3(-84,0,-84),[Vector3(-84,0,-84)],64)
	ok = check(not world.valley.lod_low.has(key28) and collider28.shape==shape28,"LOD próximo restaura visual sem trocar colisão") and ok
	world.valley.configure_lod(false,48)
	ok = check(world.valley.lod_low.is_empty(),"LOD desativável") and ok
	world.clear_world()
	world.set_terrain(0)
	var a28 = world.spawn("motor",Vector3(0,2,0))
	var b28 = world.spawn("winch",Vector3(2,2,0))
	var c28 = world.spawn("pulley",Vector3(2,5,0))
	var d28 = world.spawn("weight",Vector3(4,5,0))
	world.network.connect_parts(a28,b28,"shaft")
	world.network.connect_parts(b28,c28,"winch_guide")
	world.network.connect_parts(b28,d28,"winch_cable")
	world.network.topology()
	var n28: int = world.network.topology_rebuilds
	world.network.links.back().length += 0.1
	world.network.topology()
	ok = check(world.network.topology_rebuilds==n28,"comprimento variável não invalida topologia") and ok
	world.network.remove(c28.uid)
	world.network.topology()
	ok = check(world.network.topology_rebuilds==n28+1 and world.network.links.back().route_pending,"remoção de guia atualiza rota e topologia") and ok
	world.clear_world()
	world.set_terrain(0)
	var a29 = world.spawn("block",Vector3(0,3,0))
	var b29 = world.spawn("block",Vector3(2,4,0))
	var c29 = world.spawn("battery",Vector3(4,4,0))
	var d29 = world.spawn("motor",Vector3(6,4,0))
	world.network.connect_parts(a29,b29,"weld")
	world.network.connect_parts(b29,c29,"weld")
	world.network.connect_parts(c29,d29,"wire")
	world.select_part(a29)
	world.select_connected(true)
	ok = check(world.selection_ids.size()==3 and world.selected==a29,"seleção de estrutura mecânica") and ok
	world.select_connected(false)
	ok = check(world.selection_ids.size()==4,"seleção de montagem com conexões elétricas") and ok
	world.align_group(1)
	ok = check(is_equal_approx(d29.position.y,a29.position.y) and is_equal_approx(b29.position.x,2.0),"alinhamento de eixo preserva demais coordenadas") and ok
	world.network.remove_connection(1)
	ok = check(world.network.links.size()==2 and world.network.connected_ids([a29.uid]).size()==2,"remoção individual preserva outras conexões") and ok
	world.clear_world()
	var w29 = world.spawn("winch",Vector3(0,2,0))
	var p129 = world.spawn("pulley",Vector3(0,5,0))
	var p229 = world.spawn("pulley",Vector3(4,5,0))
	var load29 = world.spawn("weight",Vector3(4,2,0))
	world.network.connect_parts(w29,p129,"winch_guide")
	world.network.connect_parts(w29,load29,"winch_cable")
	world.network.connect_parts(w29,p229,"winch_guide")
	ok = check(world.network.move_guide(2,-1) and world.network.cable_route(w29,load29,world.parts)[1]==p229,"reordenação de guias com conexões intercaladas") and ok
	var bad29: Dictionary = world.world_data()
	bad29.links.append(bad29.links[0].duplicate(true))
	var Portable29 = preload("res://src/portable_save.gd")
	ok = check(not Portable29.validate(bad29).is_empty(),"conexões duplicadas rejeitadas antes de restaurar") and ok
	world.select_part(w29)
	world.select_connected(false)
	var group29: Dictionary = world.assembly_data()
	world.insert_assembly_data(group29)
	ok = check(world.parts.size()==8 and world.selection_ids.size()==4,"montagem inserida selecionada para posicionamento") and ok
	world.clear_world()
	world.set_terrain(0)
	var w30 = world.spawn("winch",Vector3(0,5,0))
	var load30 = world.spawn("weight",Vector3(4,5,0))
	w30.anchored = true
	load30.anchored = true
	world.network.connect_parts(w30,load30,"winch_cable")
	world.network.links.back().segmented = true
	world.network.links.back().cable = {"nodes":6,"radius":0.06}
	var save30: Dictionary = world.world_data()
	world.restore_world(save30)
	w30 = world.parts[1]
	load30 = world.parts[2]
	world.toggle_run()
	ok = check(world.variable_cables.body_count()==6 and world.network.segmented_active.has(w30.uid),"cabo variável cria nós físicos") and ok
	w30.rpm = 120
	w30.available_torque = 100
	var length30: float = world.network.links.back().length
	world.variable_cables.tick(world.parts,0.1,9.8)
	ok = check(float(world.network.links.back().length)<length30,"guincho recolhe cabo variável") and ok
	w30.rpm = -120
	var short30: float = world.network.links.back().length
	world.variable_cables.tick(world.parts,0.1,9.8)
	ok = check(float(world.network.links.back().length)>short30,"guincho libera cabo variável") and ok
	world.reset_run()
	ok = check(world.variable_cables.body_count()==0 and world.network.segmented_active.is_empty() and world.network.links.back().segmented and world.network.links.back().cable.nodes==6,"reset limpa nós e preserva configuração") and ok
	w30 = world.parts[1]
	var guide30 = world.spawn("pulley",Vector3(2,7,0))
	world.network.connect_parts(w30,guide30,"winch_guide")
	world.toggle_run()
	ok = check(world.variable_cables.body_count()==0 and world.network.segmented_active.is_empty(),"rota guiada mantém solver ideal") and ok
	world.toggle_run()
	world.clear_world()
	world.set_terrain(0)
	var Cable31 = preload("res://src/variable_cable.gd")
	var sag31: float = Cable31.initial_sag(Vector3.ZERO,Vector3(4,0,0),Vector3.DOWN,5.0,9)
	ok = check(sag31>0 and absf(Cable31.sag_length(Vector3.ZERO,Vector3(4,0,0),Vector3.DOWN,sag31,9)-5.0)<0.001,"folga inicial sem extensão artificial") and ok
	var a31 = world.spawn("winch",Vector3(0,6,0))
	var b31 = world.spawn("weight",Vector3(4,6,0))
	a31.anchored = true
	b31.anchored = true
	world.network.connect_parts(a31,b31,"winch_cable")
	world.network.links.back().segmented = true
	world.network.links.back().cable = {"nodes":8,"radius":0.055}
	world.network.links.back().length = 8.0
	world.network.links.back().route_pending = true
	world.toggle_run()
	ok = check(is_equal_approx(float(world.network.links.back().length),4.0) and not world.network.links.back().route_pending,"rota pendente recalculada no cabo segmentado") and ok
	world.toggle_run()
	world.clear_world()
	world.set_terrain(0)
	var Portable32 = preload("res://src/portable_save.gd")
	var Recovery32 = preload("res://src/recovery.gd")
	var a32 = world.spawn("motor",Vector3(0,2,0))
	var b32 = world.spawn("gear",Vector3(2,2,0))
	var c32 = world.spawn("gear",Vector3(3,2,0))
	world.network.connect_parts(a32,b32,"shaft")
	world.network.connect_parts(b32,c32,"gear")
	var valid32: Dictionary = world.world_data()
	var invalid32: Dictionary = valid32.duplicate(true)
	invalid32.links.append({"a":c32.uid,"b":b32.uid,"kind":"shaft","length":1})
	ok = check(not Portable32.validate(invalid32).is_empty(),"rejeitar segunda entrada mecânica") and ok
	world.restore_world(invalid32)
	ok = check(world.parts.size()==3 and world.network.links.size()==2,"importação sem perda silenciosa") and ok
	var invalid_port32: Dictionary = valid32.duplicate(true)
	invalid_port32.links.append({"a":a32.uid,"b":c32.uid,"kind":"water_intake","length":1})
	ok = check(not Portable32.validate(invalid_port32).is_empty(),"rejeitar porta de componente incompatível") and ok
	world.clear_world()
	var end_a32 = world.spawn("block",Vector3(0,3,0))
	var end_b32 = world.spawn("block",Vector3(3,3,0))
	world.network.connect_parts(end_a32,end_b32,"physical_rope")
	end_b32.position.x = 15
	var rope32: Dictionary = world.world_data()
	world.restore_world(rope32)
	ok = check(world.network.links.size()==1,"restaurar corda deslocada sem perder ligação") and ok
	var slot32 := "user://teste-recuperacao-32.json"
	var file32 := FileAccess.open(slot32,FileAccess.WRITE)
	file32.store_string(JSON.stringify({"sequence":12,"world":valid32}))
	file32.close()
	ok = check(Recovery32.read_slot(slot32).get("sequence",0)==12,"recuperação legada legível") and ok
	file32 = FileAccess.open(slot32,FileAccess.WRITE)
	file32.store_string(JSON.stringify({"sequence":13,"payload":JSON.stringify(valid32),"sha256":"inválido"}))
	file32.close()
	ok = check(Recovery32.read_slot(slot32).is_empty(),"recuperação adulterada rejeitada") and ok
	DirAccess.remove_absolute(slot32)
	world.open_library("load")
	ok = check(is_instance_valid(world.library_preview),"prévia da biblioteca") and ok
	world.library_dialog.hide()
	world.clear_world()
	world.set_terrain(4)
	world.set_dynamic_water(true)
	world.set_underground_water(true)
	var cave33 = world.valley.cave_water
	var inside33 := Vector3(39,0,1)
	var entrance33 := Vector3(21,0,1)
	ok = check(is_equal_approx(cave33.add(inside33,4),4.0),"água armazenada na caverna") and ok
	for i in 12:
		cave33.step(0.25)
	ok = check(absf(cave33.volume()-4)<0.0001 and cave33.water.size()>1,"equalização e conservação na caverna") and ok
	var before33: float = cave33.volume()
	var rain33: float = cave33.rain(0.01)
	ok = check(rain33>0 and absf(cave33.volume()-before33-rain33)<0.0001 and cave33.available(entrance33)>0,"chuva nas aberturas") and ok
	var moved33: float = world.valley.pump_transfer(Vector3(-27,-1,0),inside33,2.0)
	ok = check(is_equal_approx(moved33,2.0),"bomba rio para caverna") and ok
	var drained33: float = world.valley.pump_transfer(inside33,Vector3(-27,-1,0),0.5)
	ok = check(is_equal_approx(drained33,0.5) and absf(cave33.volume()-before33-rain33-1.5)<0.0001,"drenagem da caverna para rio") and ok
	var mine33: float = world.valley.mine_water.volume()
	var cave_before33: float = cave33.volume()
	world.valley.water_step(0.25,0.01)
	ok = check(world.valley.last_rain_added>0 and world.valley.mine_water.volume()>mine33 and cave33.volume()>cave_before33,"precipitação acumulada na mina e caverna") and ok
	world.rain_accumulation = true
	world.rainfall_mm_min = 35
	var save33: Dictionary = world.world_data()
	var expected33: float = cave33.volume()
	world.restore_world(save33)
	ok = check(world.rain_accumulation and world.rainfall_mm_min==35 and absf(world.valley.cave_water.volume()-expected33)<0.0001,"persistência de água da caverna e chuva") and ok
	var invalid33: Dictionary = save33.duplicate(true)
	invalid33.cave_water_state["999:0"] = 1
	ok = check(not Portable32.validate(invalid33).is_empty(),"rejeição de célula da caverna inválida") and ok
	world.set_underground_water(false)
	ok = check(world.valley.river_sample(inside33).is_empty(),"água da caverna desativável") and ok
	world.load_example(9)
	ok = check(world.terrain_mode==4 and world.parts.size()==5 and world.valley.cave_water.volume()>100 and world.network.links.size()==4,"exemplo de drenagem da caverna") and ok
	world.clear_world()
	world.set_terrain(0)
	var Suspension34 = preload("res://src/suspension.gd")
	var strut34 = world.spawn("strut",Vector3(0,3,0))
	var hub34 = world.spawn("wheel_hub",Vector3(0,2.4,0))
	var wheel34 = world.spawn("wheel",Vector3(0,2.4,0.4))
	ok = check(world.network.connect_parts(strut34,wheel34,"suspension")!="" and world.network.connect_parts(strut34,hub34,"suspension").is_empty(),"validação de suspensão") and ok
	ok = check(Suspension34.force_value(0.4,0.6,0,350,25,250)>0 and Suspension34.force_value(0.6,0.6,1,350,25,250)<0 and Suspension34.force_value(0.1,2.5,0,2000,25,250)==250,"mola amortecida limitada") and ok
	world.toggle_run()
	ok = check(world.joints.size()==1 and world.joints[0] is SliderJoint3D,"suspensão cria restrição prismática") and ok
	await physics_frame
	world.toggle_run()
	ok = check(world.joints.is_empty(),"suspensão removida ao pausar") and ok
	strut34.suspension_travel = 0.35
	strut34.spring_rate = 900
	var suspension_save34: Dictionary = world.world_data()
	world.restore_world(suspension_save34)
	ok = check(world.network.links[0].kind=="suspension" and is_equal_approx(world.parts[1].suspension_travel,0.35) and world.parts[1].spring_rate==900,"persistência da suspensão") and ok
	world.clear_world()
	var gyro34 = world.spawn("gyro_sensor",Vector3(0,3,0))
	var accel34 = world.spawn("accel_sensor",Vector3(1,3,0))
	var altitude34 = world.spawn("altitude_sensor",Vector3(2,3,0))
	var depth34 = world.spawn("water_sensor",Vector3(3,0.5,0))
	var display34 = world.spawn("display",Vector3(4,3,0))
	gyro34.angular_velocity = Vector3(0,PI,0)
	gyro34.sample_sensor(0.1)
	altitude34.sample_sensor(0.1)
	accel34.sample_sensor(0.1)
	accel34.linear_velocity = Vector3(2,0,0)
	accel34.sample_sensor(0.1)
	depth34.sample_sensor(0.1,0.5)
	ok = check(absf(gyro34.signal_value-180)<0.01 and altitude34.signal_value==3 and accel34.signal_value>0 and depth34.signal_value==0.5,"leituras dos quatro sensores") and ok
	ok = check(world.network.connect_parts(gyro34,display34,"signal").is_empty() and absf(world.network.logic_value(gyro34.uid,world.parts,{},{} )-1.0)<0.001,"sinal de giroscópio normalizado") and ok
	world.load_example(10)
	var count34 := 0
	for edge34 in world.network.links:
		if edge34.kind=="suspension":
			count34 += 1
	ok = check(count34==4 and Portable32.validate(world.world_data()).is_empty(),"exemplo de quatro suspensões válido") and ok
	world.toggle_run()
	await physics_frame
	ok = check(world.joints.size()>=12,"juntas do veículo suspenso") and ok
	world.toggle_run()
	world.load_example(11)
	ok = check(world.parts.size()==7 and world.network.links.size()==6,"bancada de sensores") and ok
	var saved_sensors34: Dictionary = world.world_data()
	world.restore_world(saved_sensors34)
	ok = check(world.parts[4].kind=="gyro_sensor" and world.parts[4].gain==180 and world.parts[6].gain==50,"escala física dos sensores preservada") and ok
	world.clear_world()
	for kind34 in ["bevel","worm","drill","rack"]:
		var batch34 = world.spawn(kind34,Vector3(world.parts.size()*2,2,0))
		var found34 := false
		for mesh34 in batch34.spin.get_children():
			if mesh34 is MultiMeshInstance3D:
				found34 = true
				ok = check(mesh34.multimesh.instance_count>=12,"detalhes agrupados "+kind34) and ok
				batch34.finish_color = "ff00ff"
				batch34.apply_surface()
				ok = check(mesh34.material_override.albedo_color.is_equal_approx(Color("#ff00ff")),"pintura do lote "+kind34) and ok
		ok = check(found34,"MultiMesh "+kind34) and ok
	var quality = preload("res://src/adaptive_quality.gd").new()
	quality.reset(2)
	for i in 180:
		quality.sample(1.0/30.0,60,2)
	ok = check(quality.level==1,"qualidade adaptativa reduz após carga sustentada") and ok
	for i in 720:
		quality.sample(1.0/60.0,60,2)
	ok = check(quality.level==2,"qualidade adaptativa recupera com histerese") and ok
	quality.reset(1)
	for i in 900:
		quality.sample(1.0/60.0,60,1)
	ok = check(quality.level==1,"qualidade respeita teto manual") and ok
	var tile = MeshInstance3D.new()
	world.add_child(tile)
	var water_cache = preload("res://src/water_mesh_cache.gd").new()
	var mat = StandardMaterial3D.new()
	water_cache.update(tile,mat,{Vector2i.ZERO:Vector3.ZERO})
	var first_mesh = tile.mesh
	ok = check(first_mesh.surface_get_array_len(0)==4 and first_mesh.surface_get_array_index_len(0)==6,"malha de água indexada") and ok
	water_cache.update(tile,mat,{Vector2i.ZERO:Vector3(0,0.003,0)})
	ok = check(tile.mesh==first_mesh and water_cache.skipped==1,"reutilização de água estável") and ok
	water_cache.update(tile,mat,{Vector2i.ZERO:Vector3(0,0.006,0)})
	ok = check(tile.mesh!=first_mesh and water_cache.rebuilds==2,"mudança acumulada da altura visual") and ok
	water_cache.update(tile,mat,{})
	ok = check(tile.mesh==null,"remove malha seca") and ok
	tile.queue_free()
	print("TEST RESULT: ", "PASS" if ok else "FAIL")
	quit(0 if ok else 1)
