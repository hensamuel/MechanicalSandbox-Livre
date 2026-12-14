extends Node3D
const Catalog = preload("res://src/catalog.gd")
const Part = preload("res://src/part.gd")
const Network = preload("res://src/network.gd")
const SAVE_PATH = "user://workshop.json"
const MAX_PARTS = 180
const LINK_NAMES = {"wire":"Cabo", "shaft":"Eixo", "gear":"Dentes", "belt":"Correia", "chain":"Corrente", "rope":"Corda", "signal":"Sinal", "weld":"Solda", "hinge":"Dobradiça", "pin":"Pivô", "slider":"Deslizante", "spring":"Mola", "actuator":"Atuador"}
const LINK_COLORS = {"wire":Color("#72e0ae"),"shaft":Color("#adb8ca"),"gear":Color("#f2bd72"),"belt":Color("#b99fff"),"chain":Color("#d9e0e9"),"rope":Color("#b6a48b"),"signal":Color("#6dcaff"),"weld":Color("#a9aeb8"),"hinge":Color("#d0b788"),"pin":Color("#9cc7de"),"slider":Color("#e5ab88"),"spring":Color("#a9d1d7"),"actuator":Color("#f6a4a4")}
var network = Network.new()
var parts := {}
var next_id := 1
var selected = null
var link_start = null
var tool := "place"
var item := "block"
var tooth_count := 12
var link_kind := "wire"
var running := false
var camera: Camera3D
var target := Vector3(0,0.8,0)
var yaw := 0.65
var pitch := 0.72
var distance := 13.0
var down := false
var drag_length := 0.0
var last_pointer := Vector2.ZERO
var mode_button: Button
var status: Label
var selected_label: Label
var fps_label: Label
var line_mesh := ImmediateMesh.new()
var catalog_bar: HBoxContainer
var mode_bar: HBoxContainer
var inspector: HBoxContainer
var active_buttons := {}
var link_button: Button
var teeth_button: Button
var play_button: Button
var pan := false
var channels := [0.0,0.0,0.0,0.0]
var joints: Array[Node] = []
var snapshot: Dictionary = {}
var library_dialog: ConfirmationDialog
var library_name: LineEdit
var library_list: OptionButton
var library_mode := "save"
var live_row: HBoxContainer
var property_dialog: AcceptDialog
var property_box: VBoxContainer
var save_directory := "user://engenhocas"
var fps_timer := 0.0
var line_material: StandardMaterial3D
var touch_points := {}
var pinch_distance := 0.0
var undo_stack: Array[Dictionary] = []
var redo_stack: Array[Dictionary] = []
var water_enabled := false
var wind := Vector3.ZERO
var world_gravity := 9.8

func _ready() -> void:
	Engine.max_fps = 60
	make_world()
	make_ui()
	line_material = Catalog.material(Color.WHITE)
	line_material.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	line_material.vertex_color_use_as_albedo = true
	update_camera()
	message("Toque no chão para colocar uma peça. Arraste para orbitar.")

func make_world() -> void:
	var env := WorldEnvironment.new()
	env.environment = Environment.new()
	env.environment.background_mode = Environment.BG_COLOR
	env.environment.background_color = Color("#252d3b")
	env.environment.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	env.environment.ambient_light_color = Color("#dce7ff")
	env.environment.ambient_light_energy = 0.85
	add_child(env)
	var light := DirectionalLight3D.new()
	light.rotation_degrees = Vector3(-55,-35,0)
	light.light_energy = 0.8
	light.shadow_enabled = false
	add_child(light)
	var floor := StaticBody3D.new()
	add_child(floor)
	floor.position.y = -0.25
	Catalog.box(floor, Vector3(60,0.5,60), Color("#384251"))
	var coll := CollisionShape3D.new()
	var shape := BoxShape3D.new()
	shape.size = Vector3(60,0.5,60)
	coll.shape = shape
	floor.add_child(coll)
	var grid := ImmediateMesh.new()
	var mat := Catalog.material(Color("#4d5b6c"))
	mat.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	grid.surface_begin(Mesh.PRIMITIVE_LINES,mat)
	for i in range(-30,31):
		grid.surface_add_vertex(Vector3(i,0.006,-30))
		grid.surface_add_vertex(Vector3(i,0.006,30))
		grid.surface_add_vertex(Vector3(-30,0.006,i))
		grid.surface_add_vertex(Vector3(30,0.006,i))
	grid.surface_end()
	var grid_node := MeshInstance3D.new()
	grid_node.mesh = grid
	add_child(grid_node)
	var lines := MeshInstance3D.new()
	lines.mesh = line_mesh
	add_child(lines)
	camera = Camera3D.new()
	camera.fov = 58.0
	camera.far = 120.0
	add_child(camera)
	camera.current = true

func button(parent: Control, title: String, callback: Callable) -> Button:
	var b := Button.new()
	b.text = title
	b.custom_minimum_size = Vector2(68,42)
	b.focus_mode = Control.FOCUS_NONE
	b.pressed.connect(callback)
	parent.add_child(b)
	return b

func make_ui() -> void:
	var layer := CanvasLayer.new()
	add_child(layer)
	var root := Control.new()
	root.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	root.mouse_filter = Control.MOUSE_FILTER_IGNORE
	var theme := Theme.new()
	theme.default_font_size = 16
	for state in ["normal","hover","pressed","disabled","focus"]:
		var style := StyleBoxFlat.new()
		style.bg_color = Color("#383349") if state != "pressed" else Color("#7356ab")
		if state == "hover":
			style.bg_color = Color("#51446b")
		if state == "disabled":
			style.bg_color = Color("#343843")
		style.set_corner_radius_all(7)
		style.content_margin_left = 10
		style.content_margin_right = 10
		theme.set_stylebox(state,"Button",style)
	root.theme = theme
	layer.add_child(root)
	var top_scroll := ScrollContainer.new()
	top_scroll.set_anchors_and_offsets_preset(Control.PRESET_TOP_WIDE)
	top_scroll.offset_left = 12
	top_scroll.offset_right = -12
	top_scroll.offset_top = 10
	top_scroll.offset_bottom = 58
	top_scroll.vertical_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED
	root.add_child(top_scroll)
	var top := HBoxContainer.new()
	top.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	top_scroll.add_child(top)
	play_button = button(top,"▶ Simular",toggle_run)
	button(top,"Salvar",open_library.bind("save"))
	button(top,"Abrir",open_library.bind("load"))
	button(top,"Montagens",open_library.bind("assembly_load"))
	button(top,"Exemplo",demo)
	button(top,"Reset",reset_run)
	button(top,"− Zoom",func(): distance = minf(distance+2,40); update_camera())
	button(top,"+ Zoom",func(): distance = maxf(distance-2,3); update_camera())
	var spacer := Control.new()
	spacer.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	top.add_child(spacer)
	fps_label = Label.new()
	top.add_child(fps_label)
	var bottom := VBoxContainer.new()
	bottom.set_anchors_and_offsets_preset(Control.PRESET_BOTTOM_WIDE)
	bottom.grow_vertical = Control.GROW_DIRECTION_BEGIN
	bottom.offset_left = 12
	bottom.offset_right = -12
	bottom.offset_bottom = -10
	root.add_child(bottom)
	status = Label.new()
	status.text = "MechanicalSandbox Livre"
	status.add_theme_color_override("font_color",Color("#e2d8ff"))
	bottom.add_child(status)
	selected_label = Label.new()
	bottom.add_child(selected_label)
	inspector = scroll_row(bottom)
	button(inspector,"↑ Elevar",func(): move_selected(Vector3(0,0.25,0)))
	button(inspector,"↓ Baixar",func(): move_selected(Vector3(0,-0.25,0)))
	button(inspector,"Girar",rotate_selected)
	button(inspector,"Fixar/soltar",anchor_selected)
	button(inspector,"RPM −",func(): change_rpm(-30))
	button(inspector,"RPM +",func(): change_rpm(30))
	button(inspector,"Excluir",delete_selected)
	button(inspector,"Propriedades",open_properties)
	button(inspector,"Duplicar",duplicate_selected)
	button(inspector,"Salvar montagem",open_library.bind("assembly_save"))
	button(inspector,"X −",func(): move_selected(Vector3(-0.25,0,0)))
	button(inspector,"X +",func(): move_selected(Vector3(0.25,0,0)))
	button(inspector,"Z −",func(): move_selected(Vector3(0,0,-0.25)))
	button(inspector,"Z +",func(): move_selected(Vector3(0,0,0.25)))
	button(inspector,"Girar X",func(): rotate_axis(Vector3.RIGHT))
	button(inspector,"Girar Z",func(): rotate_axis(Vector3.BACK))
	mode_bar = scroll_row(bottom)
	mode_button = button(mode_bar,"Modo: construir",cycle_mode)
	button(mode_bar,"Orbitar/mover",func(): pan = not pan; message("Câmera: mover" if pan else "Câmera: orbitar"))
	link_button = button(mode_bar,"Cabo",cycle_link)
	teeth_button = button(mode_bar,"12 dentes",cycle_teeth)
	button(mode_bar,"Desconectar",disconnect_selected)
	button(mode_bar,"Limpar",func(): checkpoint(); clear_world())
	button(mode_bar,"Desfazer",undo)
	button(mode_bar,"Refazer",redo)
	button(mode_bar,"Ambiente",open_environment)
	button(mode_bar,"30/60 FPS",func(): Engine.max_fps = 30 if Engine.max_fps == 60 else 60)
	catalog_bar = scroll_row(bottom)
	for key in Catalog.ITEMS:
		var b := button(catalog_bar,Catalog.ITEMS[key].name,choose_item.bind(key))
		b.toggle_mode = true
		active_buttons[key] = b
	live_row = scroll_row(bottom)
	for i in 4:
		var column := VBoxContainer.new()
		column.custom_minimum_size.x = 120
		live_row.add_child(column)
		var caption := Label.new()
		caption.text = "Canal %d" % (i+1)
		column.add_child(caption)
		var slider := HSlider.new()
		slider.min_value = -1.0
		slider.max_value = 1.0
		slider.step = 0.01
		slider.custom_minimum_size = Vector2(130,28)
		slider.value_changed.connect(func(value: float): channels[i] = value)
		column.add_child(slider)
	button(live_row,"Ligar/desligar",live_switch)
	button(live_row,"Ajustes",open_properties)
	setup_dialogs(root)
	refresh_ui()

func refresh_ui() -> void:
	for key in active_buttons:
		active_buttons[key].set_pressed_no_signal(key == item and tool == "place")
	var modes := {"place":"construir","select":"selecionar","link":"conectar"}
	mode_button.text = "Modo: " + modes[tool]
	link_button.text = LINK_NAMES[link_kind]
	teeth_button.text = "%d dentes" % tooth_count
	play_button.text = "■ Pausar" if running else "▶ Simular"
	var description := "%d/%d peças" % [parts.size(),MAX_PARTS]
	if selected != null:
		description += "  •  " + Catalog.ITEMS[selected.kind].name
		description += "  •  fixo" if selected.anchored else "  •  livre"
		if selected.kind == "gear":
			description += "  •  %d dentes" % selected.teeth
		if selected.kind == "motor":
			description += "  •  alvo %.0f RPM" % selected.target_rpm
	selected_label.text = description
	inspector.get_parent().visible = selected != null and not running
	live_row.get_parent().visible = running
	catalog_bar.get_parent().visible = not running
	mode_bar.get_parent().visible = not running

func message(value: String) -> void:
	status.text = value

func choose_item(key: String) -> void:
	item = key
	tool = "place"
	link_start = null
	refresh_ui()
	message("Construir: " + Catalog.ITEMS[key].name)

func cycle_mode() -> void:
	tool = {"place":"select","select":"link","link":"place"}[tool]
	link_start = null
	refresh_ui()
	message("Escolha origem e destino." if tool == "link" else "Toque em uma peça." if tool == "select" else "Toque no chão.")

func cycle_link() -> void:
	var keys := LINK_NAMES.keys()
	link_kind = keys[(keys.find(link_kind)+1)%keys.size()]
	tool = "link"
	link_start = null
	refresh_ui()
	message("Conectar: " + LINK_NAMES[link_kind])

func cycle_teeth() -> void:
	var values := [8,12,16,20,24,32]
	tooth_count = values[(values.find(tooth_count)+1)%values.size()]
	choose_item("gear")

func update_camera() -> void:
	camera.position = target + Vector3(sin(yaw)*cos(pitch),sin(pitch),cos(yaw)*cos(pitch))*distance
	camera.look_at(target)

func _unhandled_input(event: InputEvent) -> void:
	if event is InputEventMouseButton:
		if event.button_index == MOUSE_BUTTON_WHEEL_UP and event.pressed:
			distance = maxf(3,distance-1)
			update_camera()
		elif event.button_index == MOUSE_BUTTON_WHEEL_DOWN and event.pressed:
			distance = minf(40,distance+1)
			update_camera()
		elif event.button_index == MOUSE_BUTTON_LEFT:
			if event.pressed:
				down = true
				drag_length = 0.0
				last_pointer = event.position
			elif down:
				down = false
				if drag_length < 9.0:
					tap(event.position)
	elif event is InputEventMouseMotion and down:
		var change: Vector2 = event.position - last_pointer
		last_pointer = event.position
		drag_length += change.length()
		if drag_length > 9.0:
			if pan:
				var right := camera.global_basis.x
				var forward := Vector3(right.z,0,-right.x)
				target -= (right*change.x + forward*change.y)*distance*0.002
			else:
				yaw -= change.x*0.008
				pitch = clampf(pitch+change.y*0.008,0.15,1.45)
			update_camera()

func tap(pos: Vector2) -> void:
	var origin := camera.project_ray_origin(pos)
	var direction := camera.project_ray_normal(pos)
	var query := PhysicsRayQueryParameters3D.create(origin, origin+direction*120.0)
	var hit := get_world_3d().direct_space_state.intersect_ray(query)
	if hit.is_empty():
		return
	var body = hit.collider
	var part = body if body is Part else null
	if tool == "select" or running:
		select_part(part)
	elif tool == "link":
		if part == null:
			return
		if link_start == null:
			link_start = part
			select_part(part)
			message("Agora escolha o destino: " + LINK_NAMES[link_kind])
		else:
			checkpoint()
			var error: String = network.connect_parts(link_start,part,link_kind)
			message("Conexão criada." if error.is_empty() else error)
			link_start = null
	elif part == null:
		var p: Vector3 = hit.position
		p.x = snappedf(p.x,0.25)
		p.z = snappedf(p.z,0.25)
		p.y = Catalog.ITEMS[item].size.y*0.5
		checkpoint()
		select_part(spawn(item,p,tooth_count))
	else:
		select_part(part)

func spawn(kind: String, p: Vector3, teeth: int = 12, id: int = -1):
	if parts.size() >= MAX_PARTS:
		message("Limite inicial de peças atingido.")
		return null
	if id < 0:
		id = next_id
	next_id = maxi(next_id,id+1)
	var part = Part.new()
	part.setup(id,kind,teeth)
	part.gravity_scale = world_gravity/9.8
	part.position = p
	add_child(part)
	parts[id] = part
	refresh_ui()
	return part

func select_part(part) -> void:
	if selected != null and is_instance_valid(selected):
		selected.highlight.visible = false
	selected = part
	if selected != null:
		selected.highlight.visible = true
	refresh_ui()

func move_selected(offset: Vector3) -> void:
	if selected != null and not running:
		checkpoint()
		selected.position += offset

func rotate_selected() -> void:
	if selected != null and not running:
		checkpoint()
		selected.rotate_y(PI/4.0)

func anchor_selected() -> void:
	if selected != null and not running:
		checkpoint()
		selected.anchored = not selected.anchored
		refresh_ui()

func change_rpm(amount: float) -> void:
	if selected != null and selected.kind == "motor" and not running:
		selected.target_rpm = clampf(selected.target_rpm+amount,-600,600)
		refresh_ui()

func disconnect_selected() -> void:
	if selected != null and not running:
		checkpoint()
		network.remove(selected.uid)
		link_start = null
		message("Conexões da peça removidas.")

func delete_selected() -> void:
	if selected == null or running:
		return
	checkpoint()
	network.remove(selected.uid)
	parts.erase(selected.uid)
	selected.queue_free()
	selected = null
	link_start = null
	refresh_ui()

func toggle_run() -> void:
	if not running:
		snapshot = world_data()
	running = not running
	link_start = null
	if running:
		build_joints()
	else:
		clear_joints()
	for part in parts.values():
		part.set_running(running)
	refresh_ui()
	message("Simulação ativa." if running else "Simulação pausada.")

func _physics_process(delta: float) -> void:
	network.solve(parts,running,delta,channels)
	if running:
		for part in parts.values():
			if part.freeze:
				continue
			part.apply_central_force(wind*0.3)
			if part.kind == "wing":
				var velocity: Vector3 = part.linear_velocity-wind
				var forward: float = velocity.dot(part.global_basis.z)
				part.apply_central_force(part.global_basis.y*minf(forward*forward*0.15,100.0))
			if water_enabled and part.position.y < 1.0:
				var depth := clampf(1.0-float(part.position.y),0,1)
				var buoyancy: float = 20.0 if part.kind == "float" else 3.0
				part.apply_central_force(Vector3.UP*depth*buoyancy*part.scale_factor-part.linear_velocity*depth*2.0)

func _process(delta: float) -> void:
	if running:
		for part in parts.values():
			part.animate(delta)
	fps_timer += delta
	if fps_timer > 0.5:
		fps_timer = 0.0
		fps_label.text = "%d FPS" % Engine.get_frames_per_second()
	line_mesh.clear_surfaces()
	if not network.links.is_empty():
		line_mesh.surface_begin(Mesh.PRIMITIVE_LINES,line_material)
		for edge in network.links:
			line_mesh.surface_set_color(LINK_COLORS[edge.kind])
			line_mesh.surface_add_vertex(parts[edge.a].position+Vector3(0,0.35,0))
			line_mesh.surface_set_color(LINK_COLORS[edge.kind])
			line_mesh.surface_add_vertex(parts[edge.b].position+Vector3(0,0.35,0))
		line_mesh.surface_end()

func clear_world() -> void:
	clear_joints()
	if running:
		toggle_run()
	select_part(null)
	link_start = null
	for part in parts.values():
		remove_child(part)
		part.queue_free()
	parts.clear()
	network.links.clear()
	next_id = 1
	refresh_ui()

func demo() -> void:
	clear_world()
	var battery = spawn("battery",Vector3(-3,0.25,0))
	var motor = spawn("motor",Vector3(-1.8,0.25,0))
	var g1 = spawn("gear",Vector3(-0.5,0.14,0),12)
	var g2 = spawn("gear",Vector3(0.94,0.14,0),24)
	var display = spawn("display",Vector3(2.5,0.225,0))
	network.connect_parts(battery,motor,"wire")
	network.connect_parts(motor,g1,"shaft")
	network.connect_parts(g1,g2,"gear")
	network.connect_parts(g2,display,"signal")
	spawn("block",Vector3(-2,2,2))
	spawn("beam",Vector3(0,3,2))
	message("Exemplo: 120 RPM → −60 RPM. Toque em Simular.")
	refresh_ui()

func world_data() -> Dictionary:
	var rows := []
	for part in parts.values():
		rows.append(part.serialize())
	return {"version":1,"parts":rows,"links":network.links.duplicate(true),"gravity":world_gravity,"water":water_enabled,"wind":[wind.x,wind.y,wind.z]}

func save_world(path: String = SAVE_PATH) -> void:
	var file := FileAccess.open(path,FileAccess.WRITE)
	if file == null:
		message("Não foi possível salvar.")
		return
	file.store_string(JSON.stringify(world_data()))
	file.close()
	message("Oficina salva no dispositivo.")

func load_world(path: String = SAVE_PATH) -> void:
	if not FileAccess.file_exists(path):
		message("Nenhuma oficina salva.")
		return
	var file := FileAccess.open(path,FileAccess.READ)
	if file == null:
		message("Não foi possível abrir.")
		return
	var data = JSON.parse_string(file.get_as_text())
	restore_world(data)

func restore_world(data) -> void:
	if not data is Dictionary or data.get("version") != 1 or not data.get("parts") is Array or not data.get("links") is Array:
		message("Arquivo inválido.")
		return
	if data.parts.size() > MAX_PARTS:
		message("Arquivo excede o limite de peças.")
		return
	var ids := {}
	for row in data.parts:
		if not row is Dictionary or not Catalog.ITEMS.has(row.get("kind")) or not row.get("p") is Array or not row.get("r") is Array:
			message("Peça inválida no arquivo.")
			return
		if row.p.size() != 3 or row.r.size() != 3 or not row.has("id") or ids.has(int(row.id)):
			message("Identificador ou posição inválida.")
			return
		ids[int(row.id)] = true
	clear_world()
	world_gravity = clampf(float(data.get("gravity",9.8)),0,30)
	water_enabled = bool(data.get("water",false))
	var w: Array = data.get("wind",[0,0,0])
	wind = Vector3(w[0],w[1],w[2]) if w.size() == 3 else Vector3.ZERO
	for row in data.parts:
		var part = spawn(row.kind,Vector3(row.p[0],row.p[1],row.p[2]),int(row.get("teeth",12)),int(row.id))
		part.rotation = Vector3(row.r[0],row.r[1],row.r[2])
		part.anchored = bool(row.get("anchored",false))
		part.channel = clampi(int(row.get("channel",0)),0,4)
		part.enabled = bool(row.get("enabled",true))
		part.capacity = clampf(float(row.get("capacity",24000)),1,1000000)
		part.charge = clampf(float(row.get("charge",part.capacity)),0,part.capacity)
		part.voltage = clampf(float(row.get("voltage",12)),1,48)
		part.thrust = clampf(float(row.get("thrust",30)),0,250)
		part.apply_scale(float(row.get("scale",1.0)))
		part.mass = clampf(float(row.get("mass",part.mass)),0.1,1000)
		part.target_rpm = clampf(float(row.get("rpm",120)),-600,600)
		part.logic_mode = clampi(int(row.get("logic",0)),0,3)
		part.period = clampf(float(row.get("period",2)),0.1,60)
		part.resistance = clampf(float(row.get("resistance",4)),0.1,1000)
		part.current_limit = clampf(float(row.get("current_limit",5)),0.1,100)
		part.gravity_scale = world_gravity/9.8
	for edge in data.links:
		if not edge is Dictionary or not edge.has("a") or not edge.has("b") or not edge.has("kind"):
			continue
		var a := int(edge.a)
		var b := int(edge.b)
		if parts.has(a) and parts.has(b):
			var result: String = network.connect_parts(parts[a],parts[b],str(edge.kind))
			if result.is_empty():
				network.links.back().length = clampf(float(edge.get("length",1)),0.25,100)
	refresh_ui()
	message("Oficina restaurada.")

func scroll_row(parent: Control) -> HBoxContainer:
	var scroll := ScrollContainer.new()
	scroll.horizontal_scroll_mode = ScrollContainer.SCROLL_MODE_AUTO
	scroll.vertical_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED
	scroll.custom_minimum_size.y = 48
	parent.add_child(scroll)
	var row := HBoxContainer.new()
	scroll.add_child(row)
	return row

func rotate_axis(axis: Vector3) -> void:
	if selected != null and not running:
		checkpoint()
		selected.rotate(axis,PI/4.0)

func duplicate_selected() -> void:
	if selected == null or running:
		return
	checkpoint()
	var source = selected
	var copy = spawn(source.kind,source.position+Vector3(0.75,0,0.75),source.teeth)
	if copy == null:
		return
	copy.rotation = source.rotation
	copy.anchored = source.anchored
	copy.channel = source.channel
	copy.target_rpm = source.target_rpm
	copy.apply_scale(source.scale_factor)
	copy.mass = source.mass
	copy.thrust = source.thrust
	select_part(copy)

func live_switch() -> void:
	if selected != null and selected.kind in ["switch","motor","battery","lamp","servo","thruster","piston"]:
		selected.enabled = not selected.enabled
		message("Ligado" if selected.enabled else "Desligado")

func reset_run() -> void:
	if not snapshot.is_empty():
		var state := snapshot.duplicate(true)
		restore_world(state)
		snapshot.clear()
		message("Simulação restaurada ao estado inicial.")

func clear_joints() -> void:
	for joint in joints:
		if is_instance_valid(joint):
			remove_child(joint)
			joint.queue_free()
	joints.clear()

func build_joints() -> void:
	clear_joints()
	for edge in network.links:
		if not edge.kind in ["weld","hinge","pin","slider"]:
			continue
		var a = parts[edge.a]
		var b = parts[edge.b]
		var joint: Joint3D
		match edge.kind:
			"weld":
				var locked := Generic6DOFJoint3D.new()
				joint = locked
			"hinge":
				joint = HingeJoint3D.new()
			"slider":
				joint = SliderJoint3D.new()
			_:
				joint = PinJoint3D.new()
		add_child(joint)
		joint.global_position = (a.global_position+b.global_position)*0.5
		joint.node_a = joint.get_path_to(a)
		joint.node_b = joint.get_path_to(b)
		joint.exclude_nodes_from_collision = true
		if joint is Generic6DOFJoint3D:
			joint.set_param_x(Generic6DOFJoint3D.PARAM_LINEAR_LOWER_LIMIT,0)
			joint.set_param_x(Generic6DOFJoint3D.PARAM_LINEAR_UPPER_LIMIT,0)
			joint.set_param_y(Generic6DOFJoint3D.PARAM_LINEAR_LOWER_LIMIT,0)
			joint.set_param_y(Generic6DOFJoint3D.PARAM_LINEAR_UPPER_LIMIT,0)
			joint.set_param_z(Generic6DOFJoint3D.PARAM_LINEAR_LOWER_LIMIT,0)
			joint.set_param_z(Generic6DOFJoint3D.PARAM_LINEAR_UPPER_LIMIT,0)
			joint.set_param_x(Generic6DOFJoint3D.PARAM_ANGULAR_LOWER_LIMIT,0)
			joint.set_param_x(Generic6DOFJoint3D.PARAM_ANGULAR_UPPER_LIMIT,0)
			joint.set_param_y(Generic6DOFJoint3D.PARAM_ANGULAR_LOWER_LIMIT,0)
			joint.set_param_y(Generic6DOFJoint3D.PARAM_ANGULAR_UPPER_LIMIT,0)
			joint.set_param_z(Generic6DOFJoint3D.PARAM_ANGULAR_LOWER_LIMIT,0)
			joint.set_param_z(Generic6DOFJoint3D.PARAM_ANGULAR_UPPER_LIMIT,0)
			joint.set_flag_x(Generic6DOFJoint3D.FLAG_ENABLE_LINEAR_LIMIT,true)
			joint.set_flag_y(Generic6DOFJoint3D.FLAG_ENABLE_LINEAR_LIMIT,true)
			joint.set_flag_z(Generic6DOFJoint3D.FLAG_ENABLE_LINEAR_LIMIT,true)
			joint.set_flag_x(Generic6DOFJoint3D.FLAG_ENABLE_ANGULAR_LIMIT,true)
			joint.set_flag_y(Generic6DOFJoint3D.FLAG_ENABLE_ANGULAR_LIMIT,true)
			joint.set_flag_z(Generic6DOFJoint3D.FLAG_ENABLE_ANGULAR_LIMIT,true)
		joints.append(joint)

func setup_dialogs(root: Control) -> void:
	library_dialog = ConfirmationDialog.new()
	library_dialog.title = "Biblioteca de engenhocas"
	library_dialog.min_size = Vector2i(360,180)
	root.add_child(library_dialog)
	var content := VBoxContainer.new()
	library_dialog.add_child(content)
	library_name = LineEdit.new()
	library_name.placeholder_text = "Nome da engenhoca"
	content.add_child(library_name)
	library_list = OptionButton.new()
	content.add_child(library_list)
	library_dialog.confirmed.connect(library_action)
	property_dialog = AcceptDialog.new()
	property_dialog.title = "Propriedades da peça"
	property_dialog.min_size = Vector2i(360,260)
	root.add_child(property_dialog)
	var scroll := ScrollContainer.new()
	scroll.custom_minimum_size = Vector2(340,235)
	property_dialog.add_child(scroll)
	property_box = VBoxContainer.new()
	property_box.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	scroll.add_child(property_box)

func open_library(mode: String) -> void:
	library_mode = mode
	if mode == "assembly_save" and selected == null:
		message("Selecione uma peça da montagem.")
		return
	save_directory = "user://montagens" if mode.begins_with("assembly") else "user://engenhocas"
	DirAccess.make_dir_recursive_absolute(save_directory)
	library_list.clear()
	var dir := DirAccess.open(save_directory)
	if dir != null:
		for file in dir.get_files():
			if file.ends_with(".json"):
				library_list.add_item(file.trim_suffix(".json"))
	library_name.visible = mode.ends_with("save")
	library_list.visible = mode.ends_with("load")
	library_dialog.get_ok_button().text = "Salvar" if mode.ends_with("save") else "Abrir"
	library_dialog.popup_centered()

func library_action() -> void:
	var name_text := library_name.text.strip_edges().validate_filename()
	if library_mode.ends_with("load"):
		if library_list.selected < 0:
			return
		name_text = library_list.get_item_text(library_list.selected)
	if name_text.is_empty() or name_text == "." or name_text == "..":
		message("Nome inválido.")
		return
	var path := save_directory.path_join(name_text+".json")
	if library_mode.ends_with("save"):
		if FileAccess.file_exists(path):
			message("Já existe. Escolha outro nome para preservar a criação.")
			return
		if library_mode == "assembly_save":
			save_assembly(path)
		else:
			save_world(path)
	elif library_mode == "assembly_load":
		insert_assembly(path)
	else:
		checkpoint()
		load_world(path)

func property_number(title: String, minimum: float, maximum: float, value: float, step: float, callback: Callable) -> void:
	var row := HBoxContainer.new()
	property_box.add_child(row)
	var label := Label.new()
	label.text = title
	label.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	row.add_child(label)
	var spin := SpinBox.new()
	spin.min_value = minimum
	spin.max_value = maximum
	spin.step = step
	spin.value = value
	spin.custom_minimum_size.x = 110
	row.add_child(spin)
	spin.value_changed.connect(callback)

func open_properties() -> void:
	property_dialog.title = "Propriedades da peça"
	if selected == null:
		message("Selecione uma peça.")
		return
	for node in property_box.get_children():
		property_box.remove_child(node)
		node.queue_free()
	var part = selected
	if not running:
		checkpoint()
	property_number("Canal (0 = automático)",0,4,part.channel,1,func(v): part.channel = int(v))
	property_number("RPM alvo",-600,600,part.target_rpm,1,func(v): part.target_rpm = v)
	property_number("Força (N)",0,250,part.thrust,1,func(v): part.thrust = v)
	if not running:
		property_number("Escala",0.5,3,part.scale_factor,0.1,func(v): part.apply_scale(v))
		property_number("Massa (kg)",0.1,1000,part.mass,0.1,func(v): part.mass = v)
		if part.kind == "battery":
			property_number("Capacidade (J)",100,1000000,part.capacity,100,func(v): part.capacity = v; part.charge = minf(part.charge,v))
			property_number("Carga (J)",0,part.capacity,part.charge,100,func(v): part.charge = v)
			property_number("Tensão (V)",1,48,part.voltage,1,func(v): part.voltage = v)
	if part.kind == "logic":
		property_number("0 E / 1 OU / 2 NÃO / 3 XOR",0,3,part.logic_mode,1,func(v): part.logic_mode = int(v))
	if part.kind == "timer":
		property_number("Período (s)",0.1,60,part.period,0.1,func(v): part.period = v)
	if part.kind in ["resistor","motor","servo","lamp","thruster","piston"]:
		property_number("Resistência (Ω)",0.1,1000,part.resistance,0.1,func(v): part.resistance = v)
	if part.kind == "fuse":
		property_number("Limite (A)",0.1,100,part.current_limit,0.1,func(v): part.current_limit = v)
	var check := CheckButton.new()
	check.text = "Ativado"
	check.button_pressed = part.enabled
	check.toggled.connect(func(v): part.enabled = v)
	property_box.add_child(check)
	property_dialog.popup_centered()

func checkpoint() -> void:
	if running:
		return
	undo_stack.append(world_data())
	if undo_stack.size() > 30:
		undo_stack.pop_front()
	redo_stack.clear()

func undo() -> void:
	if running or undo_stack.is_empty():
		return
	redo_stack.append(world_data())
	restore_world(undo_stack.pop_back())

func redo() -> void:
	if running or redo_stack.is_empty():
		return
	undo_stack.append(world_data())
	restore_world(redo_stack.pop_back())

func assembly_data() -> Dictionary:
	if selected == null:
		return {}
	var ids := {selected.uid:true}
	var queue := [selected.uid]
	while not queue.is_empty():
		var id = queue.pop_front()
		for edge in network.links:
			var other := -1
			if edge.a == id:
				other = int(edge.b)
			elif edge.b == id:
				other = int(edge.a)
			if other >= 0 and not ids.has(other):
				ids[other] = true
				queue.append(other)
	var rows := []
	var edges := []
	for id in ids:
		rows.append(parts[id].serialize())
	for edge in network.links:
		if ids.has(edge.a) and ids.has(edge.b):
			edges.append(edge.duplicate(true))
	return {"version":1,"parts":rows,"links":edges}

func save_assembly(path: String) -> void:
	var data := assembly_data()
	if data.is_empty():
		return
	var file := FileAccess.open(path,FileAccess.WRITE)
	if file == null:
		message("Falha ao salvar montagem.")
		return
	file.store_string(JSON.stringify(data))
	file.close()
	message("Montagem conectada salva.")

func insert_assembly(path: String) -> void:
	if running:
		message("Pause para inserir uma montagem.")
		return
	var file := FileAccess.open(path,FileAccess.READ)
	if file == null:
		return
	var data = JSON.parse_string(file.get_as_text())
	if not data is Dictionary or not data.get("parts") is Array or not data.get("links") is Array:
		message("Montagem inválida.")
		return
	if parts.size()+data.parts.size() > MAX_PARTS or data.parts.is_empty():
		message("Limite de peças ou montagem vazia.")
		return
	var before := world_data()
	var merged := before.duplicate(true)
	var id_map := {}
	var offset := Vector3(target.x,0,target.z)
	for row in data.parts:
		if not row is Dictionary or not Catalog.ITEMS.has(row.get("kind")) or not row.get("p") is Array or row.p.size() != 3 or not row.has("id"):
			message("Montagem inválida.")
			return
		if id_map.is_empty():
			offset -= Vector3(row.p[0],0,row.p[2])
			offset += Vector3(2,0,2)
		var copy: Dictionary = row.duplicate(true)
		var new_id := next_id+id_map.size()
		id_map[int(row.id)] = new_id
		copy.id = new_id
		copy.p = [row.p[0]+offset.x,row.p[1]+offset.y,row.p[2]+offset.z]
		merged.parts.append(copy)
	for edge in data.links:
		if edge is Dictionary and id_map.has(int(edge.get("a",-1))) and id_map.has(int(edge.get("b",-1))):
			var copy: Dictionary = edge.duplicate(true)
			copy.a = id_map[int(edge.a)]
			copy.b = id_map[int(edge.b)]
			merged.links.append(copy)
	checkpoint()
	restore_world(merged)
	message("Montagem adicionada ao mundo.")

func open_environment() -> void:
	for node in property_box.get_children():
		property_box.remove_child(node)
		node.queue_free()
	property_dialog.title = "Ambiente"
	checkpoint()
	property_number("Gravidade (m/s²)",0,30,world_gravity,0.1,func(v):
		world_gravity = v
		for part in parts.values():
			part.gravity_scale = v/9.8)
	property_number("Vento X",-20,20,wind.x,0.5,func(v): wind.x = v)
	property_number("Vento Z",-20,20,wind.z,0.5,func(v): wind.z = v)
	var check := CheckButton.new()
	check.text = "Água (modelo simplificado)"
	check.button_pressed = water_enabled
	check.toggled.connect(func(v): water_enabled = v)
	property_box.add_child(check)
	property_dialog.popup_centered()
