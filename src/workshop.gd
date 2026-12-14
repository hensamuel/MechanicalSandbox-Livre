extends Node3D
const Catalog = preload("res://src/catalog.gd")
const Part = preload("res://src/part.gd")
const Network = preload("res://src/network.gd")
const SAVE_PATH = "user://workshop.json"
const MAX_PARTS = 180
const LINK_NAMES = {"wire":"Cabo", "shaft":"Eixo", "gear":"Dentes", "belt":"Correia", "chain":"Corrente", "rope":"Corda", "signal":"Sinal RPM"}
const LINK_COLORS = {"wire":Color("#72e0ae"),"shaft":Color("#adb8ca"),"gear":Color("#f2bd72"),"belt":Color("#b99fff"),"chain":Color("#d9e0e9"),"rope":Color("#b6a48b"),"signal":Color("#6dcaff")}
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

func _ready() -> void:
	Engine.max_fps = 60
	make_world()
	make_ui()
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
	var top := HBoxContainer.new()
	top.set_anchors_and_offsets_preset(Control.PRESET_TOP_WIDE)
	top.offset_left = 12
	top.offset_right = -12
	top.offset_top = 10
	root.add_child(top)
	play_button = button(top,"▶ Simular",toggle_run)
	button(top,"Salvar",save_world)
	button(top,"Abrir",load_world)
	button(top,"Exemplo",demo)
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
	inspector = HBoxContainer.new()
	bottom.add_child(inspector)
	button(inspector,"↑ Elevar",func(): move_selected(Vector3(0,0.25,0)))
	button(inspector,"↓ Baixar",func(): move_selected(Vector3(0,-0.25,0)))
	button(inspector,"Girar",rotate_selected)
	button(inspector,"Fixar/soltar",anchor_selected)
	button(inspector,"RPM −",func(): change_rpm(-30))
	button(inspector,"RPM +",func(): change_rpm(30))
	button(inspector,"Excluir",delete_selected)
	mode_bar = HBoxContainer.new()
	bottom.add_child(mode_bar)
	mode_button = button(mode_bar,"Modo: construir",cycle_mode)
	button(mode_bar,"Orbitar/mover",func(): pan = not pan; message("Câmera: mover" if pan else "Câmera: orbitar"))
	link_button = button(mode_bar,"Cabo",cycle_link)
	teeth_button = button(mode_bar,"12 dentes",cycle_teeth)
	button(mode_bar,"Desconectar",disconnect_selected)
	catalog_bar = HBoxContainer.new()
	bottom.add_child(catalog_bar)
	for key in Catalog.ITEMS:
		var b := button(catalog_bar,Catalog.ITEMS[key].name,choose_item.bind(key))
		b.toggle_mode = true
		active_buttons[key] = b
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
	inspector.visible = selected != null and not running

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
			var error: String = network.connect_parts(link_start,part,link_kind)
			message("Conexão criada." if error.is_empty() else error)
			link_start = null
	elif part == null:
		var p: Vector3 = hit.position
		p.x = snappedf(p.x,0.25)
		p.z = snappedf(p.z,0.25)
		p.y = Catalog.ITEMS[item].size.y*0.5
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
		selected.position += offset

func rotate_selected() -> void:
	if selected != null and not running:
		selected.rotate_y(PI/4.0)

func anchor_selected() -> void:
	if selected != null and not running:
		if Catalog.rotor(selected.kind):
			message("Rotores têm suporte fixo nesta versão.")
			return
		selected.anchored = not selected.anchored
		refresh_ui()

func change_rpm(amount: float) -> void:
	if selected != null and selected.kind == "motor" and not running:
		selected.target_rpm = clampf(selected.target_rpm+amount,-600,600)
		refresh_ui()

func disconnect_selected() -> void:
	if selected != null and not running:
		network.remove(selected.uid)
		link_start = null
		message("Conexões da peça removidas.")

func delete_selected() -> void:
	if selected == null or running:
		return
	network.remove(selected.uid)
	parts.erase(selected.uid)
	selected.queue_free()
	selected = null
	link_start = null
	refresh_ui()

func toggle_run() -> void:
	running = not running
	link_start = null
	for part in parts.values():
		part.set_running(running)
	refresh_ui()
	message("Simulação ativa." if running else "Simulação pausada.")

func _physics_process(_delta: float) -> void:
	network.solve(parts,running)

func _process(delta: float) -> void:
	if running:
		for part in parts.values():
			part.animate(delta)
	fps_label.text = "%d FPS" % Engine.get_frames_per_second()
	line_mesh.clear_surfaces()
	if not network.links.is_empty():
		var mat := Catalog.material(Color.WHITE)
		mat.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
		mat.vertex_color_use_as_albedo = true
		line_mesh.surface_begin(Mesh.PRIMITIVE_LINES,mat)
		for edge in network.links:
			line_mesh.surface_set_color(LINK_COLORS[edge.kind])
			line_mesh.surface_add_vertex(parts[edge.a].position+Vector3(0,0.35,0))
			line_mesh.surface_set_color(LINK_COLORS[edge.kind])
			line_mesh.surface_add_vertex(parts[edge.b].position+Vector3(0,0.35,0))
		line_mesh.surface_end()

func clear_world() -> void:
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

func save_world() -> void:
	var rows := []
	for part in parts.values():
		rows.append(part.serialize())
	var file := FileAccess.open(SAVE_PATH,FileAccess.WRITE)
	if file == null:
		message("Não foi possível salvar.")
		return
	file.store_string(JSON.stringify({"version":1,"parts":rows,"links":network.links}))
	file.close()
	message("Oficina salva no dispositivo.")

func load_world() -> void:
	if not FileAccess.file_exists(SAVE_PATH):
		message("Nenhuma oficina salva.")
		return
	var file := FileAccess.open(SAVE_PATH,FileAccess.READ)
	if file == null:
		message("Não foi possível abrir.")
		return
	var data = JSON.parse_string(file.get_as_text())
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
	for row in data.parts:
		var part = spawn(row.kind,Vector3(row.p[0],row.p[1],row.p[2]),int(row.get("teeth",12)),int(row.id))
		part.rotation = Vector3(row.r[0],row.r[1],row.r[2])
		part.anchored = bool(row.get("anchored",false)) or Catalog.rotor(part.kind)
		part.target_rpm = clampf(float(row.get("rpm",120)),-600,600)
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
