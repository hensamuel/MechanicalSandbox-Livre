extends Node3D
const Catalog = preload("res://src/catalog.gd")
const Part = preload("res://src/part.gd")
const Network = preload("res://src/network.gd")
const ControlPanel = preload("res://src/control_panel.gd")
const TouchControls = preload("res://src/touch_controls.gd")
const LinkVisual = preload("res://src/link_visual.gd")
const Recovery = preload("res://src/recovery.gd")
const PortableSave = preload("res://src/portable_save.gd")
const TransformGizmo = preload("res://src/transform_gizmo.gd")
const Diagnostics = preload("res://src/diagnostics.gd")
const TestTerrain = preload("res://src/test_terrain.gd")
const JointSettings = preload("res://src/joint_settings.gd")
const CatalogPreview = preload("res://src/catalog_preview.gd")
const CatalogPreferences = preload("res://src/catalog_preferences.gd")
const OpenValley = preload("res://src/open_valley.gd")
const TerrainBatch = preload("res://src/terrain_batch.gd")
const Destruction = preload("res://src/destruction.gd")
const Handling = preload("res://src/material_handling.gd")
const PhysicalRope = preload("res://src/physical_rope.gd")
const VariableCable = preload("res://src/variable_cable.gd")
const Explorer = preload("res://src/explorer.gd")
const Weather = preload("res://src/weather.gd")
const SAVE_PATH = "user://workshop.json"
const MAX_PARTS = 180
const Suspension = preload("res://src/suspension.gd")
const LINK_NAMES = {"wire":"Cabo", "shaft":"Eixo", "gear":"Dentes", "belt":"Correia", "cross_belt":"Correia cruzada", "chain":"Corrente", "rope":"Corda", "signal":"Sinal", "weld":"Solda", "hinge":"Dobradiça", "pin":"Pivô", "slider":"Deslizante", "spring":"Mola", "actuator":"Atuador", "hose":"Mangueira", "fluid_actuator":"Haste do cilindro","planet_ring":"Coroa planetária","diff_left":"Diferencial E","diff_right":"Diferencial D","servo_joint":"Articulação servo","bevel_drive":"Engrenamento cônico","worm_drive":"Sem-fim","linear_drive":"Saída linear","damper":"Amortecimento","terminal_p":"Terminal +","terminal_n":"Terminal −","winch_cable":"Cabo de içamento","winch_guide":"Polia-guia do guincho","physical_rope":"Corda física segmentada","water_intake":"Captação de água","water_outlet":"Descarga de água","suspension":"Suspensão telescópica"}
const LINK_COLORS = {"wire":Color("#72e0ae"),"shaft":Color("#adb8ca"),"gear":Color("#f2bd72"),"belt":Color("#b99fff"),"cross_belt":Color("#b99fff"),"chain":Color("#d9e0e9"),"rope":Color("#b6a48b"),"signal":Color("#6dcaff"),"weld":Color("#a9aeb8"),"hinge":Color("#d0b788"),"pin":Color("#9cc7de"),"slider":Color("#e5ab88"),"spring":Color("#a9d1d7"),"actuator":Color("#f6a4a4"),"hose":Color("#54b6c9"),"fluid_actuator":Color("#c2d0d8"),"planet_ring":Color("#e2bd78"),"diff_left":Color("#d7c29c"),"diff_right":Color("#d7c29c"),"servo_joint":Color("#b6a0e3"),"bevel_drive":Color("#e2bd78"),"worm_drive":Color("#e2bd78"),"linear_drive":Color("#9fc0d6"),"damper":Color("#a9d1d7"),"terminal_p":Color("#e98d80"),"terminal_n":Color("#7c9cc9"),"winch_cable":Color("#c8bca5"),"winch_guide":Color("#a89674"),"physical_rope":Color("#b7a58a"),"water_intake":Color("#5c9fbe"),"water_outlet":Color("#8cd8da"),"suspension":Color("#d6bb80")}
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
var channels := [0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0]
var panel_config := ControlPanel.defaults()
var touch_panel
var touch_layout := TouchControls.defaults()
var touch_panel_enabled := false
var touch_edit := false
var touch_tools: HBoxContainer
var link_timer := 0.0
var panel_widgets: Array[Control] = []
var panel_dialog: AcceptDialog
var panel_channel: OptionButton
var panel_fields: VBoxContainer
var panel_name: LineEdit
var panel_edit_index := 0
var group_picker: OptionButton
var camera_mode := 0
var camera_speed := 6.0
var camera_sensitivity := 1.0
var camera_move := Vector3.ZERO
var free_position := Vector3(0,5,12)
var follow_id := -1
var mounted_id := -1
var camera_row: HBoxContainer
var camera_mode_button: Button
var camera_orthographic := false
var camera_fov := 58.0
var manual_dialog: AcceptDialog
var manual_fields: VBoxContainer
var held_part = null
var joints: Array[Node] = []
var servo_joints := []
var snap_step := 0.25
var surface_place := false
var gizmo
var gizmo_mode := 0
var gizmo_touch := -2
var gizmo_last := Vector2.ZERO
var gizmo_accum := 0.0
var gizmo_applied := 0.0
var gizmo_scale := 1.0
var performance_mode := 1
var show_grid := true
var show_links := true
var grid_visual: MeshInstance3D
var links_visual: MeshInstance3D
var animation_timer := 0.0
var catalog_search: LineEdit
var catalog_dialog: AcceptDialog
var catalog_preview
var catalog_options: OptionButton
var catalog_preview_label: Label
var favorite_button: Button
var favorite_keys: Array = []
var recent_keys: Array = []
var preview_place := false
var ghost
var ghost_kind := ""
var ghost_teeth := -1
var ghost_valid := false
var home_panel: Control
var live_info: Label
var live_info_timer := 0.0
var examples_dialog: ConfirmationDialog
var example_picker: OptionButton
var example_description: Label
var diagnostics_dialog: AcceptDialog
var diagnostics_label: RichTextLabel
var diagnostics_timer := 0.0
var menu_actions := {}
var visual_time := 0.0
var show_flow := true
var terrain_mode := 0
var terrain_root: Node3D
var floor_body: StaticBody3D
var valley
var valley_seed := 2026
var terrain_brush_radius := 4.0
var terrain_brush_depth := 1.0
var terrain_brush_raise := false
var terrain_update_timer := 0.0
var drill_cursor := 0
var voxel_progress := {}
var grab_id := -1
var grab_range := 2.5
var grab_button: Button
var mining_drop := true
var selective_terrain := false
var wide_valley := false
var cpu_profile := 0
var graphics_profile := 1
var graphics_effective := 1
var adaptive_graphics := false
var adaptive_quality := preload("res://src/adaptive_quality.gd").new()
var app_focused := true
var terrain_lod := true
var terrain_native := true
var paused_network_timer := 0.0
var control_scale := 1.0
var control_deadzone := 0.0
var control_alpha := 1.0
var interface_margin := 24.0
var safe_top: PanelContainer
var safe_bottom: VBoxContainer
var ui_root: Control
var safe_timer := 0.0
var transfer_dialog: AcceptDialog
var transfer_text: TextEdit
var transfer_status: Label
var transfer_file: FileDialog
var transfer_pending := {}
var frame_times: Array[float] = []
var benchmark_active := false
var benchmark_elapsed := 0.0
var benchmark_frames: Array[float] = []
var benchmark_physics := 0.0
var benchmark_ticks := 0
var benchmark_solver_total := [0,0,0,0,0,0]
var benchmark_solver_count := [0,0,0,0,0,0]
var benchmark_solver_native := [0,0,0,0,0,0]
const BENCHMARK_SOLVERS = ["transmissao","circuitos","fluidos","agua_superficial","mina","caverna"]
var benchmark_report := {}
var benchmark_context := {}
var last_physics_usec := 0
var physics_average_usec := 0.0
var link_signature := 0
var last_link_render_valid := false
var dynamic_water := false
var underground_water := false
var rain_accumulation := false
var rainfall_mm_min := 20.0
var geological_stability := false
var physical_ropes := PhysicalRope.new()
var variable_cables := VariableCable.new()
var collapsed_cells := 0
var water_tick := 0.0
var collision_timer := 0.0
var handling := Handling.new()
var destruction_enabled := false
var destruction := Destruction.new()
var impacts: Array[Dictionary] = []
var explorer
var explorer_spawn := Vector3(0,1,0)
var explorer_flashlight := false
var weather := Weather.new()
var world_env: Environment
var sun_light: DirectionalLight3D
var joint_stress: Array[Dictionary] = []
var joint_break_count := 0
var explorer_jump: Button
var modal_blocked := false
var paint_color := Color("#9b86ce")
var paint_material := 0
var editing_joint_index := -1
const MATERIAL_NAMES = ["Somente cor","Metal","Borracha","Plástico","Madeira"]
var clear_confirm: ConfirmationDialog
var build_menu: MenuButton
var selected_menu: MenuButton
var multi_mode := false
var selection_ids := {}
var recovery_timer := 0.0
var recovery_dirty := false
var recovery_confirm: ConfirmationDialog
var camera_touches := {}
var camera_pinch := false
var camera_touch_distance := 0.0
var camera_touch_center := Vector2.ZERO
var camera_touch_origin := Vector2.ZERO
var camera_touch_dragged := false
var snapshot: Dictionary = {}
var library_dialog: ConfirmationDialog
var library_name: LineEdit
var library_list: OptionButton
var library_preview: Label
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
	load_device_preferences()
	var prefs := CatalogPreferences.load_data()
	favorite_keys = prefs.favorites
	recent_keys = prefs.recent
	preview_place = prefs.preview
	make_ui()
	apply_device_style()
	line_material = Catalog.material(Color.WHITE)
	line_material.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	line_material.vertex_color_use_as_albedo = true
	update_camera()
	message("Toque no chão para colocar uma peça. Arraste para orbitar.")

func make_world() -> void:
	var env := WorldEnvironment.new()
	env.environment = Environment.new()
	world_env = env.environment
	env.environment.background_mode = Environment.BG_COLOR
	env.environment.background_color = Color("#252d3b")
	env.environment.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	env.environment.ambient_light_color = Color("#dce7ff")
	env.environment.ambient_light_energy = 0.85
	add_child(env)
	var light := DirectionalLight3D.new()
	sun_light = light
	light.rotation_degrees = Vector3(-55,-35,0)
	light.light_energy = 0.8
	light.shadow_enabled = false
	add_child(light)
	var floor := StaticBody3D.new()
	floor_body = floor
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
	grid_visual = MeshInstance3D.new()
	grid_visual.mesh = grid
	add_child(grid_visual)
	terrain_root = Node3D.new()
	add_child(terrain_root)
	links_visual = MeshInstance3D.new()
	links_visual.mesh = line_mesh
	add_child(links_visual)
	camera = Camera3D.new()
	camera.fov = 58.0
	camera.far = 120.0
	add_child(camera)
	camera.current = true
	weather.setup(self)

func button(parent: Control, title: String, callback: Callable) -> Button:
	var b := Button.new()
	b.text = title
	b.custom_minimum_size = Vector2(68,44)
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
	ui_root = root
	var theme := Theme.new()
	theme.default_font_size = 17
	theme.set_color("font_color","Button",Color("#edf0f6"))
	theme.set_color("font_pressed_color","Button",Color("#ffffff"))
	theme.set_color("font_disabled_color","Button",Color("#9da3b0"))
	theme.set_constant("separation","VBoxContainer",6)
	theme.set_constant("separation","HBoxContainer",8)
	for state in ["normal","hover","pressed","disabled","focus"]:
		var style := StyleBoxFlat.new()
		style.bg_color = Color("#30323b") if state != "pressed" else Color("#7659b7")
		if state == "hover":
			style.bg_color = Color("#454653")
		if state == "disabled":
			style.bg_color = Color("#343843")
		style.set_corner_radius_all(14)
		style.content_margin_left = 10
		style.content_margin_right = 10
		style.content_margin_top = 6
		style.content_margin_bottom = 6
		if state=="focus":
			style.set_border_width_all(2)
			style.border_color = Color("#c3aef2")
		theme.set_stylebox(state,"Button",style)
	var panel_style := StyleBoxFlat.new()
	panel_style.bg_color = Color(0.10,0.11,0.14,0.96)
	panel_style.set_corner_radius_all(18)
	panel_style.set_border_width_all(1)
	panel_style.border_color = Color("#414958")
	panel_style.content_margin_left = 8
	panel_style.content_margin_right = 8
	panel_style.content_margin_top = 4
	panel_style.content_margin_bottom = 4
	theme.set_stylebox("panel","PanelContainer",panel_style)
	for state in ["normal","hover","pressed","disabled","focus"]:
		theme.set_stylebox(state,"MenuButton",theme.get_stylebox(state,"Button"))
	theme.set_stylebox("panel","PopupPanel",panel_style)
	theme.set_stylebox("panel","PopupMenu",panel_style)
	theme.set_stylebox("panel","AcceptDialog",panel_style)
	for state in ["normal","hover","pressed","disabled","focus"]:
		theme.set_stylebox(state,"OptionButton",theme.get_stylebox(state,"Button"))
	root.theme = theme
	layer.add_child(root)
	gizmo = TransformGizmo.new()
	root.add_child(gizmo)
	gizmo.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	gizmo.hide()
	touch_panel = TouchControls.new()
	root.add_child(touch_panel)
	touch_panel.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	touch_panel.offset_top = 74
	touch_panel.offset_bottom = -170
	touch_panel.offset_left = 12
	touch_panel.offset_right = -12
	touch_panel.channel_changed.connect(overlay_channel)
	touch_panel.layout_changed.connect(func(): touch_layout = touch_panel.layout.duplicate(true))
	touch_panel.hide()
	var top_panel := PanelContainer.new()
	safe_top = top_panel
	top_panel.set_anchors_and_offsets_preset(Control.PRESET_TOP_WIDE)
	top_panel.offset_left = 10
	top_panel.offset_right = -10
	top_panel.offset_top = 8
	top_panel.offset_bottom = 58
	root.add_child(top_panel)
	var top_scroll := ScrollContainer.new()
	top_scroll.horizontal_scroll_mode = ScrollContainer.SCROLL_MODE_AUTO
	top_scroll.vertical_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED
	top_panel.add_child(top_scroll)
	var top := HBoxContainer.new()
	top.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	top.add_theme_constant_override("separation",6)
	top_scroll.add_child(top)
	play_button = button(top,"▶ Simular",toggle_run)
	add_menu(top,"Oficina",[
		["Salvar mundo",open_library.bind("save")],["Abrir mundo",open_library.bind("load")],
		["Inserir montagem",open_library.bind("assembly_load")],["Compartilhar / importar",open_transfer],["Recuperação",open_recovery],
		["Exemplos",open_examples],["Limpar mundo",confirm_clear],["Tela inicial",open_home]])
	button(top,"Reset",reset_run)
	add_menu(top,"Vista",[
		["Alternar câmera",cycle_camera],["Configurar câmera",open_camera_settings],
		["Câmera da peça",view_selected_camera],["Focar seleção",focus_selected],["Locais do vale",open_landmarks],["Explorar a pé",enter_explorer],["Segurar / soltar objeto",toggle_grab],["Sair do personagem",leave_explorer],["Lanterna",toggle_flashlight],
		["Aproximar",zoom_by.bind(-2.0)],["Afastar",zoom_by.bind(2.0)]])
	camera_mode_button = button(top,"Câmera: órbita",cycle_camera)
	add_menu(top,"Controle",[
		["Painel multitoque",toggle_touch_panel],["Editar layout",toggle_touch_edit],["Ergonomia dos controles",open_touch_style],
		["Configurar canais",open_panel_settings],["Controle local",open_manual_control]])
	add_menu(top,"Ajustes",[
		["Ambiente",open_environment],["Clima e horário",open_weather],["Desempenho",open_performance],["Benchmark de 20 s",start_benchmark],["Último benchmark",open_benchmark_report],["Sobre",open_about],
		["Diagnóstico",open_diagnostics],["Inspecionar peça",open_live_properties]])
	var spacer := Control.new()
	spacer.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	top.add_child(spacer)
	fps_label = Label.new()
	top.add_child(fps_label)
	var bottom := VBoxContainer.new()
	safe_bottom = bottom
	bottom.set_anchors_and_offsets_preset(Control.PRESET_BOTTOM_WIDE)
	bottom.grow_vertical = Control.GROW_DIRECTION_BEGIN
	bottom.offset_left = 12
	bottom.offset_right = -12
	bottom.offset_bottom = -10
	root.add_child(bottom)
	status = Label.new()
	status.text = "MechanicalSandbox Livre • by HS_Artist"
	status.add_theme_color_override("font_color",Color("#e2d8ff"))
	status.text_overrun_behavior = TextServer.OVERRUN_TRIM_ELLIPSIS
	bottom.add_child(status)
	selected_label = Label.new()
	selected_label.text_overrun_behavior = TextServer.OVERRUN_TRIM_ELLIPSIS
	bottom.add_child(selected_label)
	inspector = scroll_row(bottom)
	button(inspector,"Propriedades",open_properties)
	button(inspector,"Gizmo",cycle_gizmo)
	button(inspector,"Fixar/soltar",anchor_selected)
	button(inspector,"Duplicar",duplicate_selected)
	selected_menu = add_menu(inspector,"Ações da peça",[
		["Transformar seleção",open_group_move],["Duplicar conjunto",duplicate_group],
		["Selecionar montagem",select_connected.bind(false)],["Selecionar estrutura mecânica",select_connected.bind(true)],
		["Gerenciar conexões",open_connection_manager],["Configurar junta / corda",open_joint_picker],["Pintar seleção",paint_selection],
		["Salvar montagem",open_library.bind("assembly_save")],["Remover todas as conexões",confirm_disconnect_selected],
		["Elevar",move_selected.bind(Vector3(0,0.25,0))],["Baixar",move_selected.bind(Vector3(0,-0.25,0))],
		["Girar X",rotate_axis.bind(Vector3.RIGHT)],["Girar Y",rotate_selected],["Girar Z",rotate_axis.bind(Vector3.BACK)]])
	button(inspector,"Excluir",delete_selected)
	mode_bar = scroll_row(bottom)
	mode_button = button(mode_bar,"Modo: construir",open_tool_picker)
	link_button = button(mode_bar,"Cabo",open_connection_picker)
	teeth_button = button(mode_bar,"12 dentes",cycle_teeth)
	button(mode_bar,"Desfazer",undo)
	button(mode_bar,"Refazer",redo)
	build_menu = add_menu(mode_bar,"Construção",[
		["Encaixe",open_snap_settings],["Multisseleção",toggle_multi],["Pintura",open_paint],["Prévia de colocação",toggle_placement_preview],["Demolir",choose_tool.bind("demolish")],["Escavar / aterrar",open_sculpt],
		["Orbitar/mover",func(): pan = not pan; message("Arrasto: mover" if pan else "Arrasto: orbitar")]])
	group_picker = OptionButton.new()
	for group in Catalog.GROUPS:
		group_picker.add_item(group)
	group_picker.add_item("Favoritos")
	group_picker.add_item("Recentes")
	group_picker.item_selected.connect(func(_index): filter_catalog())
	var catalog_header := HBoxContainer.new()
	bottom.add_child(catalog_header)
	catalog_header.add_child(group_picker)
	catalog_search = LineEdit.new()
	catalog_search.placeholder_text = "Buscar peça"
	catalog_search.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	catalog_search.text_changed.connect(func(_v): filter_catalog())
	catalog_header.add_child(catalog_search)
	button(catalog_header,"Catálogo 3D",open_catalog_browser)
	favorite_button = button(catalog_header,"☆",toggle_favorite.bind(""))
	catalog_bar = scroll_row(bottom)
	for key in Catalog.ITEMS:
		var b := button(catalog_bar,Catalog.ITEMS[key].name,choose_item.bind(key))
		b.toggle_mode = true
		active_buttons[key] = b
	live_row = scroll_row(bottom)
	touch_tools = scroll_row(bottom)
	button(touch_tools,"Concluir",toggle_touch_edit)
	button(touch_tools,"Tamanho −",func(): touch_panel.resize_selected(-0.03))
	button(touch_tools,"Tamanho +",func(): touch_panel.resize_selected(0.03))
	button(touch_tools,"Restaurar layout",reset_touch_layout)
	button(touch_tools,"Canais",open_panel_settings)
	camera_row = scroll_row(bottom)
	for entry in [["←",Vector3.LEFT],["→",Vector3.RIGHT],["Avançar",Vector3.FORWARD],["Recuar",Vector3.BACK],["Subir",Vector3.UP],["Descer",Vector3.DOWN]]:
		var move_button := button(camera_row,entry[0],func(): pass)
		var direction: Vector3 = entry[1]
		move_button.button_down.connect(func(): camera_move += direction)
		move_button.button_up.connect(func(): camera_move -= direction)
	explorer_jump = button(camera_row,"Pular / subir",request_jump)
	grab_button = button(camera_row,"Segurar",toggle_grab)
	button(camera_row,"Lanterna",toggle_flashlight)
	setup_dialogs(root)
	setup_transfer(root)
	setup_control_dialogs(root)
	recovery_confirm = ConfirmationDialog.new()
	recovery_confirm.title = "Recuperar oficina"
	recovery_confirm.dialog_text = "Substituir a oficina atual pela última recuperação automática?"
	root.add_child(recovery_confirm)
	recovery_confirm.confirmed.connect(restore_recovery)
	setup_finish_dialogs(root)
	setup_catalog_browser(root)
	setup_home(root)
	live_info = Label.new()
	live_info.text_overrun_behavior = TextServer.OVERRUN_TRIM_ELLIPSIS
	live_info.add_theme_color_override("font_color",Color("#b7d9ce"))
	bottom.add_child(live_info)
	live_info.hide()
	root.resized.connect(update_safe_layout)
	update_safe_layout()
	rebuild_panel()
	filter_catalog()
	refresh_ui()

func refresh_ui() -> void:
	if is_instance_valid(favorite_button):
		favorite_button.text = "★" if favorite_keys.has(item) else "☆"
	if is_instance_valid(live_info):
		live_info.visible = running and selected!=null
	if is_instance_valid(build_menu):
		build_menu.disabled = running
	for key in active_buttons:
		active_buttons[key].set_pressed_no_signal(key == item and tool == "place")
	var modes := {"place":"construir","select":"selecionar","link":"conectar","paint":"pintar","demolish":"demolir","sculpt":"terreno"}
	mode_button.text = "Modo: " + modes[tool]
	link_button.text = LINK_NAMES[link_kind]
	teeth_button.text = "%d dentes" % tooth_count
	play_button.text = "■ Pausar" if running else "▶ Simular"
	var description := "%d/%d peças" % [parts.size(),MAX_PARTS]
	if selected != null:
		description += "  •  " + (Catalog.ITEMS[selected.kind].name if selected.part_name.is_empty() else selected.part_name)
		description += "  •  fixo" if selected.anchored else "  •  livre"
		if selected.kind == "gear":
			description += "  •  %d dentes" % selected.teeth
		if selected.kind == "motor":
			description += "  •  alvo %.0f RPM" % selected.target_rpm
	if multi_mode:
		description += " • %d selecionadas" % selection_ids.size()
	selected_label.text = description
	inspector.get_parent().visible = selected != null and not running
	live_row.get_parent().visible = running and not touch_panel_enabled
	touch_tools.get_parent().visible = touch_edit
	touch_panel.set_active(touch_edit or (running and touch_panel_enabled),touch_edit)
	catalog_bar.get_parent().visible = not running
	mode_bar.get_parent().visible = not running
	group_picker.get_parent().visible = not running
	camera_row.get_parent().visible = camera_mode in [1,4]
	explorer_jump.visible = camera_mode==4
	grab_button.visible = camera_mode in [1,4]
	grab_button.text = "Soltar" if grab_id>=0 else "Segurar"
	camera_mode_button.text = ["Câmera: órbita","Câmera: livre","Câmera: seguir","Câmera: peça","A pé"][camera_mode]

func message(value: String) -> void:
	status.text = value

func choose_item(key: String) -> void:
	if not Catalog.ITEMS.has(key):
		return
	recent_keys.erase(key)
	recent_keys.push_front(key)
	while recent_keys.size()>CatalogPreferences.MAX_RECENT:
		recent_keys.pop_back()
	store_catalog_preferences()
	item = key
	tool = "place"
	link_start = null
	refresh_ui()
	filter_catalog()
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
	if camera_mode == 3:
		return
	camera.projection = Camera3D.PROJECTION_ORTHOGONAL if camera_orthographic and camera_mode not in [1,4] else Camera3D.PROJECTION_PERSPECTIVE
	camera.size = distance
	camera.fov = camera_fov
	var direction := Vector3(sin(yaw)*cos(pitch),sin(pitch),cos(yaw)*cos(pitch))
	if camera_mode in [1,4]:
		if camera_mode==4 and is_instance_valid(explorer):
			free_position = explorer.global_position+Vector3.UP*1.55
		camera.position = free_position
		camera.look_at(free_position-direction)
	else:
		if camera_mode == 2 and parts.has(follow_id):
			target = parts[follow_id].global_position
		camera.position = target + direction*distance
		camera.look_at(target)

func _unhandled_input(event: InputEvent) -> void:
	if modal_blocked or home_panel.visible or catalog_dialog.visible or transfer_dialog.visible or transfer_file.visible:
		return
	if handle_gizmo_input(event):
		return
	if event is InputEventScreenTouch or event is InputEventScreenDrag:
		handle_camera_touch(event)
		return
	if event is InputEventMouse and event.device==InputEvent.DEVICE_ID_EMULATION:
		return
	if event is InputEventMouse and touch_panel.visible:
		if touch_panel.contains_screen(event.position) or not touch_panel.owners.is_empty():
			down = false
			return
	if event is InputEventMouseButton:
		if event.button_index == MOUSE_BUTTON_WHEEL_UP and event.pressed:
			zoom_by(-1.0)
		elif event.button_index == MOUSE_BUTTON_WHEEL_DOWN and event.pressed:
			zoom_by(1.0)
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
			if camera_mode == 3:
				return
			if pan and camera_mode == 0:
				var right := camera.global_basis.x
				var forward := Vector3(right.z,0,-right.x)
				target -= (right*change.x + forward*change.y)*distance*0.002
			else:
				yaw -= change.x*0.008*camera_sensitivity
				pitch = clampf(pitch+change.y*0.008*camera_sensitivity,-1.45 if camera_mode in [1,4] else 0.15,1.45)
			update_camera()

func tap(pos: Vector2) -> void:
	if camera_mode == 3:
		return
	var origin := camera.project_ray_origin(pos)
	var direction := camera.project_ray_normal(pos)
	var query := PhysicsRayQueryParameters3D.create(origin, origin+direction*((500.0 if wide_valley else 300.0) if terrain_mode==4 else 120.0))
	query.collision_mask = 1
	var hit := get_world_3d().direct_space_state.intersect_ray(query)
	if hit.is_empty():
		return
	var body = hit.collider
	var part = body if body is Part else null
	if tool=="sculpt" and not running:
		if is_instance_valid(valley) and body.has_meta("voxel_terrain"):
			if terrain_brush_raise:
				message("Aterro volumétrico ainda não disponível.")
				return
			checkpoint()
			excavate_voxel(hit.position,hit.normal,false)
			valley.quarry.flush(16)
			return
		if is_instance_valid(valley) and body.has_meta("editable_terrain"):
			checkpoint()
			if valley.sculpt(hit.position,terrain_brush_radius,terrain_brush_depth*(1 if terrain_brush_raise else -1)):
				valley.flush_edits(16)
				recovery_dirty = true
			else:
				message("Área protegida ou limite de escavação.")
		return
	if tool=="demolish" and not running:
		if part!=null:
			checkpoint()
			remove_damaged_part(part.uid,false)
		elif is_instance_valid(valley) and body.has_meta("scenery_id"):
			checkpoint()
			valley.damage_prop(str(body.get_meta("scenery_id")),1.0)
			recovery_dirty = true
		return
	if tool=="paint" and not running:
		if part!=null:
			checkpoint()
			paint_part(part)
			select_part(part)
		return
	if tool == "select" or running:
		if multi_mode and not running and part!=null:
			toggle_selected(part)
			return
		select_part(part)
		if running and part != null and Catalog.manual_control(part.kind) and part.channel == 0:
			open_manual_control()
		elif running and part != null and part.kind == "switch":
			live_switch()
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
			if error.is_empty():
				link_start = null
			else:
				# Keep the chosen origin so the player can correct an invalid destination.
				select_part(link_start)
	elif part == null or surface_place:
		var p: Vector3 = hit.position
		var normal: Vector3 = hit.normal
		var new_part = null
		if parts.size()>=MAX_PARTS:
			message("Limite de peças atingido.")
			return
		checkpoint()
		new_part = spawn(item,p,tooth_count)
		var extent: float = new_part.placement_half(normal)
		p = snap_on_face(p,normal,extent)
		new_part.position = p
		select_part(new_part)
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
	part.apply_surface()
	part.gravity_scale = world_gravity/9.8
	part.position = p
	add_child(part)
	parts[id] = part
	part.impact_report.connect(queue_impact)
	refresh_ui()
	return part

func select_part(part) -> void:
	for id in selection_ids:
		if parts.has(id):
			parts[id].highlight.visible = false
	selection_ids.clear()
	if selected != null and is_instance_valid(selected):
		selected.highlight.visible = false
	selected = part
	if selected != null:
		selected.highlight.visible = true
		selection_ids[selected.uid] = true
	refresh_ui()

func move_selected(offset: Vector3) -> void:
	if selected != null and not running:
		checkpoint()
		for id in selection_ids:
			if parts.has(id):
				parts[id].position += offset

func rotate_selected() -> void:
	if selected != null and not running:
		checkpoint()
		rotate_group(Vector3.UP,PI/4.0)

func anchor_selected() -> void:
	if selected != null and not running:
		checkpoint()
		var new_state: bool = not selected.anchored
		for id in selection_ids:
			if parts.has(id):
				parts[id].anchored = new_state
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
	if selection_ids.has(mounted_id) or selection_ids.has(follow_id):
		set_camera_mode(0)
	checkpoint()
	for id in selection_ids:
		if parts.has(id):
			network.remove(id)
			parts[id].queue_free()
			parts.erase(id)
	selection_ids.clear()
	selected = null
	link_start = null
	refresh_ui()

func toggle_run() -> void:
	if running and benchmark_active:
		benchmark_active = false
	handling.clear()
	release_grab()
	voxel_progress.clear()
	hide_ghost()
	end_gizmo()
	touch_panel.release_all()
	touch_edit = false
	if not running:
		snapshot = world_data()
		if recovery_dirty:
			write_recovery()
	running = not running
	link_start = null
	if running:
		build_joints()
	else:
		clear_joints()
		panel_config = ControlPanel.reset_transient(panel_config)
		rebuild_panel()
		for part in parts.values():
			if Catalog.manual_control(part.kind) and part.control_return:
				part.set_control(part.control_rest)
	for part in parts.values():
		part.set_running(running)
		part.set_impact_reporting(running and (destruction_enabled or part_has_breakable_joint(part.uid)))
	if running:
		physical_ropes.build(self,parts,network.links,world_gravity)
		variable_cables.build(self,parts,network,world_gravity)
	if not running:
		impacts.clear()
		destruction.clear(self)
	update_terrain_collisions()
	refresh_ui()
	message("Simulação ativa." if running else "Simulação pausada.")

func _physics_process(delta: float) -> void:
	var physics_started := Time.get_ticks_usec()
	if terrain_mode==4 and is_instance_valid(valley):
		collision_timer += delta
		if collision_timer>=0.2:
			collision_timer = 0
			update_terrain_collisions()
	if running:
		update_grab()
	if camera_mode==4 and is_instance_valid(explorer):
		step_explorer(delta)
	if running:
		consume_impacts()
		check_joint_strain()
		destruction.tick(self,delta)
	if running:
		update_sensors(delta)
	paused_network_timer += delta
	if running or paused_network_timer>=0.1:
		network.native_enabled = terrain_native
		network.native_workers = TerrainBatch.worker_count(cpu_profile,OS.get_processor_count(),OS.has_feature("mobile"))
		network.solve(parts,running,delta,channels)
		if benchmark_active and running:
			record_solver_benchmark(0,network.mechanical_usec,network.mechanical_backend)
			record_solver_benchmark(1,network.circuit_usec,network.circuit_backend)
			record_solver_benchmark(2,network.fluid_usec,network.fluid_backend)
		paused_network_timer = 0
	if running:
		variable_cables.tick(parts,delta,world_gravity)
		handling.tick(parts,network.links,delta,world_gravity)
	if running and terrain_mode==4 and is_instance_valid(valley):
		water_tick += delta
		if water_tick>=0.25:
			if dynamic_water:
				update_water_pumps(water_tick)
			var rain_depth := rainfall_mm_min/60000.0*water_tick if rain_accumulation and weather.mode==2 else 0.0
			valley.water_step(water_tick,rain_depth)
			if benchmark_active and dynamic_water:
				record_solver_benchmark(3,valley.surface_step_usec,valley.flood.last_backend)
				if underground_water:
					record_solver_benchmark(4,valley.mine_step_usec,valley.mine_water.last_backend)
					record_solver_benchmark(5,valley.cave_step_usec,valley.cave_water.last_backend)
			if dynamic_water:
				recovery_dirty = true
			water_tick = 0
		terrain_update_timer += delta
		if terrain_update_timer>=0.25:
			update_drills(terrain_update_timer)
			if geological_stability:
				update_quarry_collapse()
			terrain_update_timer = 0.0
			valley.flush_edits(4)
			valley.quarry.flush(4)
	if running:
		update_servo_joints()
		for part in parts.values():
			if part.freeze:
				continue
			part.apply_central_force(wind*0.3)
			if part.kind == "wing":
				var velocity: Vector3 = part.linear_velocity-wind
				var forward: float = velocity.dot(part.global_basis.z)
				part.apply_central_force(part.global_basis.y*minf(forward*forward*0.15,100.0))
			if terrain_mode==4:
				apply_river_force(part)
			elif water_enabled and part.position.y < 1.0:
				var depth := clampf(1.0-float(part.position.y),0,1)
				var buoyancy: float = 20.0 if part.kind == "float" else 3.0
				part.apply_central_force(Vector3.UP*depth*buoyancy*part.scale_factor-part.linear_velocity*depth*2.0)
	last_physics_usec = Time.get_ticks_usec()-physics_started
	physics_average_usec = lerpf(physics_average_usec,float(last_physics_usec),0.08)
	if benchmark_active:
		benchmark_physics += last_physics_usec
		benchmark_ticks += 1

func _process(delta: float) -> void:
	frame_times.append(delta*1000.0)
	if frame_times.size()>120:
		frame_times.pop_front()
	if benchmark_active:
		benchmark_elapsed += delta
		benchmark_frames.append(delta*1000)
		if benchmark_elapsed>=20.0:
			finish_benchmark()
	safe_timer += delta
	if safe_timer>=1:
		safe_timer = 0
		update_safe_layout()
	var view_camera := get_viewport().get_camera_3d()
	if view_camera!=null:
		weather.tick(delta,world_env,sun_light,view_camera.global_position,terrain_mode==4,running or camera_mode==4,graphics_effective==0,explorer_flashlight and camera_mode in [1,4])
	live_info_timer += delta
	if live_info_timer>=0.25:
		live_info_timer = 0
		refresh_live_info()
	if running:
		visual_time += delta
	if diagnostics_dialog.visible:
		diagnostics_timer += delta
		if diagnostics_timer>=0.5:
			diagnostics_timer = 0
			refresh_diagnostics()
	if gizmo_touch==-2:
		update_gizmo()
	recovery_timer += delta
	if recovery_timer>=25.0:
		recovery_timer = 0.0
		if recovery_dirty and not running:
			write_recovery()
	var modal_open := property_dialog.visible or panel_dialog.visible or library_dialog.visible or manual_dialog.visible or recovery_confirm.visible or examples_dialog.visible or diagnostics_dialog.visible or clear_confirm.visible or catalog_dialog.visible or home_panel.visible or transfer_dialog.visible or transfer_file.visible
	if modal_open and not touch_panel.blocked:
		touch_panel.release_all()
		hide_ghost()
		camera_touches.clear()
		camera_move = Vector3.ZERO
		end_gizmo()
	touch_panel.blocked = modal_open
	modal_blocked = modal_open
	if adaptive_graphics and not benchmark_active and app_focused and not modal_open and (running or camera_mode in [1,4]):
		if adaptive_quality.sample(delta,Engine.max_fps,graphics_profile):
			graphics_effective = adaptive_quality.level
			apply_graphics()
	else:
		adaptive_quality.reset_samples()
	if camera_mode == 1:
		var movement := camera_move
		if not modal_open:
			movement += Vector3(float(Input.is_physical_key_pressed(KEY_D))-float(Input.is_physical_key_pressed(KEY_A)),float(Input.is_physical_key_pressed(KEY_E))-float(Input.is_physical_key_pressed(KEY_Q)),float(Input.is_physical_key_pressed(KEY_S))-float(Input.is_physical_key_pressed(KEY_W)))
		if movement.length_squared() > 0.0:
			free_position += camera.global_basis * movement.normalized() * camera_speed * delta
			update_camera()
	elif camera_mode == 2:
		if parts.has(follow_id):
			update_camera()
		else:
			set_camera_mode(0)
	if running:
		animation_timer += delta
		if animation_timer>=1.0/(30.0 if performance_mode==0 or graphics_effective==0 else 60.0):
			for part in parts.values():
				part.animate(animation_timer)
			animation_timer = 0.0
	fps_timer += delta
	if fps_timer > 0.5:
		fps_timer = 0.0
		fps_label.text = "%d FPS • %.1f ms" % [Engine.get_frames_per_second(),1000.0/maxf(1.0,Engine.get_frames_per_second())]
	link_timer += delta
	if show_links and link_timer >= 1.0/(15.0 if performance_mode==0 or graphics_effective==0 else 30.0):
		link_timer = 0.0
		if not running:
			var signature := link_state_signature()
			if last_link_render_valid and signature==link_signature:
				return
			link_signature = signature
			last_link_render_valid = true
		else:
			last_link_render_valid = false
		line_mesh.clear_surfaces()
		if not network.links.is_empty():
			line_mesh.surface_begin(Mesh.PRIMITIVE_LINES,line_material)
			for edge in network.links:
				if edge.kind=="winch_guide":
					# Only show configuration spokes when no cable terminates the route.
					var has_cable := false
					for candidate in network.links:
						if candidate.kind=="winch_cable" and candidate.a==edge.a:
							has_cable = true
							break
					if has_cable:
						continue
				if edge.kind=="winch_cable":
					if running and network.segmented_active.has(edge.a):
						# The physical cable has its own continuous visual spans.
						continue
					var route: Array = network.cable_route(parts[edge.a],parts[edge.b],parts)
					for j in range(1,route.size()):
						LinkVisual.segment(line_mesh,route[j-1].global_position,route[j].global_position,LINK_COLORS[edge.kind])
					continue
				# Physical capsules already render the actual rope; a line remains visible in edit mode.
				if running and edge.kind=="physical_rope":
					var row_found := false
					for row in physical_ropes.ropes:
						if row.a==edge.a and row.b==edge.b:
							var previous: Vector3 = parts[edge.a].global_position
							for body in row.bodies:
								LinkVisual.segment(line_mesh,previous,body.global_position,LINK_COLORS[edge.kind])
								previous = body.global_position
							LinkVisual.segment(line_mesh,previous,parts[edge.b].global_position,LINK_COLORS[edge.kind])
							row_found = true
							break
					if row_found:
						continue
				LinkVisual.draw_link(line_mesh,parts[edge.a],parts[edge.b],edge,LINK_COLORS[edge.kind],visual_time,show_flow and performance_mode==1)
			line_mesh.surface_end()

func clear_world() -> void:
	handling.clear()
	release_grab()
	voxel_progress.clear()
	impacts.clear()
	destruction.clear(self)
	hide_ghost()
	end_gizmo()
	touch_panel.release_all()
	touch_edit = false
	set_camera_mode(0)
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
	return {"version":1,"parts":rows,"links":network.links.duplicate(true),"gravity":world_gravity,"terrain":terrain_mode,"valley_seed":valley_seed,"scenery_damage":valley.damage.duplicate(true) if is_instance_valid(valley) else {},"terrain_edits":valley.edits.duplicate(true) if is_instance_valid(valley) else {},"voxel_edits":valley.quarry.removed.duplicate(true) if is_instance_valid(valley) else {},"mining_drop":mining_drop,"selective_terrain":selective_terrain,"wide_valley":wide_valley,"dynamic_water":dynamic_water,"underground_water":underground_water,"rain_accumulation":rain_accumulation,"rainfall_mm_min":rainfall_mm_min,"cave_water_state":valley.cave_water.serialize() if is_instance_valid(valley) else {},"mine_water_state":valley.mine_water.serialize() if is_instance_valid(valley) else {},"geological_stability":geological_stability,"flood_state":valley.flood.serialize() if is_instance_valid(valley) else {},"destruction":destruction_enabled,"weather":weather.serialize(),"water":water_enabled,"wind":[wind.x,wind.y,wind.z],"panel":ControlPanel.reset_transient(panel_config),"touch_layout":touch_layout.duplicate(true),"touch_enabled":touch_panel_enabled,
		"snap_step":snap_step,"surface_place":surface_place,"performance":performance_mode,"show_grid":show_grid,"show_links":show_links,"show_flow":show_flow,"view":{"fov":camera_fov,"speed":camera_speed,"sensitivity":camera_sensitivity,"ortho":camera_orthographic,"target":[target.x,target.y,target.z],"free":[free_position.x,free_position.y,free_position.z],"yaw":yaw,"pitch":pitch,"distance":distance}}

func save_world(path: String = SAVE_PATH) -> void:
	if not PortableSave.write_new(path,JSON.stringify(world_data())):
		message("Não foi possível salvar. Arquivo existente ou erro de escrita.")
		return
	message("Oficina salva no dispositivo.")

func load_world(path: String = SAVE_PATH) -> void:
	if not FileAccess.file_exists(path):
		message("Nenhuma oficina salva.")
		return
	var result := PortableSave.read_text(path)
	if not result.error.is_empty():
		message(result.error)
		return
	var data = JSON.parse_string(result.text)
	restore_world(data)

func restore_world(data) -> void:
	var validation := PortableSave.validate(data)
	if not validation.is_empty():
		message(validation)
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
	panel_config = ControlPanel.sanitize(data.get("panel",[]))
	touch_layout = TouchControls.sanitize(data.get("touch_layout",[]))
	touch_panel_enabled = bool(data.get("touch_enabled",false))
	touch_edit = false
	snap_step = clampf(float(data.get("snap_step",0.25)),0,1)
	surface_place = bool(data.get("surface_place",false))
	show_grid = bool(data.get("show_grid",true))
	show_links = bool(data.get("show_links",true))
	show_flow = bool(data.get("show_flow",true))
	set_performance(clampi(int(data.get("performance",1)),0,1))
	rebuild_panel()
	var view: Dictionary = data.get("view",{}) if data.get("view") is Dictionary else {}
	camera_fov = clampf(float(view.get("fov",58)),35,100)
	camera_speed = clampf(float(view.get("speed",6)),0.5,20)
	camera_sensitivity = clampf(float(view.get("sensitivity",1)),0.2,3)
	camera_orthographic = bool(view.get("ortho",false))
	update_camera()
	world_gravity = clampf(float(data.get("gravity",9.8)),0,30)
	valley_seed = clampi(int(data.get("valley_seed",2026)),0,2147483647)
	destruction_enabled = bool(data.get("destruction",false))
	weather.restore(data.get("weather",{}))
	mining_drop = bool(data.get("mining_drop",true))
	selective_terrain = bool(data.get("selective_terrain",false))
	wide_valley = bool(data.get("wide_valley",false))
	dynamic_water = bool(data.get("dynamic_water",false))
	underground_water = bool(data.get("underground_water",false))
	rain_accumulation = bool(data.get("rain_accumulation",false))
	rainfall_mm_min = clampf(float(data.get("rainfall_mm_min",20)),0,120)
	geological_stability = bool(data.get("geological_stability",false))
	set_terrain(clampi(int(data.get("terrain",0)),0,4),data.get("scenery_damage",{}),data.get("terrain_edits",{}),data.get("voxel_edits",{}),data.get("flood_state",{}),data.get("mine_water_state",{}),data.get("cave_water_state",{}))
	var view_target = view.get("target",[])
	if view_target is Array and view_target.size()==3:
		target = Vector3(float(view_target[0]),float(view_target[1]),float(view_target[2]))
	var view_free = view.get("free",[])
	if view_free is Array and view_free.size()==3:
		free_position = Vector3(float(view_free[0]),float(view_free[1]),float(view_free[2]))
	yaw = float(view.get("yaw",0.65))
	pitch = clampf(float(view.get("pitch",0.72)),-1.45,1.45)
	distance = clampf(float(view.get("distance",13)),1.5,(220 if wide_valley else 140) if terrain_mode==4 else 60)
	update_camera()
	water_enabled = bool(data.get("water",false))
	var w: Array = data.get("wind",[0,0,0])
	wind = Vector3(w[0],w[1],w[2]) if w.size() == 3 else Vector3.ZERO
	for row in data.parts:
		var part = spawn(row.kind,Vector3(row.p[0],row.p[1],row.p[2]),int(row.get("teeth",12)),int(row.id))
		part.rotation = Vector3(row.r[0],row.r[1],row.r[2])
		part.anchored = bool(row.get("anchored",false))
		part.channel = clampi(int(row.get("channel",0)),0,ControlPanel.COUNT)
		part.part_name = str(row.get("name","")).left(40)
		part.control_min = clampf(float(row.get("control_min",part.control_min)),-1,1)
		part.control_max = clampf(float(row.get("control_max",part.control_max)),part.control_min,1)
		part.control_rest = clampf(float(row.get("control_rest",0)),part.control_min,part.control_max)
		part.control_return = bool(row.get("control_return",part.control_return))
		part.control_invert = bool(row.get("control_invert",false))
		part.set_control(float(row.get("control_value",part.control_rest)))
		part.threshold = clampf(float(row.get("threshold",0.5)),-1,1)
		part.gain = clampf(float(row.get("gain",part.gain)),0.1,1000) if part.kind in Catalog.EXTRA_SENSORS else clampf(float(row.get("gain",1)),-20,20)
		part.bias = clampf(float(row.get("bias",0)),-1,1)
		part.gear_ratio = clampf(float(row.get("gear_ratio",0.5)),-4,4)
		part.motor_torque = clampf(float(row.get("motor_torque",80)),1,250)
		part.durability = clampf(float(row.get("durability",100)),10,1000)
		part.drill_radius = clampf(float(row.get("drill_radius",2.4)),2.0,5.0)
		part.drill_rate = clampf(float(row.get("drill_rate",0.6)),0.1,2.0)
		part.pump_rate = clampf(float(row.get("pump_rate",0.3)),0.01,2.0)
		part.pump_head = clampf(float(row.get("pump_head",8)),0.5,25)
		part.drum_radius = clampf(float(row.get("drum_radius",0.22)),0.05,0.5)
		part.cable_min = clampf(float(row.get("cable_min",0.5)),0.25,10)
		part.cable_max = clampf(float(row.get("cable_max",20)),part.cable_min,50)
		part.cable_strength = clampf(float(row.get("cable_strength",250)),10,1000)
		part.cable_brake = bool(row.get("cable_brake",true))
		part.grip_reach = clampf(float(row.get("grip_reach",0.9)),0.3,2.0)
		part.grip_force = clampf(float(row.get("grip_force",180)),10,500)
		part.cargo_limit = clampf(float(row.get("cargo_limit",12)),1,30)
		part.health = clampf(float(row.get("health",part.durability)),0.01,part.durability)
		part.internal_resistance = clampf(float(row.get("internal_resistance",0.1)),0.02,20)
		part.capacitance = clampf(float(row.get("capacitance",0.1)),0.001,10)
		part.cap_voltage = clampf(float(row.get("cap_voltage",0)),-48,48)
		part.program = str(row.get("program","a")).left(256)
		part.load_feedback = bool(row.get("load_feedback",false))
		part.mechanical_efficiency = clampf(float(row.get("efficiency",1)),0.1,1)
		if part.kind in ["gear","sprocket"]:
			part.rebuild_gear(part.teeth,float(row.get("tooth_pitch",0.04)),float(row.get("gear_thickness",0.25)),float(row.get("tooth_depth",0.115)))
		part.worm_starts = clampi(int(row.get("worm_starts",1)),1,4)
		part.linear_travel = clampf(float(row.get("linear_travel",0.8)),0.05,3)
		part.crank_radius = clampf(float(row.get("crank_radius",0.25)),0.05,0.4)
		part.damping = clampf(float(row.get("damping",12)),0,100)
		part.spring_rate = clampf(float(row.get("spring_rate",part.spring_rate)),0,2000 if part.kind=="strut" else 500)
		part.suspension_travel = clampf(float(row.get("suspension_travel",0.25)),0.05,0.8)
		part.suspension_force = clampf(float(row.get("suspension_force",250)),10,2000)
		part.sun_teeth = clampi(int(row.get("sun_teeth",12)),8,48)
		part.ring_teeth = clampi(int(row.get("ring_teeth",36)),part.sun_teeth+8,120)
		part.diff_bias = clampf(float(row.get("diff_bias",0)),-1,1)
		part.servo_range = clampf(float(row.get("servo_range",90)),5,170)
		part.servo_torque = clampf(float(row.get("servo_torque",30)),1,150)
		part.finish_color = str(row.get("finish_color",""))
		part.surface_friction = clampf(float(row.get("friction",0.8)),0,1)
		part.surface_bounce = clampf(float(row.get("bounce",0)),0,1)
		part.surface_roughness = clampf(float(row.get("roughness",-1)),-1,1)
		part.surface_metallic = clampf(float(row.get("metallic",-1)),-1,1)
		part.apply_surface()
		part.pressure_limit = clampf(float(row.get("pressure_limit",part.pressure_limit)),10,2000)
		part.flow_limit = clampf(float(row.get("flow_limit",part.flow_limit)),0.01,2)
		part.fluid_capacity = clampf(float(row.get("fluid_capacity",2)),0.1,20)
		part.fluid_volume = clampf(float(row.get("fluid_volume",part.fluid_volume)),0,part.fluid_capacity)
		if part.kind in ["valve","gauge"]:
			part.fluid_medium = "air" if row.get("fluid_medium","oil")=="air" else "oil"
		part.stroke = clampf(float(row.get("stroke",0.7)),0.05,2)
		part.piston_area = clampf(float(row.get("piston_area",0.001)),0.0001,0.01)
		part.extension = clampf(float(row.get("extension",0)),0,part.stroke)
		part.duty = clampf(float(row.get("duty",0.5)),0,1)
		part.count_limit = clampi(int(row.get("count_limit",10)),1,1000)
		if part.kind=="air_tank":
			part.pressure = part.pressure_limit*part.fluid_volume/part.fluid_capacity
		part.camera_fov = clampf(float(row.get("camera_fov",65)),35,110)
		part.camera_tilt = clampf(float(row.get("camera_tilt",0)),-80,80)
		part.animate(0)
		part.enabled = bool(row.get("enabled",true))
		part.capacity = clampf(float(row.get("capacity",24000)),1,1000000)
		part.charge = clampf(float(row.get("charge",part.capacity)),0,part.capacity)
		part.voltage = clampf(float(row.get("voltage",12)),1,48)
		part.thrust = clampf(float(row.get("thrust",30)),0,250)
		part.apply_scale(float(row.get("scale",1.0)))
		var dims = row.get("dimensions",[])
		if dims is Array and dims.size()==3:
			part.apply_dimensions(Vector3(float(dims[0]),float(dims[1]),float(dims[2])))
		part.mass = clampf(float(row.get("mass",part.mass)),0.1,1000)
		part.target_rpm = clampf(float(row.get("rpm",120)),-600,600)
		part.logic_mode = clampi(int(row.get("logic",0)),0,3)
		part.period = clampf(float(row.get("period",2)),0.1,60)
		part.resistance = clampf(float(row.get("resistance",4)),0.1,1000)
		part.current_limit = clampf(float(row.get("current_limit",5)),0.1,100)
		part.gravity_scale = world_gravity/9.8
	# The entire graph was validated before clearing the old world.
	# Reconstruct exact saved connections without re-applying creation distance limits.
	for edge in data.links:
		var a := int(edge.a)
		var b := int(edge.b)
		var restored := {"a":a,"b":b,"kind":str(edge.kind),"length":clampf(float(edge.get("length",1)),-100 if edge.kind=="linear_drive" else 0.25,100)}
		if edge.kind in JointSettings.KINDS and edge.has("joint"):
			restored.joint = JointSettings.sanitize(edge.joint,edge.kind)
		if edge.kind=="physical_rope" and edge.has("rope"):
			restored.rope = PhysicalRope.sanitize(edge.rope,parts[a].global_position.distance_to(parts[b].global_position))
		if edge.kind=="winch_cable":
			restored.route_pending = bool(edge.get("route_pending",false))
			restored.segmented = bool(edge.get("segmented",false))
			restored.cable = VariableCable.sanitize(edge.get("cable",{}))
		network.links.append(restored)
	update_terrain_collisions()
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
		rotate_group(axis,PI/4.0)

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
	copy.apply_dimensions(source.dimensions)
	copy.worm_starts = source.worm_starts
	copy.linear_travel = source.linear_travel
	copy.crank_radius = source.crank_radius
	copy.damping = source.damping
	copy.spring_rate = source.spring_rate
	copy.suspension_travel = source.suspension_travel
	copy.suspension_force = source.suspension_force
	copy.mass = source.mass
	copy.thrust = source.thrust
	copy.part_name = source.part_name
	copy.control_min = source.control_min
	copy.control_max = source.control_max
	copy.control_rest = source.control_rest
	copy.control_return = source.control_return
	copy.control_invert = source.control_invert
	copy.set_control(source.control_value)
	copy.threshold = source.threshold
	copy.gain = source.gain
	copy.bias = source.bias
	copy.gear_ratio = source.gear_ratio
	copy.motor_torque = source.motor_torque
	copy.durability = source.durability
	copy.drill_radius = source.drill_radius
	copy.drill_rate = source.drill_rate
	copy.pump_rate = source.pump_rate
	copy.pump_head = source.pump_head
	copy.drum_radius = source.drum_radius
	copy.cable_min = source.cable_min
	copy.cable_max = source.cable_max
	copy.cable_strength = source.cable_strength
	copy.cable_brake = source.cable_brake
	copy.grip_reach = source.grip_reach
	copy.grip_force = source.grip_force
	copy.cargo_limit = source.cargo_limit
	copy.health = source.health
	copy.internal_resistance = source.internal_resistance
	copy.capacitance = source.capacitance
	copy.cap_voltage = source.cap_voltage
	copy.program = source.program
	copy.load_feedback = source.load_feedback
	copy.mechanical_efficiency = source.mechanical_efficiency
	if source.kind in ["gear","sprocket"]:
		copy.rebuild_gear(source.teeth,source.tooth_pitch,source.gear_thickness,source.tooth_depth)
	copy.sun_teeth = source.sun_teeth
	copy.ring_teeth = source.ring_teeth
	copy.diff_bias = source.diff_bias
	copy.servo_range = source.servo_range
	copy.servo_torque = source.servo_torque
	copy.finish_color = source.finish_color
	copy.surface_friction = source.surface_friction
	copy.surface_bounce = source.surface_bounce
	copy.surface_roughness = source.surface_roughness
	copy.surface_metallic = source.surface_metallic
	copy.apply_surface()
	copy.enabled = source.enabled
	copy.capacity = source.capacity
	copy.charge = source.charge
	copy.voltage = source.voltage
	copy.logic_mode = source.logic_mode
	copy.period = source.period
	copy.resistance = source.resistance
	copy.current_limit = source.current_limit
	copy.pressure_limit = source.pressure_limit
	copy.flow_limit = source.flow_limit
	copy.fluid_capacity = source.fluid_capacity
	copy.fluid_volume = source.fluid_volume
	copy.fluid_medium = source.fluid_medium
	copy.stroke = source.stroke
	copy.piston_area = source.piston_area
	copy.duty = source.duty
	copy.count_limit = source.count_limit
	copy.camera_fov = source.camera_fov
	copy.camera_tilt = source.camera_tilt
	copy.animate(0)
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
	variable_cables.clear(self,network)
	physical_ropes.clear(self)
	joint_stress.clear()
	servo_joints.clear()
	for joint in joints:
		if is_instance_valid(joint):
			remove_child(joint)
			joint.queue_free()
	joints.clear()

func build_joints() -> void:
	clear_joints()
	joint_break_count = 0
	for edge in network.links:
		if edge.kind=="suspension":
			joints.append(Suspension.create_joint(self,parts[edge.a],parts[edge.b],edge))
			continue
		if not edge.kind in ["weld","hinge","pin","slider","servo_joint"]:
			continue
		var a = parts[edge.a]
		var b = parts[edge.b]
		var joint: Joint3D
		match edge.kind:
			"weld":
				var locked := Generic6DOFJoint3D.new()
				joint = locked
			"hinge","servo_joint":
				joint = HingeJoint3D.new()
			"slider":
				joint = SliderJoint3D.new()
			_:
				joint = PinJoint3D.new()
		add_child(joint)
		var joint_options := JointSettings.sanitize(edge.get("joint",{}),edge.kind)
		joint.global_transform = JointSettings.transform(a,b,edge.kind,joint_options)
		if edge.kind=="servo_joint":
			var axis: Vector3 = a.global_basis.y.normalized()
			var x: Vector3 = a.global_basis.x.normalized()
			joint.global_transform = Transform3D(Basis(x,axis.cross(x).normalized(),axis),a.global_position+axis*0.49*a.scale_factor)
			servo_joints.append({"a":a.uid,"b":b.uid,"reference":b.global_basis.inverse()*x})
		joint.node_a = joint.get_path_to(a)
		joint.node_b = joint.get_path_to(b)
		joint.exclude_nodes_from_collision = true
		if edge.kind in JointSettings.KINDS and edge.has("joint"):
			JointSettings.configure(joint,joint_options)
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
		if joint_options.breakable and edge.kind in JointSettings.KINDS:
			joint_stress.append({"joint":joint,"edge":edge,"a":a.uid,"b":b.uid,
				"anchor_a":a.to_local(joint.global_position),"anchor_b":b.to_local(joint.global_position),
				"axis_a":a.global_basis.inverse()*joint.global_basis.x,
				"impulse":joint_options.break_impulse,"distance":joint_options.break_distance,"ticks":0})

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
	library_preview = Label.new()
	library_preview.custom_minimum_size.x = 320
	library_preview.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	content.add_child(library_preview)
	library_list.item_selected.connect(func(_index): refresh_library_preview())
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
	if running:
		message("Pause antes de salvar ou abrir uma oficina.")
		return
	library_mode = mode
	if mode == "assembly_save" and selected == null:
		message("Selecione uma peça da montagem.")
		return
	save_directory = "user://montagens" if mode.begins_with("assembly") else "user://engenhocas"
	DirAccess.make_dir_recursive_absolute(save_directory)
	library_list.clear()
	var dir := DirAccess.open(save_directory)
	if dir != null:
		var names := Array(dir.get_files())
		names.sort_custom(func(a,b): return str(a).naturalnocasecmp_to(str(b))<0)
		for file in names:
			if file.ends_with(".json"):
				library_list.add_item(file.trim_suffix(".json"))
	library_preview.visible = mode.ends_with("load")
	library_dialog.title = "Montagens" if mode.begins_with("assembly") else "Oficinas"
	library_name.visible = mode.ends_with("save")
	library_list.visible = mode.ends_with("load")
	library_dialog.get_ok_button().text = "Salvar" if mode.ends_with("save") else "Abrir"
	if mode.ends_with("load"):
		refresh_library_preview()
	else:
		library_dialog.get_ok_button().disabled = false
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
	var name_edit := LineEdit.new()
	name_edit.placeholder_text = "Nome personalizado"
	name_edit.text = part.part_name
	name_edit.max_length = 40
	name_edit.text_changed.connect(func(v): part.part_name = v; refresh_ui())
	property_box.add_child(name_edit)
	property_number("Canal (0 = local/automático)",0,ControlPanel.COUNT,part.channel,1,func(v): part.channel = int(v))
	property_number("RPM alvo",-600,600,part.target_rpm,1,func(v): part.target_rpm = v)
	property_number("Força (N)",0,250,part.thrust,1,func(v): part.thrust = v)
	if not running:
		if part.kind in ["gear","sprocket"]:
			property_number("Dentes",8,64,part.teeth,1,func(v): part.rebuild_gear(int(v),part.tooth_pitch,part.gear_thickness,part.tooth_depth))
			property_number("Raio por dente (m)",0.02,0.08,part.tooth_pitch,0.005,func(v): part.rebuild_gear(part.teeth,v,part.gear_thickness,part.tooth_depth))
			property_number("Espessura (m)",0.1,0.7,part.gear_thickness,0.01,func(v): part.rebuild_gear(part.teeth,part.tooth_pitch,v,part.tooth_depth))
			property_number("Profundidade do dente (m)",0.04,0.2,part.tooth_depth,0.01,func(v): part.rebuild_gear(part.teeth,part.tooth_pitch,part.gear_thickness,v))
		if part.kind in ["block","beam","plate","weight"]:
			property_number("Dimensão X (×)",0.5,3,part.dimensions.x,0.05,func(v): part.apply_dimensions(Vector3(v,part.dimensions.y,part.dimensions.z)))
			property_number("Dimensão Y (×)",0.5,3,part.dimensions.y,0.05,func(v): part.apply_dimensions(Vector3(part.dimensions.x,v,part.dimensions.z)))
			property_number("Dimensão Z (×)",0.5,3,part.dimensions.z,0.05,func(v): part.apply_dimensions(Vector3(part.dimensions.x,part.dimensions.y,v)))
		else:
			property_number("Escala",0.5,3,part.scale_factor,0.1,func(v): part.apply_scale(v))
		property_number("Massa (kg)",0.1,1000,part.mass,0.1,func(v): part.mass = v)
		property_number("Resistência a impactos",10,1000,part.durability,10,func(v): part.durability = v; part.health = v)
		property_number("Atrito",0,1,part.surface_friction,0.05,func(v): part.surface_friction = v; part.apply_surface())
		property_number("Elasticidade",0,1,part.surface_bounce,0.05,func(v): part.surface_bounce = v; part.apply_surface())
		property_number("Rugosidade visual",0,1,0.8 if part.surface_roughness<0 else part.surface_roughness,0.05,func(v): part.surface_roughness = v; part.apply_surface())
		property_number("Metálico visual",0,1,maxf(0,part.surface_metallic),0.05,func(v): part.surface_metallic = v; part.apply_surface())
		var color_picker := ColorPickerButton.new()
		color_picker.color = Color.html(part.finish_color) if Color.html_is_valid(part.finish_color) else Catalog.ITEMS[part.kind].color
		color_picker.custom_minimum_size = Vector2(180,40)
		color_picker.color_changed.connect(func(v): part.finish_color = v.to_html(false); part.apply_surface())
		property_box.add_child(color_picker)
		if part.kind == "battery":
			property_number("Capacidade (J)",100,1000000,part.capacity,100,func(v): part.capacity = v; part.charge = minf(part.charge,v))
			property_number("Carga (J)",0,part.capacity,part.charge,100,func(v): part.charge = v)
			property_number("Tensão (V)",1,48,part.voltage,1,func(v): part.voltage = v)
	if part.kind=="water_pump":
		property_number("Vazão nominal (m³/s)",0.01,2,part.pump_rate,0.01,func(v): part.pump_rate = v)
		property_number("Altura manométrica máxima (m)",0.5,25,part.pump_head,0.5,func(v): part.pump_head = v)
	if part.kind=="winch":
		property_number("Raio do tambor (m)",0.05,0.5,part.drum_radius,0.01,func(v): part.drum_radius = v)
		property_number("Comprimento mínimo (m)",0.25,10,part.cable_min,0.25,func(v): part.cable_min = minf(v,part.cable_max))
		property_number("Comprimento máximo (m)",0.5,50,part.cable_max,0.5,func(v): part.cable_max = maxf(v,part.cable_min))
		property_number("Tensão máxima (N)",10,1000,part.cable_strength,10,func(v): part.cable_strength = v)
		property_toggle("Freio de retenção",part.cable_brake,func(v): part.cable_brake = v)
	if part.kind=="gripper":
		property_number("Alcance da garra (m)",0.3,2,part.grip_reach,0.05,func(v): part.grip_reach = v)
		property_number("Força de retenção (N)",10,500,part.grip_force,5,func(v): part.grip_force = v)
		property_number("Carga máxima (kg)",1,30,part.cargo_limit,1,func(v): part.cargo_limit = v)
	if part.kind=="drill":
		property_number("Raio de escavação (m)",2,5,part.drill_radius,0.25,func(v): part.drill_radius = v)
		property_number("Taxa de escavação (m/s)",0.1,2,part.drill_rate,0.1,func(v): part.drill_rate = v)
	if part.kind=="motor":
		property_number("Torque máximo (Nm)",1,250,part.motor_torque,1,func(v): part.motor_torque = v)
		property_toggle("Reduzir RPM sob carga (experimental)",part.load_feedback,func(v): part.load_feedback = v)
	if part.kind in ["battery","generator"]:
		property_number("Resistência interna (Ω)",0.02,20,part.internal_resistance,0.02,func(v): part.internal_resistance = v)
	if part.kind=="capacitor":
		property_number("Capacitância (F)",0.001,10,part.capacitance,0.01,func(v): part.capacitance = v)
		if not running:
			property_number("Tensão inicial (V)",-48,48,part.cap_voltage,0.1,func(v): part.cap_voltage = v)
	if part.kind=="transistor":
		property_number("Resistência ligado (Ω)",0.02,20,part.resistance,0.02,func(v): part.resistance = v)
		property_number("Limiar de comando",-1,1,part.threshold,0.05,func(v): part.threshold = v)
	if part.kind=="controller":
		var program_edit := TextEdit.new()
		program_edit.custom_minimum_size = Vector2(300,100)
		program_edit.text = part.program
		program_edit.text_changed.connect(func(): part.program = program_edit.text.left(256))
		property_box.add_child(program_edit)
		var help := Label.new()
		help.text = "Entradas a b c d (ordem dos cabos), tempo t.\nExemplo: a 0.5 > b *\nOperadores: + - * / min max > < and or\nsin cos abs neg not clamp"
		help.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
		property_box.add_child(help)
		var result := Label.new()
		result.text = part.program_error
		property_box.add_child(result)
		button(property_box,"Validar programa",func():
			var check_result = preload("res://src/controller.gd").evaluate(part.program,[0.0,0.0,0.0,0.0],0.0)
			result.text = "Programa válido." if check_result.error.is_empty() else check_result.error)
	if Catalog.rotor(part.kind) and part.kind!="motor":
		property_number("Eficiência mecânica",0.1,1,part.mechanical_efficiency,0.05,func(v): part.mechanical_efficiency = v)
	if part.kind == "logic":
		property_number("0 E / 1 OU / 2 NÃO / 3 XOR",0,3,part.logic_mode,1,func(v): part.logic_mode = int(v))
	if part.kind in ["timer","pwm","filter"]:
		property_number("Período / constante (s)",0.05,60,part.period,0.05,func(v): part.period = v)
	if part.kind == "pwm":
		property_number("Ciclo ativo",0,1,part.duty,0.01,func(v): part.duty = v)
	if part.kind == "counter":
		property_number("Contagem máxima",1,1000,part.count_limit,1,func(v): part.count_limit = int(v))
		button(property_box,"Zerar contagem",func(): part.pulse_count = 0)
	if part.kind in ["pump","compressor","air_tank"]:
		property_number("Pressão máxima (kPa)",10,2000,part.pressure_limit,10,func(v): part.pressure_limit = v)
	if part.kind in ["pump","compressor","reservoir","air_tank","valve"]:
		property_number("Vazão máxima (L/s)",0.01,2,part.flow_limit,0.01,func(v): part.flow_limit = v)
	if part.kind in ["reservoir","air_tank"] and not running:
		property_number("Capacidade (L)",0.1,20,part.fluid_capacity,0.1,func(v): part.fluid_capacity = v; part.fluid_volume = minf(part.fluid_volume,v))
		property_number("Volume equivalente (L)",0,part.fluid_capacity,part.fluid_volume,0.1,func(v): part.fluid_volume = v)
	if part.kind in ["valve","gauge"] and not running:
		property_toggle("Ar (desligado = óleo)",part.fluid_medium=="air",func(v):
			network.remove(part.uid)
			part.fluid_medium = "air" if v else "oil"
			message("Conexões removidas para alterar o fluido."))
	if part.kind in ["hydraulic","pneumatic"]:
		property_number("Curso (m)",0.05,2,part.stroke,0.05,func(v): part.stroke = v)
		property_number("Área (cm²)",1,100,part.piston_area*10000,1,func(v): part.piston_area = v/10000)
	if part.kind in ["resistor","motor","servo","lamp","thruster","piston"]:
		property_number("Resistência (Ω)",0.1,1000,part.resistance,0.1,func(v): part.resistance = v)
	if part.kind == "fuse":
		property_number("Limite (A)",0.1,100,part.current_limit,0.1,func(v): part.current_limit = v)
	if Catalog.manual_control(part.kind):
		property_number("Mínimo",-1,1,part.control_min,0.05,func(v): part.control_min = minf(v,part.control_max); part.set_control(part.control_value))
		property_number("Máximo",-1,1,part.control_max,0.05,func(v): part.control_max = maxf(v,part.control_min); part.set_control(part.control_value))
		property_number("Repouso",-1,1,part.control_rest,0.05,func(v): part.control_rest = clampf(v,part.control_min,part.control_max))
		property_number("Valor",-1,1,part.control_value,0.01,func(v): part.set_control(v))
		property_toggle("Retorno ao repouso",part.control_return,func(v): part.control_return = v)
		property_toggle("Inverter sinal",part.control_invert,func(v): part.control_invert = v)
	if part.kind == "comparator":
		property_number("Limiar",-1,1,part.threshold,0.01,func(v): part.threshold = v)
	if part.kind == "signal_math":
		property_number("Ganho",-20,20,part.gain,0.1,func(v): part.gain = v)
		property_number("Deslocamento",-1,1,part.bias,0.01,func(v): part.bias = v)
	if part.kind == "speed_sensor":
		property_number("Velocidade a 100% (m/s)",0.1,20,part.gain,0.1,func(v): part.gain = v)
	if part.kind=="worm":
		property_number("Entradas da rosca",1,4,part.worm_starts,1,func(v): part.worm_starts = int(v))
	if part.kind=="rack":
		property_number("Curso por lado (m)",0.05,3,part.linear_travel,0.05,func(v): part.linear_travel = v)
	if part.kind=="crank":
		property_number("Raio excêntrico (m)",0.05,0.4,part.crank_radius,0.01,func(v): part.crank_radius = v)
	if part.kind in Catalog.EXTRA_SENSORS:
		property_number("Leitura a 100% ("+Catalog.sensor_unit(part.kind)+")",0.1,1000,part.gain,0.1,func(v): part.gain = v)
	if part.kind=="strut":
		property_number("Rigidez (N/m)",0,2000,part.spring_rate,10,func(v): part.spring_rate = v)
		property_number("Amortecimento (N·s/m)",0,100,part.damping,1,func(v): part.damping = v)
		property_number("Força máxima (N)",10,2000,part.suspension_force,10,func(v): part.suspension_force = v)
		if not running:
			property_number("Curso por lado (m)",0.05,0.8,part.suspension_travel,0.05,func(v): part.suspension_travel = v)
	if part.kind=="damper":
		property_number("Rigidez (N/m)",0,500,part.spring_rate,5,func(v): part.spring_rate = v)
		property_number("Amortecimento",0,100,part.damping,1,func(v): part.damping = v)
	if part.kind == "planetary":
		property_number("Dentes do sol",8,48,part.sun_teeth,1,func(v): part.sun_teeth = int(v); part.ring_teeth = maxi(part.ring_teeth,part.sun_teeth+8))
		property_number("Dentes da coroa",16,120,part.ring_teeth,1,func(v): part.ring_teeth = maxi(int(v),part.sun_teeth+8))
	if part.kind == "differential":
		property_number("Viés esquerda/direita",-1,1,part.diff_bias,0.05,func(v): part.diff_bias = v)
	if part.kind == "servo":
		property_number("Ângulo máximo (°)",5,170,part.servo_range,1,func(v): part.servo_range = v)
		property_number("Torque máximo (N·m)",1,150,part.servo_torque,1,func(v): part.servo_torque = v)
	if part.kind == "gearbox":
		property_number("Relação saída/entrada",-4,4,part.gear_ratio,0.05,func(v): part.gear_ratio = v)
	if part.kind == "camera":
		property_number("Campo de visão",35,110,part.camera_fov,1,func(v): part.camera_fov = v; part.animate(0))
		property_number("Inclinação da lente",-80,80,part.camera_tilt,1,func(v): part.camera_tilt = v; part.animate(0))
	var check := CheckButton.new()
	check.text = "Ativado"
	check.button_pressed = part.enabled
	check.toggled.connect(func(v): part.enabled = v)
	property_box.add_child(check)
	property_dialog.popup_centered()

func checkpoint() -> void:
	if running:
		return
	recovery_dirty = true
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
	var ids := selection_ids.duplicate() if multi_mode else network.connected_ids([selected.uid])
	var rows := []
	var edges := []
	for id in ids:
		rows.append(parts[id].serialize())
	for edge in network.links:
		if ids.has(edge.a) and ids.has(edge.b):
			edges.append(edge.duplicate(true))
	return {"version":1,"parts":rows,"links":edges,"panel":ControlPanel.reset_transient(panel_config),"touch_layout":touch_layout.duplicate(true),"touch_enabled":touch_panel_enabled}

func save_assembly(path: String) -> void:
	var data := assembly_data()
	if data.is_empty():
		return
	if not PortableSave.write_new(path,JSON.stringify(data)):
		message("Falha ao salvar montagem; arquivo existente ou erro de escrita.")
		return
	message("Montagem conectada salva.")

func insert_assembly(path: String) -> void:
	if running:
		message("Pause para inserir uma montagem.")
		return
	var result := PortableSave.read_text(path)
	if not result.error.is_empty():
		message(result.error)
		return
	insert_assembly_data(JSON.parse_string(result.text))

func insert_assembly_data(data) -> void:
	if running:
		return
	var error := PortableSave.validate(data)
	if not error.is_empty():
		message(error)
		return
	if parts.size()+data.parts.size() > MAX_PARTS or data.parts.is_empty():
		message("Limite de peças ou montagem vazia.")
		return
	var before := world_data()
	var merged := before.duplicate(true)
	if parts.is_empty():
		merged.panel = ControlPanel.sanitize(data.get("panel",[]))
		merged.touch_layout = TouchControls.sanitize(data.get("touch_layout",[]))
		merged.touch_enabled = bool(data.get("touch_enabled",false))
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
	var merged_error := PortableSave.validate(merged)
	if not merged_error.is_empty():
		message(merged_error)
		return
	checkpoint()
	restore_world(merged)
	select_ids(id_map.values(),int(id_map.values()[0]))
	message("Montagem adicionada e selecionada.")

func open_environment() -> void:
	for node in property_box.get_children():
		property_box.remove_child(node)
		node.queue_free()
	property_dialog.title = "Ambiente"
	checkpoint()
	var terrain_picker := OptionButton.new()
	for title in TestTerrain.NAMES:
		terrain_picker.add_item(title)
	terrain_picker.select(terrain_mode)
	terrain_picker.item_selected.connect(func(v):
		if not running:
			set_terrain(v)
			recovery_dirty = true)
	terrain_picker.disabled = running
	property_box.add_child(terrain_picker)
	property_toggle("Destruição por impacto",destruction_enabled,set_destruction)
	property_toggle("Gerar fragmentos ao minerar",mining_drop,func(v): mining_drop = v; recovery_dirty = true)
	property_toggle("Inundação dinâmica (experimental)",dynamic_water,set_dynamic_water)
	property_toggle("Água na mina e caverna (requer inundação dinâmica)",underground_water,set_underground_water)
	property_toggle("Chuva acumula água (experimental)",rain_accumulation,func(v): rain_accumulation = v; recovery_dirty = true)
	property_number("Chuva acelerada (mm/min)",0,120,rainfall_mm_min,1,func(v): rainfall_mm_min = v; recovery_dirty = true)
	property_toggle("Desmoronamento de rocha sem suporte (experimental)",geological_stability,func(v): geological_stability = v; recovery_dirty = true)
	button(property_box,"Locais do vale",open_landmarks)
	if terrain_mode==4 and not wide_valley and not running:
		button(property_box,"Expandir vale para 384 × 384 m",expand_valley)
	button(property_box,"Regerar vegetação e rochas",regenerate_valley)
	property_number("Gravidade (m/s²)",0,30,world_gravity,0.1,func(v):
		world_gravity = v
		for part in parts.values():
			part.gravity_scale = v/9.8)
	property_number("Vento X",-20,20,wind.x,0.5,func(v): wind.x = v)
	property_number("Vento Z",-20,20,wind.z,0.5,func(v): wind.z = v)
	var check := CheckButton.new()
	check.text = "Água da oficina (vale possui rio próprio)"
	check.button_pressed = water_enabled
	check.toggled.connect(func(v): water_enabled = v)
	property_box.add_child(check)
	property_dialog.popup_centered()

func filter_catalog() -> void:
	var group := group_picker.get_item_text(group_picker.selected)
	for key in active_buttons:
		var query := catalog_search.text.strip_edges().to_lower()
		var group_items: Array = favorite_keys if group=="Favoritos" else (recent_keys if group=="Recentes" else Catalog.GROUPS.get(group,[]))
		active_buttons[key].visible = key in group_items if query.is_empty() else str(Catalog.ITEMS[key].name).to_lower().contains(query)

func property_toggle(label: String, value: bool, callback: Callable) -> void:
	var toggle := CheckButton.new()
	toggle.text = label
	toggle.button_pressed = value
	toggle.toggled.connect(callback)
	property_box.add_child(toggle)

func setup_control_dialogs(root: Control) -> void:
	panel_dialog = AcceptDialog.new()
	panel_dialog.title = "Configurar painel"
	panel_dialog.min_size = Vector2i(360,360)
	root.add_child(panel_dialog)
	var container := VBoxContainer.new()
	panel_dialog.add_child(container)
	panel_channel = OptionButton.new()
	for i in ControlPanel.COUNT:
		panel_channel.add_item("Canal %d" % (i+1))
	container.add_child(panel_channel)
	panel_fields = VBoxContainer.new()
	container.add_child(panel_fields)
	panel_channel.item_selected.connect(edit_panel_channel)
	panel_dialog.confirmed.connect(rebuild_panel)
	manual_dialog = AcceptDialog.new()
	manual_dialog.title = "Controle local"
	manual_dialog.min_size = Vector2i(320,150)
	root.add_child(manual_dialog)
	manual_fields = VBoxContainer.new()
	manual_dialog.add_child(manual_fields)
	manual_dialog.visibility_changed.connect(func():
		if not manual_dialog.visible and is_instance_valid(held_part):
			if held_part.control_return or held_part.kind == "button":
				held_part.set_control(held_part.control_rest)
			held_part = null)

func channel_value(i: int, value: float) -> void:
	var config: Dictionary = panel_config[i]
	config.value = clampf(value,float(config.min),float(config.max))
	channels[i] = ControlPanel.output(config,config.value)

func rebuild_panel() -> void:
	if live_row == null:
		return
	for child in live_row.get_children():
		live_row.remove_child(child)
		child.queue_free()
	panel_widgets.clear()
	for i in ControlPanel.COUNT:
		var row: Dictionary = panel_config[i]
		var column := VBoxContainer.new()
		column.custom_minimum_size.x = 124
		live_row.add_child(column)
		var caption := Label.new()
		caption.text = row.name if not str(row.name).is_empty() else "Canal %d" % (i+1)
		caption.text_overrun_behavior = TextServer.OVERRUN_TRIM_ELLIPSIS
		column.add_child(caption)
		channel_value(i,float(row.value))
		if int(row.mode) in [3,4]:
			var key := Button.new()
			key.text = "Pressionar" if int(row.mode)==3 else "Alternar"
			key.custom_minimum_size = Vector2(112,40)
			column.add_child(key)
			if int(row.mode)==3:
				key.button_down.connect(func(): channel_value(i,float(row.max)))
				key.button_up.connect(func(): channel_value(i,float(row.rest)))
			else:
				key.toggle_mode = true
				key.button_pressed = is_equal_approx(float(row.value),float(row.max))
				key.toggled.connect(func(v): channel_value(i,float(row.max) if v else float(row.min)))
			panel_widgets.append(key)
		else:
			var slider := HSlider.new()
			slider.min_value = float(row.min)
			slider.max_value = float(row.max)
			slider.step = 0.01
			slider.value = float(row.value)
			slider.custom_minimum_size = Vector2(124,40)
			column.add_child(slider)
			slider.value_changed.connect(func(v): channel_value(i,v))
			if int(row.mode)==1:
				slider.drag_ended.connect(func(_changed): slider.value = float(row.rest))
			panel_widgets.append(slider)
	button(live_row,"Configurar painel",open_panel_settings)
	button(live_row,"Ligar/desligar",live_switch)
	button(live_row,"Ajustes",open_properties)
	button(live_row,"Controle local",open_manual_control)
	touch_panel.configure(panel_config,touch_layout)

func open_panel_settings() -> void:
	edit_panel_channel(panel_channel.selected)
	panel_dialog.popup_centered()

func edit_panel_channel(index: int) -> void:
	panel_edit_index = index
	for child in panel_fields.get_children():
		panel_fields.remove_child(child)
		child.queue_free()
	var row: Dictionary = panel_config[index]
	panel_name = LineEdit.new()
	panel_name.text = row.name
	panel_name.max_length = 24
	panel_name.text_changed.connect(func(v): row.name = v)
	panel_fields.add_child(panel_name)
	var mode := OptionButton.new()
	for title in ControlPanel.MODES:
		mode.add_item(title)
	mode.select(int(row.mode))
	mode.item_selected.connect(func(v):
		row.mode = v
		if v == 2 or v == 3 or v == 4:
			row.min = 0.0
			row.max = 1.0
			row.rest = 0.0
			row.value = 0.0
		edit_panel_channel(index))
	panel_fields.add_child(mode)
	panel_number("Mínimo",row.min,func(v): row.min = minf(v,float(row.max)); row.rest = clampf(float(row.rest),float(row.min),float(row.max)))
	panel_number("Máximo",row.max,func(v): row.max = maxf(v,float(row.min)); row.rest = clampf(float(row.rest),float(row.min),float(row.max)))
	panel_number("Repouso",row.rest,func(v): row.rest = clampf(v,float(row.min),float(row.max)))
	var invert := CheckButton.new()
	invert.text = "Inverter saída"
	invert.button_pressed = row.invert
	invert.toggled.connect(func(v): row.invert = v)
	panel_fields.add_child(invert)

func panel_number(label: String, value: float, callback: Callable) -> void:
	var line := HBoxContainer.new()
	panel_fields.add_child(line)
	var caption := Label.new()
	caption.text = label
	caption.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	line.add_child(caption)
	var number := SpinBox.new()
	number.min_value = -1
	number.max_value = 1
	number.step = 0.05
	number.value = value
	line.add_child(number)
	number.value_changed.connect(callback)

func open_manual_control() -> void:
	if selected == null or not Catalog.manual_control(selected.kind):
		message("Selecione uma alavanca, botão ou potenciômetro.")
		return
	if selected.channel > 0:
		message("Esta peça recebe comandos de um canal do painel.")
		return
	for child in manual_fields.get_children():
		manual_fields.remove_child(child)
		child.queue_free()
	var part = selected
	held_part = part
	manual_dialog.title = Catalog.ITEMS[part.kind].name if part.part_name.is_empty() else part.part_name
	if part.kind == "button":
		var key := button(manual_fields,"Pressionar",func(): pass)
		key.button_down.connect(func(): part.set_control(part.control_max))
		key.button_up.connect(func(): part.set_control(part.control_rest))
	else:
		var slider := HSlider.new()
		slider.min_value = part.control_min
		slider.max_value = part.control_max
		slider.step = 0.01
		slider.value = part.control_value
		slider.custom_minimum_size = Vector2(280,48)
		slider.value_changed.connect(func(v): part.set_control(v))
		if part.control_return:
			slider.drag_ended.connect(func(_changed): slider.value = part.control_rest)
		manual_fields.add_child(slider)
	manual_dialog.popup_centered()

func zoom_by(amount: float) -> void:
	if camera_mode==4:
		return
	if camera_mode == 1:
		free_position += camera.global_basis.z*amount
	elif camera_mode == 3:
		return
	else:
		distance = clampf(distance+amount,1.5,(220 if wide_valley else 140) if terrain_mode==4 else 60)
	update_camera()

func cycle_camera() -> void:
	if camera_mode == 0:
		set_camera_mode(1)
	elif camera_mode == 1 and selected != null:
		set_camera_mode(2)
	else:
		set_camera_mode(0)

func set_camera_mode(mode: int) -> void:
	if mode not in [1,4]:
		release_grab()
	if camera_mode==4 and mode!=4:
		dispose_explorer()
	if mode == 2 and selected == null:
		message("Selecione uma peça para seguir.")
		return
	if mode == 1 and camera_mode != 1:
		free_position = camera.global_position
	if mode == 2:
		follow_id = selected.uid
	if mode != 3:
		mounted_id = -1
		camera.make_current()
	camera_mode = mode
	camera_move = Vector3.ZERO
	update_camera()
	refresh_ui()

func focus_selected() -> void:
	if selected == null:
		return
	target = selected.global_position
	set_camera_mode(0)

func view_selected_camera() -> void:
	if selected == null or selected.kind != "camera":
		message("Selecione uma peça Câmera.")
		return
	mounted_id = selected.uid
	selected.camera_node.make_current()
	camera_mode = 3
	camera_move = Vector3.ZERO
	refresh_ui()
	message("Visão embarcada. Use Câmera: peça para voltar à oficina.")

func open_camera_settings() -> void:
	property_dialog.title = "Configurações da câmera"
	for node in property_box.get_children():
		property_box.remove_child(node)
		node.queue_free()
	property_number("Campo de visão",35,100,camera_fov,1,func(v): camera_fov = v; update_camera())
	property_number("Velocidade livre",0.5,20,camera_speed,0.5,func(v): camera_speed = v)
	property_number("Sensibilidade",0.2,3,camera_sensitivity,0.1,func(v): camera_sensitivity = v)
	property_toggle("Projeção ortográfica (órbita/seguir)",camera_orthographic,func(v): camera_orthographic = v; update_camera())
	button(property_box,"Órbita",set_camera_mode.bind(0))
	button(property_box,"Livre",set_camera_mode.bind(1))
	button(property_box,"Seguir peça",set_camera_mode.bind(2))
	property_dialog.popup_centered()

func overlay_channel(index: int,value: float) -> void:
	channel_value(index,value)
	if index < panel_widgets.size():
		var widget = panel_widgets[index]
		if widget is HSlider:
			widget.set_value_no_signal(value)
		elif widget is Button and widget.toggle_mode:
			widget.set_pressed_no_signal(is_equal_approx(value,float(panel_config[index].max)))

func toggle_touch_panel() -> void:
	touch_panel_enabled = not touch_panel_enabled
	touch_edit = false
	refresh_ui()
	message("Painel multitoque ativo durante a simulação." if touch_panel_enabled else "Painel em barra.")

func toggle_touch_edit() -> void:
	touch_edit = not touch_edit
	if touch_edit:
		touch_panel_enabled = true
	refresh_ui()
	message("Arraste os controles; selecione para redimensionar." if touch_edit else "Layout salvo junto ao mundo.")

func reset_touch_layout() -> void:
	touch_layout = TouchControls.defaults()
	touch_panel.configure(panel_config,touch_layout)

func _notification(what: int) -> void:
	if what == NOTIFICATION_APPLICATION_FOCUS_IN:
		app_focused = true
		adaptive_quality.reset_samples()
	if what == NOTIFICATION_APPLICATION_FOCUS_OUT:
		app_focused = false
		adaptive_quality.reset_samples()
	if what == NOTIFICATION_APPLICATION_FOCUS_OUT and is_instance_valid(touch_panel):
		touch_panel.release_all()
		camera_move = Vector3.ZERO
		camera_touches.clear()
		hide_ghost()
		end_gizmo()
		down = false
		if recovery_dirty and not running:
			write_recovery()

func fluid_demo() -> void:
	checkpoint()
	clear_world()
	var battery = spawn("battery",Vector3(-4,0.25,-2))
	var tank = spawn("reservoir",Vector3(-4,0.4,0))
	var pump = spawn("pump",Vector3(-2,0.3,0))
	var valve = spawn("valve",Vector3(0,0.2,0))
	var cylinder = spawn("hydraulic",Vector3(2,0.5,0))
	var load_part = spawn("block",Vector3(2,1.65,0))
	var gauge = spawn("gauge",Vector3(0,0.3,2))
	network.connect_parts(battery,pump,"wire")
	network.connect_parts(tank,pump,"hose")
	network.connect_parts(pump,valve,"hose")
	network.connect_parts(valve,cylinder,"hose")
	network.connect_parts(valve,gauge,"hose")
	network.connect_parts(cylinder,load_part,"fluid_actuator")
	valve.channel = 1
	valve.flow_limit = 0.2
	pump.flow_limit = 0.2
	cylinder.thrust = 120
	message("Exemplo: simule e mova o canal 1 para acionar o cilindro.")

func snap_on_face(point: Vector3,normal: Vector3,extent: float) -> Vector3:
	var snapped := point
	if snap_step>0:
		snapped = point.snapped(Vector3.ONE*snap_step)
		snapped -= normal*(snapped-point).dot(normal)
	return snapped+normal*(extent+0.002)

func open_snap_settings() -> void:
	property_dialog.title = "Encaixe e construção"
	for node in property_box.get_children():
		property_box.remove_child(node)
		node.queue_free()
	property_toggle("Colocar peças sobre superfícies",surface_place,func(v): surface_place = v)
	property_number("Passo da grade (m, 0 = livre)",0,1,snap_step,0.05,func(v): snap_step = v)
	property_dialog.popup_centered()

func update_servo_joints() -> void:
	for entry in servo_joints:
		if not parts.has(entry.a) or not parts.has(entry.b):
			continue
		var a = parts[entry.a]
		var b = parts[entry.b]
		var axis: Vector3 = a.global_basis.y.normalized()
		var origin: Vector3 = a.global_basis.x.normalized()
		var reference: Vector3 = b.global_basis*entry.reference
		reference = (reference-axis*reference.dot(axis)).normalized()
		if reference.length_squared()<0.01:
			continue
		var actual := origin.signed_angle_to(reference,axis)
		a.servo_measured = actual
		a.servo_angle = actual
		if a.power<=0 or not a.enabled:
			continue
		var relative: float = (b.angular_velocity-a.angular_velocity).dot(axis)
		var error := wrapf(float(a.servo_target)-actual,-PI,PI)
		var limit: float = a.servo_torque*clampf(a.power,0,1)
		var torque := clampf(error*24.0-relative*3.0,-limit,limit)
		if not b.freeze:
			b.apply_torque(axis*torque)
		if not a.freeze:
			a.apply_torque(-axis*torque)

func toggle_multi() -> void:
	if running:
		return
	multi_mode = not multi_mode
	tool = "select"
	link_start = null
	if not multi_mode:
		select_part(selected)
	refresh_ui()
	message("Toque nas peças para incluir ou remover." if multi_mode else "Seleção individual.")

func toggle_selected(part) -> void:
	if selection_ids.has(part.uid):
		selection_ids.erase(part.uid)
		part.highlight.visible = false
		if selected==part:
			selected = parts[selection_ids.keys().back()] if not selection_ids.is_empty() else null
	else:
		selection_ids[part.uid] = true
		part.highlight.visible = true
		selected = part
	refresh_ui()

func rotate_group(axis: Vector3,angle: float) -> void:
	if selected==null:
		return
	var pivot: Vector3 = selected.position
	var rotation_basis := Basis(axis,angle)
	for id in selection_ids:
		if parts.has(id):
			var part = parts[id]
			part.position = pivot+rotation_basis*(part.position-pivot)
			part.basis = rotation_basis*part.basis

func open_group_move() -> void:
	if running or selection_ids.is_empty() or selected==null:
		return
	property_dialog.title = "Transformar seleção"
	clear_property_box()
	var anchor: Vector3 = selected.position
	var extent: float = float(valley.half_extent) if is_instance_valid(valley) else 120.0
	extent = maxf(extent,maxf(absf(anchor.x),absf(anchor.z))+1)
	var y_min := minf(-12,anchor.y)
	var y_max := maxf(100,anchor.y)
	var help := Label.new()
	help.text = "%d peças • coordenadas da referência #%d. A posição relativa do conjunto será preservada." % [selection_ids.size(),selected.uid]
	help.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	property_box.add_child(help)
	property_number("Posição X",-extent,extent,anchor.x,0.05,func(v): move_selected(Vector3(v-selected.position.x,0,0)); update_terrain_collisions())
	property_number("Posição Y",y_min,y_max,anchor.y,0.05,func(v): move_selected(Vector3(0,v-selected.position.y,0)); update_terrain_collisions())
	property_number("Posição Z",-extent,extent,anchor.z,0.05,func(v): move_selected(Vector3(0,0,v-selected.position.z)); update_terrain_collisions())
	var angle := SpinBox.new()
	angle.min_value = -180
	angle.max_value = 180
	angle.step = 0.5
	angle.value = 15
	var row := HBoxContainer.new()
	property_box.add_child(row)
	var title := Label.new()
	title.text = "Ângulo relativo (°)"
	title.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	row.add_child(title)
	row.add_child(angle)
	for axis in [Vector3.RIGHT,Vector3.UP,Vector3.BACK]:
		var axis_name := "X" if axis==Vector3.RIGHT else ("Y" if axis==Vector3.UP else "Z")
		button(property_box,"Girar eixo "+axis_name,func(): checkpoint(); rotate_group(axis,deg_to_rad(angle.value)); update_terrain_collisions())
	button(property_box,"Encaixar referência na grade",snap_group)
	if selection_ids.size()>1:
		for axis in range(3):
			button(property_box,"Alinhar centros no eixo "+["X","Y","Z"][axis],confirm_align.bind(axis))
	property_dialog.popup_centered()

func duplicate_group() -> void:
	if running or selection_ids.is_empty() or parts.size()+selection_ids.size()>MAX_PARTS:
		return
	var state := world_data()
	var mapping := {}
	for id in selection_ids:
		var row: Dictionary = parts[id].serialize()
		var new_id := next_id+mapping.size()
		mapping[id] = new_id
		row.id = new_id
		row.p[0] += 2.0
		row.p[2] += 2.0
		state.parts.append(row)
	for edge in network.links:
		if mapping.has(edge.a) and mapping.has(edge.b):
			var copy: Dictionary = edge.duplicate(true)
			copy.a = mapping[edge.a]
			copy.b = mapping[edge.b]
			state.links.append(copy)
	var error := PortableSave.validate(state)
	if not error.is_empty():
		message(error)
		return
	checkpoint()
	restore_world(state)
	multi_mode = true
	for id in mapping.values():
		toggle_selected(parts[id])
	message("Conjunto duplicado com conexões internas.")

func write_recovery() -> void:
	if Recovery.write(world_data()):
		recovery_dirty = false

func open_recovery() -> void:
	if running:
		message("Pause antes de recuperar.")
		return
	if Recovery.newest().is_empty():
		message("Ainda não existe uma recuperação automática.")
		return
	recovery_confirm.popup_centered()

func restore_recovery() -> void:
	var data := Recovery.newest()
	if not data.is_empty():
		checkpoint()
		restore_world(data.world)

func handle_camera_touch(event: InputEvent) -> void:
	if camera_mode==3:
		return
	if event is InputEventScreenTouch:
		if event.pressed:
			camera_touches[event.index] = event.position
			if camera_touches.size()==1:
				if can_preview():
					update_ghost(event.position)
				camera_touch_origin = event.position
				camera_touch_dragged = false
				camera_pinch = false
			elif camera_touches.size()==2:
				hide_ghost()
				var points := camera_touches.values()
				camera_touch_distance = points[0].distance_to(points[1])
				camera_touch_center = (points[0]+points[1])*0.5
				camera_pinch = true
		elif camera_touches.has(event.index):
			camera_touches.erase(event.index)
			if camera_touches.is_empty():
				if not camera_pinch and can_preview() and ghost_valid:
					commit_ghost()
				elif not camera_pinch and not camera_touch_dragged:
					tap(event.position)
				hide_ghost()
				camera_pinch = false
	elif event is InputEventScreenDrag and camera_touches.has(event.index):
		var old: Vector2 = camera_touches[event.index]
		camera_touches[event.index] = event.position
		if camera_touches.size()==2:
			var points := camera_touches.values()
			var current: float = points[0].distance_to(points[1])
			var center: Vector2 = (points[0]+points[1])*0.5
			if current>1 and camera_touch_distance>1:
				zoom_by((camera_touch_distance-current)*0.018)
			if camera_mode==0:
				var shift: Vector2 = center-camera_touch_center
				target -= (camera.global_basis.x*shift.x-camera.global_basis.y*shift.y)*distance*0.002
				update_camera()
			camera_touch_distance = current
			camera_touch_center = center
			camera_pinch = true
		elif camera_touches.size()==1 and not camera_pinch:
			if can_preview():
				update_ghost(event.position)
				camera_touch_dragged = true
				return
			if event.position.distance_to(camera_touch_origin)>8:
				camera_touch_dragged = true
			if camera_touch_dragged:
				var change: Vector2 = event.position-old
				yaw -= change.x*0.008*camera_sensitivity
				pitch = clampf(pitch+change.y*0.008*camera_sensitivity,-1.45 if camera_mode in [1,4] else 0.15,1.45)
				update_camera()

func cycle_gizmo() -> void:
	gizmo_mode = (gizmo_mode+1)%3
	tool = "select"
	update_gizmo()
	message(["Gizmo oculto","Arraste X/Y/Z para mover","Arraste X/Y/Z para girar"][gizmo_mode])

func update_gizmo() -> void:
	if not is_instance_valid(gizmo):
		return
	var active: bool = gizmo_mode>0 and selected!=null and is_instance_valid(selected) and not running and not touch_edit and camera_mode!=3
	var pivot: Vector3 = selected.global_position if active else Vector3.ZERO
	gizmo.update_projection(camera,pivot,active,gizmo_mode==2)

func begin_gizmo(pos: Vector2,id: int) -> bool:
	if running or gizmo_mode==0 or selected==null or gizmo_touch!=-2:
		return false
	var axis: int = gizmo.pick(pos)
	if axis<0:
		return false
	checkpoint()
	gizmo.active_axis = axis
	gizmo_touch = id
	gizmo_last = pos
	gizmo_accum = 0.0
	gizmo_applied = 0.0
	gizmo_scale = gizmo.world_length
	gizmo.queue_redraw()
	return true

func drag_gizmo(pos: Vector2) -> void:
	var axis: int = gizmo.active_axis
	if axis<0:
		return
	var amount: float = gizmo.project_drag(axis,pos-gizmo_last)
	gizmo_last = pos
	gizmo_accum += amount if gizmo_mode==1 else amount/maxf(gizmo_scale,0.01)*PI
	var step := snap_step if gizmo_mode==1 else PI/12.0
	var desired := snappedf(gizmo_accum,step) if step>0 else gizmo_accum
	var delta := desired-gizmo_applied
	gizmo_applied = desired
	if absf(delta)<0.00001:
		return
	var direction: Vector3 = TransformGizmo.AXES[axis]
	if gizmo_mode==1:
		for id in selection_ids:
			if parts.has(id):
				parts[id].position += direction*delta
	else:
		rotate_group(direction,delta)

func end_gizmo() -> void:
	gizmo_touch = -2
	if is_instance_valid(gizmo):
		gizmo.active_axis = -1
		update_gizmo()

func handle_gizmo_input(event: InputEvent) -> bool:
	if event is InputEventScreenTouch:
		if event.pressed:
			return begin_gizmo(event.position,event.index)
		if gizmo_touch==event.index:
			end_gizmo()
			return true
	elif event is InputEventScreenDrag and gizmo_touch==event.index:
		drag_gizmo(event.position)
		return true
	elif event is InputEventMouseButton and event.device!=InputEvent.DEVICE_ID_EMULATION and event.button_index==MOUSE_BUTTON_LEFT:
		if event.pressed:
			return begin_gizmo(event.position,-1)
		if gizmo_touch==-1:
			end_gizmo()
			return true
	elif event is InputEventMouseMotion and gizmo_touch==-1:
		drag_gizmo(event.position)
		return true
	return false

func set_performance(mode: int) -> void:
	performance_mode = clampi(mode,0,1)
	Engine.max_fps = 30 if performance_mode==0 else 60
	adaptive_quality.reset_samples()
	grid_visual.visible = show_grid and terrain_mode!=4
	links_visual.visible = show_links
	if not show_links:
		line_mesh.clear_surfaces()
		last_link_render_valid = false
	link_timer = 1.0

func open_performance() -> void:
	property_dialog.title = "Desempenho"
	for child in property_box.get_children():
		property_box.remove_child(child)
		child.queue_free()
	button(property_box,"Econômico • 30 FPS",set_performance.bind(0))
	button(property_box,"Fluido • 60 FPS",set_performance.bind(1))
	var graphics_picker := OptionButton.new()
	for title in ["Gráficos: leve","Gráficos: equilibrado","Gráficos: detalhado"]:
		graphics_picker.add_item(title)
	graphics_picker.select(graphics_profile)
	graphics_picker.item_selected.connect(set_graphics_profile)
	property_box.add_child(graphics_picker)
	property_toggle("Qualidade gráfica adaptativa",adaptive_graphics,set_adaptive_graphics)
	property_toggle("Simplificar terreno distante (LOD visual)",terrain_lod,set_terrain_lod)
	if ClassDB.class_exists("MSLTerrain"):
		property_toggle("Núcleo C++: simulação e terreno (experimental)",terrain_native,set_native_terrain)
	var detail := Label.new()
	detail.text = "Leve: sem chuva visual ou sombras. Equilibrado: chuva reduzida. Detalhado: sombras e MSAA 2×. Qualidade adaptativa usa o perfil escolhido como teto, ajusta apenas visuais e não altera a física."
	detail.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	property_box.add_child(detail)
	var cpu_label := Label.new()
	cpu_label.text = "%d processadores lógicos detectados" % OS.get_processor_count()
	property_box.add_child(cpu_label)
	var cpu_picker := OptionButton.new()
	for title in ["CPU: automático","CPU: serial (compatibilidade)","CPU: econômico","CPU: desempenho"]:
		cpu_picker.add_item(title)
	cpu_picker.select(cpu_profile)
	cpu_picker.item_selected.connect(set_cpu_profile)
	property_box.add_child(cpu_picker)
	var help := Label.new()
	help.text = "Simulação e geometria: até %d workers no perfil atual. Lotes pequenos são seriais; física e cena permanecem na thread principal." % TerrainBatch.worker_count(cpu_profile,OS.get_processor_count(),OS.has_feature("mobile"))
	help.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	property_box.add_child(help)
	property_toggle("Grade do chão",show_grid,func(v): show_grid = v; set_performance(performance_mode))
	property_toggle("Linhas de conexões",show_links,func(v): show_links = v; set_performance(performance_mode))
	property_toggle("Indicadores animados de transmissão",show_flow,func(v): show_flow = v)
	property_toggle("Colisões seletivas do vale (experimental)",selective_terrain,func(v): selective_terrain = v; update_terrain_collisions(); recovery_dirty = true)
	property_dialog.popup_centered()

func circuit_demo() -> void:
	checkpoint()
	clear_world()
	var cell = spawn("battery",Vector3(-4,0.3,0))
	var positive = spawn("circuit_node",Vector3(-2,0.1,-2))
	var ground = spawn("ground",Vector3(-2,0.1,2))
	var resistor = spawn("resistor",Vector3(0,0.2,-2))
	var middle = spawn("circuit_node",Vector3(2,0.1,-2))
	var capacitor = spawn("capacitor",Vector3(2,0.3,0))
	var lamp = spawn("lamp",Vector3(4,0.3,0))
	var transistor = spawn("transistor",Vector3(4,0.2,2))
	var bottom_node = spawn("circuit_node",Vector3(2,0.1,2))
	var lever = spawn("lever",Vector3(0,0.2,2))
	var controller = spawn("controller",Vector3(0,0.2,0))
	var meter = spawn("voltmeter",Vector3(4,0.3,-2))
	resistor.resistance = 10
	transistor.resistance = 0.1
	capacitor.capacitance = 0.2
	controller.program = "a 0.5 >"
	lever.channel = 1
	for entry in [[cell,positive,ground],[resistor,positive,middle],[capacitor,middle,ground],[lamp,middle,bottom_node],[transistor,bottom_node,ground]]:
		network.connect_parts(entry[0],entry[1],"terminal_p")
		network.connect_parts(entry[0],entry[2],"terminal_n")
	network.connect_parts(lever,controller,"signal")
	network.connect_parts(controller,transistor,"signal")
	network.connect_parts(middle,meter,"signal")
	message("Circuito RC: simule, mova canal 1; observe carga e lâmpada.")

func add_menu(parent: Control,title: String,entries: Array) -> MenuButton:
	var menu := MenuButton.new()
	menu.text = title
	menu.custom_minimum_size = Vector2(76,42)
	parent.add_child(menu)
	var popup := menu.get_popup()
	popup.add_theme_constant_override("v_separation",14)
	var actions := {}
	for i in entries.size():
		popup.add_item(entries[i][0],i)
		actions[i] = entries[i][1]
	menu_actions[menu] = actions
	popup.id_pressed.connect(func(id): actions[id].call())
	return menu

func open_tool_picker() -> void:
	if running:
		return
	property_dialog.title = "Ferramenta"
	clear_property_box()
	for entry in [["Construir","place"],["Selecionar","select"],["Conectar","link"],["Pintar","paint"],["Demolir","demolish"],["Escavar / aterrar","sculpt"]]:
		button(property_box,entry[0],choose_tool.bind(entry[1]))
	property_dialog.popup_centered()

func choose_tool(value: String) -> void:
	tool = value
	link_start = null
	if value!="select":
		multi_mode = false
	property_dialog.hide()
	if value=="paint":
		open_paint()
		return
	if value=="sculpt":
		open_sculpt()
		return
	refresh_ui()
	message("Escolha origem e destino." if tool=="link" else "Toque em uma peça." if tool=="select" else "Toque no chão.")

func clear_property_box() -> void:
	for child in property_box.get_children():
		property_box.remove_child(child)
		child.queue_free()

func open_connection_picker() -> void:
	if running:
		return
	property_dialog.title = "Tipo de conexão"
	clear_property_box()
	var groups := {
		"Transmissão": ["shaft","gear","bevel_drive","worm_drive","belt","cross_belt","chain","planet_ring","diff_left","diff_right","linear_drive"],
		"Juntas e forças": ["weld","hinge","pin","slider","rope","spring","damper","actuator","servo_joint","winch_cable","winch_guide","physical_rope","suspension"],
		"Eletricidade e sinais": ["wire","terminal_p","terminal_n","signal"],
		"Fluidos": ["hose","fluid_actuator","water_intake","water_outlet"]}
	for title in groups:
		var label := Label.new()
		label.text = title
		label.add_theme_color_override("font_color",Color("#c7b4f0"))
		property_box.add_child(label)
		var grid := GridContainer.new()
		grid.columns = 2
		property_box.add_child(grid)
		for key in groups[title]:
			var b := button(grid,LINK_NAMES[key],choose_connection.bind(key))
			b.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	property_dialog.popup_centered()

func choose_connection(value: String) -> void:
	link_kind = value
	tool = "link"
	multi_mode = false
	link_start = null
	property_dialog.hide()
	refresh_ui()
	message("Conectar: "+LINK_NAMES[value]+" — toque na origem e no destino.")

func setup_finish_dialogs(root: Control) -> void:
	examples_dialog = ConfirmationDialog.new()
	examples_dialog.title = "Biblioteca de exemplos"
	examples_dialog.min_size = Vector2i(420,220)
	examples_dialog.get_ok_button().text = "Carregar exemplo"
	root.add_child(examples_dialog)
	var content := VBoxContainer.new()
	examples_dialog.add_child(content)
	example_picker = OptionButton.new()
	for title in ["Redução por engrenagens","Elevador hidráulico","Circuito RC","Transmissão por correia","Sinalização automática","Veículo de tração independente","Bomba ambiental e reservatório","Pêndulo de corda física","Benchmark: 100 corpos","Drenagem da caverna","Veículo com suspensão","Bancada de sensores"]:
		example_picker.add_item(title)
	content.add_child(example_picker)
	example_description = Label.new()
	example_description.custom_minimum_size.x = 380
	example_description.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	content.add_child(example_description)
	example_picker.item_selected.connect(update_example_description)
	examples_dialog.confirmed.connect(func(): load_example(example_picker.selected))
	update_example_description(0)
	clear_confirm = ConfirmationDialog.new()
	clear_confirm.title = "Limpar oficina"
	clear_confirm.dialog_text = "Remover todas as peças da oficina atual? Os arquivos salvos não serão afetados."
	root.add_child(clear_confirm)
	clear_confirm.confirmed.connect(func(): checkpoint(); clear_world(); recovery_dirty = true)
	diagnostics_dialog = AcceptDialog.new()
	diagnostics_dialog.title = "Diagnóstico da oficina"
	diagnostics_dialog.min_size = Vector2i(460,320)
	root.add_child(diagnostics_dialog)
	diagnostics_label = RichTextLabel.new()
	diagnostics_label.custom_minimum_size = Vector2(420,280)
	diagnostics_label.bbcode_enabled = false
	diagnostics_dialog.add_child(diagnostics_label)

func confirm_clear() -> void:
	if not running:
		clear_confirm.popup_centered()
	else:
		message("Pause para limpar a oficina.")

func open_examples() -> void:
	if running:
		message("Pause para carregar um exemplo.")
		return
	update_example_description(example_picker.selected)
	examples_dialog.popup_centered()

func update_example_description(index: int) -> void:
	example_description.text = ["Motor, duas engrenagens e display. Observe a redução e a inversão de RPM.",
		"Bomba, reservatório, válvula e cilindro. Use o canal 1 para abrir a válvula.",
		"Capacitor, resistor, transistor e controlador. Use o canal 1 para acionar a carga.",
		"Duas polias e correia cruzada com motor ajustável pelo canal 1. Compare a rotação nos displays.",
		"Controlador programável alterna duas lâmpadas automaticamente. Use o canal 1 como habilitação.",
		"Chassi com quatro rodas, dois motores, juntas e câmera. Canais 2 e 4 controlam os lados; use os dois eixos verticais dos joysticks.",
		"Motor e bomba levam água do rio a uma depressão escavada. Inicie a simulação e acompanhe o nível e a vazão.",
		"Uma extremidade fixa e uma carga suspensa por segmentos articulados. Inicie a simulação para observar o balanço e as colisões.",
		"100 blocos livres, em uma grade regular com quatro níveis. Inicie a simulação e execute Ajustes → Benchmark de 20 s; mantenha a câmera parada para comparar aparelhos.",
		"Caverna parcialmente inundada, bomba mecânica e saída para escavação superficial. Simule para acompanhar a drenagem; o clima pode repor água pelas aberturas.",
		"Quatro suspensões independentes com mangas e dobradiças de roda. Controle de tração pelos canais 2 e 4 na pista de obstáculos.",
		"Contrapeso livre com acelerômetro, giroscópio e altímetro ligados a displays. Observe a queda e a reação ao contato."][index]+"\n\nCarregar substitui a oficina atual. Salve antes se quiser preservá-la."

func load_example(index: int) -> void:
	if running:
		return
	checkpoint()
	set_terrain(0)
	match index:
		0: demo()
		1: fluid_demo()
		2: circuit_demo()
		3: belt_demo()
		4: signal_demo()
		5: vehicle_demo()
		6: water_pump_demo()
		7: rope_demo()
		8: benchmark_demo()
		9: cave_drain_demo()
		10: suspension_demo()
		11: sensor_demo()
	recovery_dirty = true

func belt_demo() -> void:
	clear_world()
	var cell = spawn("battery",Vector3(-4,0.3,0))
	var motor = spawn("motor",Vector3(-2,0.3,0))
	var a = spawn("pulley",Vector3(0,0.2,0))
	var b = spawn("pulley",Vector3(2.5,0.3,0))
	b.apply_scale(1.5)
	b.position.y = a.position.y
	var d1 = spawn("display",Vector3(0,0.3,1.8))
	var d2 = spawn("display",Vector3(2.5,0.3,1.8))
	motor.channel = 1
	network.connect_parts(cell,motor,"wire")
	network.connect_parts(motor,a,"shaft")
	network.connect_parts(a,b,"cross_belt")
	network.connect_parts(a,d1,"signal")
	network.connect_parts(b,d2,"signal")
	message("Correia cruzada: mova canal 1. Relação 2:3 com inversão.")

func signal_demo() -> void:
	clear_world()
	var cell = spawn("battery",Vector3(-3,0.3,0))
	var lever = spawn("lever",Vector3(-3,0.2,2))
	var c1 = spawn("controller",Vector3(-1,0.2,0))
	var c2 = spawn("controller",Vector3(1,0.2,0))
	var light_a = spawn("led",Vector3(-1,0.2,2))
	var light_b = spawn("led",Vector3(1,0.2,2))
	c1.program = "t 3 * sin 0 > a 0.5 > *"
	c2.program = "t 3 * sin 0 < a 0.5 > *"
	lever.channel = 1
	network.connect_parts(cell,light_a,"wire")
	network.connect_parts(cell,light_b,"wire")
	network.connect_parts(lever,c1,"signal")
	network.connect_parts(lever,c2,"signal")
	network.connect_parts(c1,light_a,"signal")
	network.connect_parts(c2,light_b,"signal")
	message("Sinalização: canal 1 acima de 50% habilita a alternância.")

func open_diagnostics() -> void:
	diagnostics_timer = 0
	refresh_diagnostics()
	diagnostics_dialog.popup_centered()

func refresh_diagnostics() -> void:
	var report := Diagnostics.inspect(parts,network.links,running)
	var lines: Array[String] = ["%s | %d FPS" % ["Simulando" if running else "Edição",Engine.get_frames_per_second()],
		"Peças: %d/%d  •  Conexões: %d" % [report.parts,MAX_PARTS,report.connections],
		"Corpos livres: %d  •  Peças isoladas: %d" % [report.dynamic,report.isolated],
		"Nós elétricos: %d  •  Corrente nas fontes: %.2f A" % [report.nodes,report.current],
		"Potência estimada nas fontes: %.1f W" % report.watts,"",
		"Avisos (%d) — alguns podem ser intencionais:" % report.warnings.size()]
	for warning in report.warnings:
		lines.append("• "+warning)
	if report.warnings.is_empty():
		lines.append("Nenhum aviso estrutural detectado.")
	if is_instance_valid(valley):
		lines.append("CPU: %d lógicos | último lote: %d workers, %d setores, %.2f ms de cálculo" % [OS.get_processor_count(),valley.last_batch_workers,valley.last_batch_count,valley.last_batch_usec/1000.0])
		lines.append("Backend do último lote: %s | lotes C++: %d" % [valley.last_batch_backend,valley.native_batches])
		lines.append("Integração do último lote: %.2f ms" % (valley.last_install_usec/1000.0))
		var triangles: Vector2i = valley.triangle_counts()
		lines.append("LOD: %d setores simplificados | %d/%d triângulos visuais | %.2f ms" % [valley.lod_low.size(),triangles.x,triangles.y,valley.lod_last_usec/1000.0])
		lines.append("Pré-cálculo: %d acertos / %d cálculos imediatos | cache %d/32 | lotes C++ %d" % [valley.prefetch_hits,valley.prefetch_misses,valley.prefetch_cache.size(),valley.prefetch_native_batches])
		lines.append("Malhas de água: %d recriadas / %d reaproveitadas" % [valley.flood.mesh_cache.rebuilds+valley.mine_water.mesh_cache.rebuilds+valley.cave_water.mesh_cache.rebuilds,valley.flood.mesh_cache.skipped+valley.mine_water.mesh_cache.skipped+valley.cave_water.mesh_cache.skipped])
		lines.append("Setores carregados: %d/%d | cenário: %d/%d objetos" % [valley.sector_count,valley.total_sectors,valley.scenery.size(),valley.scenery_specs.size()])
		lines.append("Setores com colisão habilitada: %d/%d" % [valley.active_sectors,valley.sector_count])
		if dynamic_water:
			lines.append("Água em escavações: %.1f m³ | Células: %d/2048" % [valley.flood.volume(),valley.flood.cells.size()])
			lines.append("Água superficial: %s | %d workers | %.3f ms" % [valley.flood.last_backend,valley.flood.native_participants,valley.surface_step_usec/1000.0])
			if underground_water:
				lines.append("Água na mina: %.2f m³ | Células molhadas: %d" % [valley.mine_water.volume(),valley.mine_water.water.size()])
				lines.append("Água na caverna: %.2f m³ | Células molhadas: %d/88" % [valley.cave_water.volume(),valley.cave_water.water.size()])
				lines.append("Subterrâneo: mina %s %.3f ms | caverna %s %.3f ms" % [valley.mine_water.last_backend,valley.mine_step_usec/1000.0,valley.cave_water.last_backend,valley.cave_step_usec/1000.0])
			if rain_accumulation:
				lines.append("Chuva: %.1f mm/min | entrada no último passo: %.2f L" % [rainfall_mm_min,valley.last_rain_added*1000])
	lines.append("")
	lines.append("Quadro P95: %.2f ms | scripts de física (média): %.2f ms" % [frame_p95(),physics_average_usec/1000.0])
	lines.append("Transmissão: %s | %d workers | %.3f ms" % [network.mechanical_backend,network.mechanical_participants,network.mechanical_usec/1000.0])
	lines.append("Circuitos: %s | %d workers | %.3f ms" % [network.circuit_backend,network.circuit_participants,network.circuit_usec/1000.0])
	lines.append("Fluidos: %s | %d workers | %.3f ms" % [network.fluid_backend,network.fluid_participants,network.fluid_usec/1000.0])
	lines.append("Reconstruções de topologia: GDScript %d | C++ %d" % [network.topology_rebuilds,network.native_solver.topology_rebuilds()])
	lines.append("Gráficos: %s / teto %s | Adaptativo: %s | MSAA: %s" % [["Leve","Equilibrado","Detalhado"][graphics_effective],["Leve","Equilibrado","Detalhado"][graphics_profile],"Sim" if adaptive_graphics else "Não","2×" if graphics_effective==2 else "Desligado"])
	lines.append("Corda física: %d segmentos | células de rocha caídas: %d" % [physical_ropes.body_count(),collapsed_cells])
	lines.append("Guincho segmentado: %d/2 cabos | %d/24 nós" % [variable_cables.cables.size(),variable_cables.body_count()])
	lines.append("Memória estática Godot: %.1f MiB" % (Performance.get_monitor(Performance.MEMORY_STATIC)/1048576.0))
	lines.append("Objetos: %d | draw calls: %d" % [int(Performance.get_monitor(Performance.OBJECT_COUNT)),int(Performance.get_monitor(Performance.RENDER_TOTAL_DRAW_CALLS_IN_FRAME))])
	diagnostics_label.text = "\n".join(lines)

func set_terrain(value: int,removed = {},terrain_edits = {},voxel_edits = {},flood_state = {},mine_state = {},cave_state = {}) -> void:
	water_tick = 0
	collapsed_cells = 0
	release_grab()
	voxel_progress.clear()
	if camera_mode==4:
		set_camera_mode(1)
	terrain_update_timer = 0
	terrain_mode = clampi(value,0,TestTerrain.NAMES.size()-1)
	if is_instance_valid(valley):
		terrain_root.remove_child(valley)
		valley.queue_free()
		valley = null
	TestTerrain.build(terrain_root,terrain_mode)
	floor_body.visible = terrain_mode!=4
	floor_body.collision_layer = 0 if terrain_mode==4 else 1
	floor_body.collision_mask = 0 if terrain_mode==4 else 1
	grid_visual.visible = show_grid and terrain_mode!=4
	camera.far = (500 if wide_valley else 300) if terrain_mode==4 else 120
	if terrain_mode==4:
		valley = OpenValley.new()
		valley.native_terrain = network.native_solver
		valley.worker_mode = cpu_profile
		valley.native_terrain_enabled = terrain_native
		valley.foliage_range = graphics_foliage_range()
		valley.configure_lod(terrain_lod,graphics_lod_distance())
		terrain_root.add_child(valley)
		valley.build(valley_seed,removed if removed is Dictionary else {},terrain_edits if terrain_edits is Dictionary else {},voxel_edits,wide_valley,flood_state,dynamic_water,mine_state,underground_water,cave_state)
		collision_timer = 0
		update_terrain_collisions()
	else:
		distance = minf(distance,60)

func open_paint() -> void:
	if running:
		return
	property_dialog.title = "Pintura e acabamento"
	clear_property_box()
	var picker := ColorPickerButton.new()
	picker.color = paint_color
	picker.custom_minimum_size.y = 48
	picker.color_changed.connect(func(v): paint_color = v)
	property_box.add_child(picker)
	var materials := OptionButton.new()
	for title in MATERIAL_NAMES:
		materials.add_item(title)
	materials.select(paint_material)
	materials.item_selected.connect(func(v): paint_material = v)
	property_box.add_child(materials)
	var help := Label.new()
	help.text = "Escolha cor e acabamento. Os materiais também alteram atrito e elasticidade. As partes móveis conservam seus detalhes."
	help.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	property_box.add_child(help)
	button(property_box,"Pintar seleção",paint_selection)
	button(property_box,"Pincel na cena",func():
		tool = "paint"
		multi_mode = false
		link_start = null
		property_dialog.hide()
		refresh_ui()
		message("Toque nas peças para aplicar o acabamento."))
	property_dialog.popup_centered()

func paint_part(part) -> void:
	part.finish_color = paint_color.to_html(false)
	match paint_material:
		1:
			part.surface_friction = 0.45
			part.surface_bounce = 0.05
			part.surface_metallic = 0.85
			part.surface_roughness = 0.35
		2:
			part.surface_friction = 1.0
			part.surface_bounce = 0.35
			part.surface_metallic = 0.0
			part.surface_roughness = 0.95
		3:
			part.surface_friction = 0.55
			part.surface_bounce = 0.15
			part.surface_metallic = 0.0
			part.surface_roughness = 0.5
		4:
			part.surface_friction = 0.7
			part.surface_bounce = 0.1
			part.surface_metallic = 0.0
			part.surface_roughness = 0.85
	part.apply_surface()

func paint_selection() -> void:
	if running or selection_ids.is_empty():
		message("Selecione as peças antes de pintar.")
		return
	checkpoint()
	for id in selection_ids:
		if parts.has(id):
			paint_part(parts[id])
	message("Acabamento aplicado à seleção.")

func open_joint_picker() -> void:
	if running or selected==null:
		return
	property_dialog.title = "Juntas da peça"
	clear_property_box()
	var found := false
	for i in network.links.size():
		var edge: Dictionary = network.links[i]
		if edge.kind in JointSettings.KINDS+["physical_rope","winch_cable"] and selected.uid in [edge.a,edge.b]:
			var other: int = edge.b if edge.a==selected.uid else edge.a
			button(property_box,"%s → #%d %s" % [LINK_NAMES[edge.kind],other,Catalog.ITEMS[parts[other].kind].name],edit_cable.bind(i) if edge.kind in ["physical_rope","winch_cable"] else edit_joint.bind(i))
			found = true
	if not found:
		var label := Label.new()
		label.text = "Nenhuma junta configurável nesta peça."
		property_box.add_child(label)
	property_dialog.popup_centered()

func edit_joint(index: int) -> void:
	if running or index<0 or index>=network.links.size():
		return
	checkpoint()
	editing_joint_index = index
	var edge: Dictionary = network.links[index]
	var row := JointSettings.sanitize(edge.get("joint",{}),edge.kind)
	# Switching to a custom pivot starts at the current midpoint, in the origin body's coordinates.
	if not edge.has("joint"):
		var a = parts[edge.a]
		var b = parts[edge.b]
		var local: Vector3 = a.to_local((a.global_position+b.global_position)*0.5)
		row.pivot = [local.x,local.y,local.z]
	edge.joint = row
	property_dialog.title = "Configurar "+LINK_NAMES[edge.kind]
	clear_property_box()
	property_toggle("Pivô e eixo personalizados",row.custom,func(v): row.custom = v)
	for i in 3:
		property_number("Pivô local "+["X","Y","Z"][i],-10,10,row.pivot[i],0.05,func(v): row.pivot[i] = v)
	if edge.kind in ["hinge","slider"]:
		var picker := OptionButton.new()
		for axis in ["Eixo local X","Eixo local Y","Eixo local Z"]:
			picker.add_item(axis)
		picker.select(row.axis)
		picker.item_selected.connect(func(v): row.axis = v)
		property_box.add_child(picker)
		property_toggle("Limitar movimento",row.limited,func(v): row.limited = v)
		var maximum := 179.0 if edge.kind=="hinge" else 10.0
		var unit := "°" if edge.kind=="hinge" else "m"
		property_number("Limite inferior ("+unit+")",-maximum,maximum,row.lower,0.1,func(v): row.lower = minf(v,float(row.upper)))
		property_number("Limite superior ("+unit+")",-maximum,maximum,row.upper,0.1,func(v): row.upper = maxf(v,float(row.lower)))
	property_toggle("Desativar colisão entre corpos unidos",row.exclude_collision,func(v): row.exclude_collision = v)
	property_toggle("Junta quebrável",row.breakable,func(v): row.breakable = v)
	property_number("Limite de impacto (N·s)",5,2000,row.break_impulse,5,func(v): row.break_impulse = v)
	property_number("Separação tolerada (m)",0.05,2,row.break_distance,0.05,func(v): row.break_distance = v)
	button(property_box,"Voltar às juntas",open_joint_picker)
	property_dialog.popup_centered()

func vehicle_demo() -> void:
	clear_world()
	set_terrain(1)
	var chassis = spawn("block",Vector3(-4,0.82,0))
	chassis.apply_dimensions(Vector3(3,0.5,1.5))
	chassis.mass = 12
	chassis.part_name = "Chassi"
	var cell = spawn("battery",Vector3(-4,1.35,0))
	cell.anchored = false
	network.connect_parts(chassis,cell,"weld")
	for side in [-1,1]:
		var motor = spawn("motor",Vector3(-4,1.3,float(side)*0.55))
		motor.anchored = false
		motor.channel = 2 if side<0 else 4
		motor.target_rpm = 85
		motor.motor_torque = 15
		motor.part_name = "Motor esquerdo" if side<0 else "Motor direito"
		network.connect_parts(chassis,motor,"weld")
		network.connect_parts(cell,motor,"wire")
		for front in [-1,1]:
			var wheel = spawn("wheel",Vector3(-4+float(front)*0.98,0.53,float(side)*0.98))
			wheel.anchored = false
			wheel.surface_friction = 1.0
			wheel.apply_surface()
			network.connect_parts(motor,wheel,"shaft")
			network.connect_parts(chassis,wheel,"hinge")
			var pivot: Vector3 = chassis.to_local(wheel.global_position)
			network.links.back().joint = {"custom":true,"pivot":[pivot.x,pivot.y,pivot.z],"axis":2,"limited":false,"exclude_collision":true}
	var lens = spawn("camera",Vector3(-3.1,1.4,0))
	lens.anchored = false
	lens.rotation.y = -PI/2
	network.connect_parts(chassis,lens,"weld")
	panel_config = ControlPanel.defaults()
	panel_config[1].name = "Tração E"
	panel_config[3].name = "Tração D"
	for i in [1,3]:
		panel_config[i].mode = 1
	touch_panel_enabled = true
	rebuild_panel()
	select_part(lens)
	message("Veículo: joysticks verticais controlam os lados. Câmera embarcada em Vista.")

func open_about() -> void:
	property_dialog.title = "MechanicalSandbox Livre"
	clear_property_box()
	var label := Label.new()
	label.text = "MechanicalSandbox Livre\n"+str(ProjectSettings.get_setting("application/config/version"))+"\nby HS_Artist\n\nOficina sandbox 3D • Android • Offline\nGodot 4.8 • The Unlicense"
	label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	property_box.add_child(label)
	property_dialog.popup_centered()

func store_catalog_preferences() -> void:
	CatalogPreferences.save_data(favorite_keys,recent_keys,preview_place)

func toggle_favorite(key: String) -> void:
	var value := item if key.is_empty() else key
	if not Catalog.ITEMS.has(value):
		return
	if favorite_keys.has(value):
		favorite_keys.erase(value)
	else:
		favorite_keys.append(value)
	store_catalog_preferences()
	filter_catalog()
	refresh_ui()
	if catalog_dialog.visible:
		refresh_catalog_preview(catalog_options.selected)

func setup_catalog_browser(root: Control) -> void:
	catalog_dialog = AcceptDialog.new()
	catalog_dialog.title = "Catálogo 3D"
	catalog_dialog.min_size = Vector2i(540,290)
	root.add_child(catalog_dialog)
	var row := HBoxContainer.new()
	catalog_dialog.add_child(row)
	catalog_preview = CatalogPreview.new()
	row.add_child(catalog_preview)
	var details := VBoxContainer.new()
	details.custom_minimum_size.x = 260
	details.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	row.add_child(details)
	catalog_options = OptionButton.new()
	for key in Catalog.ITEMS:
		catalog_options.add_item(Catalog.ITEMS[key].name)
		catalog_options.set_item_metadata(catalog_options.item_count-1,key)
	details.add_child(catalog_options)
	catalog_preview_label = Label.new()
	catalog_preview_label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	details.add_child(catalog_preview_label)
	catalog_options.item_selected.connect(refresh_catalog_preview)
	button(details,"Favoritar / remover",func(): toggle_favorite(str(catalog_options.get_item_metadata(catalog_options.selected))))
	button(details,"Construir esta peça",func():
		choose_item(str(catalog_options.get_item_metadata(catalog_options.selected)))
		catalog_dialog.hide())

func open_catalog_browser() -> void:
	if running:
		return
	var index := Catalog.ITEMS.keys().find(item)
	catalog_options.select(maxi(0,index))
	catalog_dialog.popup_centered()
	refresh_catalog_preview(catalog_options.selected)

func refresh_catalog_preview(index: int) -> void:
	if index<0:
		return
	var key := str(catalog_options.get_item_metadata(index))
	var data: Dictionary = Catalog.ITEMS[key]
	var group_name := ""
	for group in Catalog.GROUPS:
		if key in Catalog.GROUPS[group]:
			group_name = group
			break
	var size: Vector3 = data.size
	catalog_preview_label.text = "%s\n%s\nDimensões base: %.2f × %.2f × %.2f m\nMassa base: %.2f kg" % [data.name,group_name,size.x,size.y,size.z,data.mass]
	if favorite_keys.has(key):
		catalog_preview_label.text += "\n★ Favorito"
	catalog_preview.show_piece(key,tooth_count)

func setup_home(root: Control) -> void:
	home_panel = PanelContainer.new()
	home_panel.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	var bg := StyleBoxFlat.new()
	bg.bg_color = Color("#151a25")
	home_panel.add_theme_stylebox_override("panel",bg)
	root.add_child(home_panel)
	var center := CenterContainer.new()
	home_panel.add_child(center)
	var column := VBoxContainer.new()
	column.custom_minimum_size.x = 330
	column.add_theme_constant_override("separation",12)
	center.add_child(column)
	var logo := Label.new()
	logo.text = "MECHANICAL\nSANDBOX LIVRE"
	logo.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	logo.add_theme_font_size_override("font_size",36)
	logo.add_theme_color_override("font_color",Color("#c7b4f0"))
	column.add_child(logo)
	var sub := Label.new()
	sub.text = "Oficina 3D • by HS_Artist\n"+str(ProjectSettings.get_setting("application/config/version"))
	sub.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	column.add_child(sub)
	button(column,"Entrar na oficina",func(): home_panel.hide())
	button(column,"Abrir mundo",func(): home_panel.hide(); open_library("load"))
	button(column,"Biblioteca de exemplos",func(): home_panel.hide(); open_examples())
	button(column,"Recuperar última oficina",func(): home_panel.hide(); open_recovery())
	button(column,"Sobre",func(): home_panel.hide(); open_about())
	home_panel.visible = DisplayServer.get_name()!="headless"

func open_home() -> void:
	if running:
		message("Pause antes de voltar à tela inicial.")
		return
	hide_ghost()
	home_panel.show()

func toggle_placement_preview() -> void:
	preview_place = not preview_place
	hide_ghost()
	store_catalog_preferences()
	message("Prévia ativa: arraste com um dedo para posicionar; solte para criar. Dois dedos movem a câmera." if preview_place else "Prévia desativada.")

func can_preview() -> bool:
	return preview_place and not running and tool=="place" and camera_mode!=3 and gizmo_touch==-2

func hide_ghost() -> void:
	ghost_valid = false
	if is_instance_valid(ghost):
		ghost.hide()

func ghost_materials(node: Node,material: StandardMaterial3D) -> void:
	if node is GeometryInstance3D:
		node.material_override = material
		if node is Label3D:
			node.hide()
	for child in node.get_children():
		ghost_materials(child,material)

func update_ghost(pos: Vector2) -> void:
	if not can_preview():
		hide_ghost()
		return
	var origin := camera.project_ray_origin(pos)
	var query := PhysicsRayQueryParameters3D.create(origin,origin+camera.project_ray_normal(pos)*((500.0 if wide_valley else 300.0) if terrain_mode==4 else 120.0))
	query.collision_mask = 1
	var hit := get_world_3d().direct_space_state.intersect_ray(query)
	if hit.is_empty() or (hit.collider is Part and not surface_place) or parts.size()>=MAX_PARTS:
		hide_ghost()
		return
	if not is_instance_valid(ghost) or ghost_kind!=item or ghost_teeth!=tooth_count:
		if is_instance_valid(ghost):
			remove_child(ghost)
			ghost.queue_free()
		ghost = Part.new()
		ghost.setup(-1,item,tooth_count)
		ghost.collision_layer = 0
		ghost.collision_mask = 0
		ghost.freeze = true
		add_child(ghost)
		var mat := StandardMaterial3D.new()
		mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
		mat.albedo_color = Color(0.65,0.85,0.9,0.45)
		mat.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
		ghost_materials(ghost,mat)
		ghost.highlight.hide()
		ghost_kind = item
		ghost_teeth = tooth_count
	var normal: Vector3 = hit.normal
	ghost.position = snap_on_face(hit.position,normal,ghost.placement_half(normal))
	ghost.show()
	ghost_valid = true

func commit_ghost() -> void:
	if not ghost_valid or not is_instance_valid(ghost) or not can_preview() or parts.size()>=MAX_PARTS:
		return
	checkpoint()
	var piece = spawn(item,ghost.position,tooth_count)
	hide_ghost()
	select_part(piece)

func refresh_live_info() -> void:
	if not is_instance_valid(live_info):
		return
	live_info.visible = running and selected!=null
	if not live_info.visible:
		return
	if selected.kind in Catalog.EXTRA_SENSORS:
		live_info.text = "%s • %.2f %s" % [Catalog.ITEMS[selected.kind].name,selected.signal_value,Catalog.sensor_unit(selected.kind)]
		return
	if selected.kind=="strut":
		live_info.text = "Suspensão • %.0f mm • %.1f N" % [selected.suspension_compression*1000,selected.suspension_measured]
		return
	if selected.kind=="water_pump":
		live_info.text = "Bomba ambiental • %.1f RPM • %.1f Nm • %.2f L/s" % [selected.rpm,selected.available_torque,selected.pump_measured*1000]
		return
	live_info.text = "%s • %.1f RPM • %.2f V • %.2f A • %.1f Nm • %.1f kPa" % [Catalog.ITEMS[selected.kind].name,selected.rpm,selected.measured_voltage,selected.amps,selected.available_torque,selected.pressure]

func open_live_properties() -> void:
	if selected==null:
		message("Selecione uma peça na cena.")
		return
	property_dialog.title = "Inspeção da peça"
	clear_property_box()
	var info := Label.new()
	info.text = "Integridade: %.0f / %.0f\n" % [selected.health,selected.durability] + "%s\nRPM: %.1f\nTensão: %.2f V\nCorrente: %.2f A\nTorque disponível: %.1f Nm\nPressão: %.1f kPa\nSinal: %.3f\nVelocidade linear: %.2f m/s" % [Catalog.ITEMS[selected.kind].name,selected.rpm,selected.measured_voltage,selected.amps,selected.available_torque,selected.pressure,selected.signal_in,selected.linear_velocity.length()]
	if selected.kind in Catalog.EXTRA_SENSORS:
		info.text += "\nLeitura: %.2f %s" % [selected.signal_value,Catalog.sensor_unit(selected.kind)]
	if selected.kind=="strut":
		info.text += "\nCompressão: %.0f mm | Força: %.1f N" % [selected.suspension_compression*1000,selected.suspension_measured]
	if selected.kind=="water_pump":
		info.text += "\nVazão ambiental: %.2f L/s" % (selected.pump_measured*1000)
	if selected.kind=="winch":
		info.text += "\nCabo: %.2f m | Tensão: %.1f N" % [selected.cable_length,selected.cable_tension]
	property_box.add_child(info)
	property_dialog.popup_centered()

func set_destruction(value: bool) -> void:
	destruction_enabled = value
	impacts.clear()
	for part in parts.values():
		part.set_impact_reporting(running and (value or part_has_breakable_joint(part.uid)))
	recovery_dirty = true

func queue_impact(id: int,other: Object,impulse: float) -> void:
	# Emissão durante integração: apenas acumula dados, sem alterar a cena física.
	var other_id := -1
	var scenery_id := ""
	if is_instance_valid(other):
		if other is Part:
			other_id = other.uid
		elif other.has_meta("scenery_id"):
			scenery_id = str(other.get_meta("scenery_id"))
	impacts.append({"id":id,"other":other_id,"scenery":scenery_id,"impulse":impulse})

func consume_impacts() -> void:
	var break_indices := {}
	for hit in impacts:
		for i in joint_stress.size():
			var row: Dictionary = joint_stress[i]
			if float(hit.impulse)>=float(row.impulse) and (hit.id in [row.a,row.b] or hit.other in [row.a,row.b]):
				break_indices[i] = true
	var ordered := break_indices.keys()
	ordered.sort()
	ordered.reverse()
	for i in ordered:
		break_joint_at(i)
	if not destruction_enabled:
		impacts.clear()
		return
	var damage_by_id := {}
	var scenery_hits := {}
	for hit in impacts:
		var force: float = hit.impulse
		for id in [hit.id,hit.other]:
			if parts.has(id):
				var amount := maxf(0,force-maxf(8.0,parts[id].mass*2.5))*0.65
				damage_by_id[id] = maxf(float(damage_by_id.get(id,0)),amount)
		if not str(hit.scenery).is_empty():
			scenery_hits[hit.scenery] = maxf(float(scenery_hits.get(hit.scenery,0)),force/90.0)
	impacts.clear()
	for id in damage_by_id:
		damage_part(id,float(damage_by_id[id]))
	if is_instance_valid(valley):
		for key in scenery_hits:
			var result: Dictionary = valley.damage_prop(key,float(scenery_hits[key]))
			if not result.is_empty():
				destruction.burst(self,result.position,result.color,Vector3.ZERO)

func damage_part(id: int,amount: float) -> void:
	if not parts.has(id):
		return
	var part = parts[id]
	part.health = maxf(0,part.health-amount)
	if part.health<=0:
		remove_damaged_part(id,running)

func remove_damaged_part(id: int,make_debris: bool) -> void:
	variable_cables.forget(self,network,id)
	physical_ropes.forget(self,id)
	if not parts.has(id):
		return
	var part = parts[id]
	var position: Vector3 = part.global_position
	var velocity: Vector3 = part.linear_velocity
	var color: Color = Color.html(part.finish_color) if Color.html_is_valid(part.finish_color) else Catalog.ITEMS[part.kind].color
	if id==mounted_id or id==follow_id:
		set_camera_mode(0)
	if selected==part:
		select_part(null)
	selection_ids.erase(id)
	if link_start==part:
		link_start = null
	# Remove somente as juntas que referenciam o corpo destruído.
	for i in range(joint_stress.size()-1,-1,-1):
		if id in [joint_stress[i].a,joint_stress[i].b]:
			joint_stress.remove_at(i)
	for i in range(joints.size()-1,-1,-1):
		var joint = joints[i]
		if joint.get_node_or_null(joint.node_a)==part or joint.get_node_or_null(joint.node_b)==part:
			remove_child(joint)
			joint.queue_free()
			joints.remove_at(i)
	for i in range(servo_joints.size()-1,-1,-1):
		if id in [servo_joints[i].a,servo_joints[i].b]:
			servo_joints.remove_at(i)
	network.remove(id)
	parts.erase(id)
	remove_child(part)
	part.queue_free()
	if make_debris:
		destruction.burst(self,position,color,velocity)
	recovery_dirty = true
	refresh_ui()

func apply_river_force(part) -> void:
	var water: Dictionary = valley.river_sample(part.global_position) if is_instance_valid(valley) else {}
	if water.is_empty():
		return
	var half: float = maxf(0.1,part.placement_half(Vector3.UP))
	var submerged := clampf((float(water.level)-part.global_position.y+half)/(2*half),0,1)
	if submerged<=0:
		return
	var dimensions: Vector3 = Catalog.ITEMS[part.kind].size*part.dimensions
	var volume := maxf(0.02,dimensions.x*dimensions.y*dimensions.z)
	var lift := volume*(45.0 if part.kind=="float" else 8.0)*world_gravity
	var current: Vector3 = water.velocity
	var drag: Vector3 = (current-part.linear_velocity)*submerged*minf(12,volume*4)
	part.apply_central_force(Vector3.UP*submerged*lift+drag)

func regenerate_valley() -> void:
	if running or terrain_mode!=4:
		message("Pause no vale aberto para regerar os elementos.")
		return
	checkpoint()
	var terrain_edits: Dictionary = valley.edits.duplicate(true)
	var voxel_edits: Dictionary = valley.quarry.removed.duplicate(true)
	var water_state: Dictionary = valley.flood.serialize()
	valley_seed = (valley_seed+1)%2147483647
	set_terrain(4,{},terrain_edits,voxel_edits,water_state,valley.mine_water.serialize(),valley.cave_water.serialize())
	recovery_dirty = true

func open_landmarks() -> void:
	if terrain_mode!=4:
		message("Selecione Vale aberto em Ajustes → Ambiente.")
		return
	property_dialog.title = "Explorar vale"
	clear_property_box()
	for i in OpenValley.LABELS.size():
		button(property_box,OpenValley.LABELS[i],visit_landmark.bind(i))
	property_dialog.popup_centered()

func visit_landmark(index: int) -> void:
	if terrain_mode!=4:
		return
	set_camera_mode(1)
	free_position = OpenValley.LANDMARKS[index]+Vector3(0,1,0)
	yaw = -PI/2
	pitch = 0
	update_camera()
	update_terrain_collisions()
	property_dialog.hide()
	message("Câmera livre: "+OpenValley.LABELS[index])

func open_sculpt() -> void:
	if running or terrain_mode!=4:
		message("Escavação disponível no vale aberto, em edição.")
		return
	property_dialog.title = "Escavar / aterrar terreno"
	clear_property_box()
	property_number("Raio do pincel (m)",2,8,terrain_brush_radius,0.5,func(v): terrain_brush_radius = v)
	property_number("Profundidade por toque (m)",0.25,3,terrain_brush_depth,0.25,func(v): terrain_brush_depth = v)
	property_toggle("Aterrar em vez de escavar",terrain_brush_raise,func(v): terrain_brush_raise = v)
	var help := Label.new()
	help.text = "Altera a malha e a colisão. Profundidade máxima: 12 m abaixo do terreno original; aterro máximo: 6 m. Na mina volumétrica, cada toque remove um bloco de 2 m; o piso inferior é protegido."
	help.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	property_box.add_child(help)
	button(property_box,"Usar pincel",func():
		tool = "sculpt"
		link_start = null
		multi_mode = false
		property_dialog.hide()
		refresh_ui()
		message("Toque no terreno para alterar a altura."))
	property_dialog.popup_centered()

func update_drills(delta: float) -> void:
	var drills := []
	for part in parts.values():
		if part.kind=="drill" and part.enabled and absf(part.rpm)>5 and part.available_torque>0.5:
			drills.append(part)
	if drills.is_empty():
		return
	# At most two drills per update, round robin to bound the cost.
	for i in mini(2,drills.size()):
		var part = drills[(drill_cursor+i)%drills.size()]
		var axis: Vector3 = -part.global_basis.y.normalized()
		var origin: Vector3 = part.global_position+axis*0.4*part.scale_factor
		var ray := PhysicsRayQueryParameters3D.create(origin,origin+axis*1.2*part.scale_factor)
		ray.exclude = [part.get_rid()]
		ray.collision_mask = 1
		var hit := get_world_3d().direct_space_state.intersect_ray(ray)
		if hit.is_empty():
			continue
		var amount: float = part.drill_rate*delta*clampf(absf(part.rpm)/120.0,0.1,2.0)*clampf(part.available_torque/20.0,0.1,1.0)
		if hit.collider.has_meta("voxel_terrain"):
			var cell: Vector3i = valley.quarry.cell_at(hit.position-hit.normal*0.08)
			var key: String = valley.quarry.key(cell)
			voxel_progress[key] = float(voxel_progress.get(key,0))+amount
			if float(voxel_progress[key])>=1.0:
				excavate_voxel(hit.position,hit.normal,true)
				voxel_progress.erase(key)
			continue
		if hit.collider.has_meta("editable_terrain") and valley.sculpt(hit.position,part.drill_radius,-amount):
			recovery_dirty = true
			if not part.freeze:
				part.apply_central_force(-axis*minf(part.available_torque,50.0))
	drill_cursor = (drill_cursor+2)%drills.size()

func enter_explorer() -> void:
	if terrain_mode!=4:
		message("O personagem está disponível no vale aberto.")
		return
	if camera_mode==4:
		return
	var pos: Vector3 = target if camera_mode!=1 else free_position
	var bound: float = valley.half_extent-6
	pos.x = clampf(pos.x,-bound,bound)
	pos.z = clampf(pos.z,-bound,bound)
	if wide_valley:
		valley.update_stream([pos],2,parts.values().map(func(part): return part.global_position))
	# A downward ray selects a safe surface, including the cave floor.
	var query := PhysicsRayQueryParameters3D.create(pos+Vector3.UP*2,pos+Vector3.DOWN*25,1)
	var hit := get_world_3d().direct_space_state.intersect_ray(query)
	if not hit.is_empty():
		pos = hit.position+Vector3.UP*0.08
	else:
		pos = Vector3(0,valley.surface_height(0,0)+0.2,0)
	explorer_spawn = pos
	explorer = Explorer.new()
	add_child(explorer)
	explorer.global_position = pos
	pitch = clampf(pitch,-1.2,1.2)
	set_camera_mode(4)
	message("Explore a pé: direções, pulo e lanterna. As máquinas mantêm seus canais.")

func dispose_explorer() -> void:
	if is_instance_valid(explorer):
		free_position = explorer.global_position+Vector3.UP*1.55
		remove_child(explorer)
		explorer.queue_free()
	explorer = null

func leave_explorer() -> void:
	if camera_mode==4:
		set_camera_mode(1)

func request_jump() -> void:
	if is_instance_valid(explorer):
		explorer.jump_requested = true

func toggle_flashlight() -> void:
	explorer_flashlight = not explorer_flashlight
	message("Lanterna ligada." if explorer_flashlight else "Lanterna desligada.")

func step_explorer(delta: float) -> void:
	var movement := Vector3.ZERO if modal_blocked else camera_move
	if not modal_blocked:
		movement += Vector3(float(Input.is_physical_key_pressed(KEY_D))-float(Input.is_physical_key_pressed(KEY_A)),float(Input.is_physical_key_pressed(KEY_E))-float(Input.is_physical_key_pressed(KEY_Q)),float(Input.is_physical_key_pressed(KEY_S))-float(Input.is_physical_key_pressed(KEY_W)))
		if Input.is_physical_key_pressed(KEY_SPACE):
			explorer.jump_requested = true
	var basis := Basis(Vector3.UP,yaw)
	var direction := basis*Vector3(movement.x,0,movement.z)
	direction.y = movement.y
	var water: Dictionary = valley.river_sample(explorer.global_position) if is_instance_valid(valley) else {}
	explorer.step(delta,direction,world_gravity,water)
	var bound: float = valley.half_extent-1 if is_instance_valid(valley) else 95
	if explorer.global_position.y< -35 or absf(explorer.global_position.x)>bound or absf(explorer.global_position.z)>bound:
		explorer.global_position = explorer_spawn
		explorer.velocity = Vector3.ZERO
	update_camera()

func open_weather() -> void:
	property_dialog.title = "Clima e iluminação"
	clear_property_box()
	if not running:
		checkpoint()
	var picker := OptionButton.new()
	for title in Weather.NAMES:
		picker.add_item(title)
	picker.select(weather.mode)
	picker.item_selected.connect(func(v): weather.mode = v; weather.timer = 1; recovery_dirty = true)
	property_box.add_child(picker)
	property_number("Hora do dia",0,23.9,weather.hour,0.25,func(v): weather.hour = v; weather.timer = 1; recovery_dirty = true)
	property_toggle("Ciclo automático de dia e noite",weather.cycling,func(v): weather.cycling = v; recovery_dirty = true)
	property_number("Duração de um dia (min)",1,60,weather.day_minutes,1,func(v): weather.day_minutes = v; recovery_dirty = true)
	property_dialog.popup_centered()

func part_has_breakable_joint(id: int) -> bool:
	for row in joint_stress:
		if id in [row.a,row.b]:
			return true
	return false

func check_joint_strain() -> void:
	for i in range(joint_stress.size()-1,-1,-1):
		var row: Dictionary = joint_stress[i]
		if not parts.has(row.a) or not parts.has(row.b):
			continue
		var a = parts[row.a]
		var b = parts[row.b]
		var separation: Vector3 = b.to_global(row.anchor_b)-a.to_global(row.anchor_a)
		if row.edge.kind=="slider":
			var axis: Vector3 = (a.global_basis*row.axis_a).normalized()
			separation -= axis*separation.dot(axis)
		if separation.length()>float(row.distance):
			row.ticks += 1
		else:
			row.ticks = 0
		if int(row.ticks)>=3:
			break_joint_at(i)

func break_joint_at(index: int) -> void:
	if index<0 or index>=joint_stress.size():
		return
	var row: Dictionary = joint_stress[index]
	joint_stress.remove_at(index)
	var joint: Node = row.joint
	if is_instance_valid(joint):
		joints.erase(joint)
		remove_child(joint)
		joint.queue_free()
	network.links.erase(row.edge)
	joint_break_count += 1
	recovery_dirty = true
	for id in [row.a,row.b]:
		if parts.has(id):
			parts[id].set_impact_reporting(running and (destruction_enabled or part_has_breakable_joint(id)))
	message("Junta rompida por esforço/impacto.")

func excavate_voxel(point: Vector3,normal: Vector3,physical: bool) -> bool:
	if not is_instance_valid(valley):
		return false
	var result: Dictionary = valley.quarry.carve_hit(point,normal)
	if result.is_empty():
		return false
	recovery_dirty = true
	if mining_drop and parts.size()<MAX_PARTS:
		var piece = spawn("rubble",result.center)
		piece.anchored = false
		if physical and running:
			piece.set_running(true)
			piece.set_impact_reporting(destruction_enabled)
			piece.linear_velocity = normal*0.8
	return true

func release_grab() -> void:
	grab_id = -1
	if is_instance_valid(grab_button):
		grab_button.text = "Segurar"

func toggle_grab() -> void:
	if grab_id>=0:
		release_grab()
		return
	if not running or camera_mode not in [1,4]:
		message("Durante a simulação, use câmera livre ou personagem.")
		return
	var from := camera.global_position
	var direction := -camera.global_basis.z
	var ray := PhysicsRayQueryParameters3D.create(from,from+direction*5,1)
	var hit := get_world_3d().direct_space_state.intersect_ray(ray)
	if hit.is_empty() or not hit.collider is Part or hit.collider.freeze or hit.collider.mass>30:
		message("Aponte para uma peça livre de até 30 kg, a menos de 5 m.")
		return
	grab_id = hit.collider.uid
	grab_range = clampf(from.distance_to(hit.position),1.5,3.5)
	grab_button.text = "Soltar"
	message("Objeto segurado por força limitada.")

func update_grab() -> void:
	if grab_id<0:
		return
	if not parts.has(grab_id) or camera_mode not in [1,4] or modal_blocked:
		release_grab()
		return
	var part = parts[grab_id]
	var target_pos: Vector3 = camera.global_position-camera.global_basis.z*grab_range
	var offset: Vector3 = target_pos-part.global_position
	if part.freeze or offset.length()>7:
		release_grab()
		return
	var force: Vector3 = offset*part.mass*28.0-part.linear_velocity*part.mass*9.0+Vector3.UP*part.mass*world_gravity
	part.apply_central_force(force.limit_length(350))

func update_terrain_collisions() -> void:
	if not is_instance_valid(valley):
		return
	var points: Array = []
	var machines: Array = []
	var view_camera := get_viewport().get_camera_3d()
	if view_camera!=null:
		points.append(view_camera.global_position)
	points.append(target)
	if is_instance_valid(explorer):
		points.append(explorer.global_position)
		points.append(explorer.global_position+explorer.velocity*0.5)
	for part in parts.values():
		machines.append(part.global_position)
		if not part.freeze:
			machines.append(part.global_position+part.linear_velocity*0.5)
	machines.append_array(physical_ropes.points())
	machines.append_array(variable_cables.points())
	if wide_valley:
		valley.update_stream(points,2,machines)
	points.append_array(machines)
	valley.update_collision_regions(points,selective_terrain and running)
	if view_camera!=null:
		valley.update_lod(view_camera.global_position,machines+[target]+([explorer.global_position] if is_instance_valid(explorer) else []))

func expand_valley() -> void:
	if running or terrain_mode!=4 or wide_valley:
		return
	checkpoint()
	var damage: Dictionary = valley.damage.duplicate(true)
	var heights: Dictionary = valley.edits.duplicate(true)
	var voxels: Dictionary = valley.quarry.removed.duplicate(true)
	var water_state: Dictionary = valley.flood.serialize()
	wide_valley = true
	set_terrain(4,damage,heights,voxels,water_state,valley.mine_water.serialize(),valley.cave_water.serialize())
	recovery_dirty = true
	property_dialog.hide()
	message("Vale ampliado: 384 × 384 m. Setores carregados conforme a exploração.")

func set_dynamic_water(value: bool) -> void:
	dynamic_water = value
	if is_instance_valid(valley):
		valley.set_flood_enabled(value)
	recovery_dirty = true

func load_device_preferences() -> void:
	var config := ConfigFile.new()
	config.load("user://dispositivo.cfg")
	cpu_profile = clampi(int(config.get_value("desempenho","cpu",0)),0,3)
	graphics_profile = clampi(int(config.get_value("desempenho","grafico",1)),0,2)
	adaptive_graphics = bool(config.get_value("desempenho","grafico_adaptativo",OS.has_feature("mobile")))
	graphics_effective = graphics_profile
	adaptive_quality.reset(graphics_effective)
	terrain_lod = bool(config.get_value("desempenho","lod_terreno",true))
	terrain_native = bool(config.get_value("desempenho","terreno_nativo",true))
	control_scale = clampf(float(config.get_value("interface","tamanho_controle",1.0)),0.75,1.35)
	control_deadzone = clampf(float(config.get_value("interface","zona_morta",0.0)),0,0.4)
	control_alpha = clampf(float(config.get_value("interface","opacidade",1.0)),0.35,1.0)
	interface_margin = clampf(float(config.get_value("interface","margem",24.0)),16,48)

func set_cpu_profile(value: int) -> void:
	cpu_profile = clampi(value,0,3)
	var config := ConfigFile.new()
	config.load("user://dispositivo.cfg")
	config.set_value("desempenho","cpu",cpu_profile)
	config.save("user://dispositivo.cfg")
	if is_instance_valid(valley):
		valley.worker_mode = cpu_profile
	message("Perfil CPU aplicado aos próximos lotes de simulação e terreno.")

func update_safe_layout() -> void:
	if not is_instance_valid(safe_top) or not is_instance_valid(safe_bottom) or not is_instance_valid(ui_root):
		return
	var left := interface_margin
	var right := interface_margin
	var top := 8.0
	var bottom := 10.0
	if OS.has_feature("android"):
		var screen := DisplayServer.screen_get_size()
		var safe := DisplayServer.get_display_safe_area()
		var visible := get_viewport().get_visible_rect().size
		if screen.x>0 and screen.y>0 and safe.size.x>0 and safe.size.y>0:
			var ratio := visible/Vector2(screen)
			left += maxf(0,safe.position.x*ratio.x)
			right += maxf(0,(screen.x-safe.end.x)*ratio.x)
			top += maxf(0,safe.position.y*ratio.y)
			bottom += maxf(0,(screen.y-safe.end.y)*ratio.y)
	safe_top.offset_left = left
	safe_top.offset_right = -right
	safe_top.offset_top = top
	safe_top.offset_bottom = top+64
	safe_bottom.offset_left = left
	safe_bottom.offset_right = -right
	safe_bottom.offset_bottom = -bottom
	touch_panel.offset_left = left
	touch_panel.offset_right = -right
	touch_panel.offset_top = top+70
	touch_panel.offset_bottom = -bottom-160

func link_state_signature() -> int:
	var value := hash(network.links)
	for edge in network.links:
		if parts.has(edge.a) and parts.has(edge.b):
			var a = parts[edge.a]
			var b = parts[edge.b]
			value = hash([value,a.global_transform,b.global_transform,a.scale_factor,b.scale_factor,a.teeth,b.teeth])
	return value

func frame_p95() -> float:
	if frame_times.is_empty():
		return 0.0
	var sorted := frame_times.duplicate()
	sorted.sort()
	return sorted[clampi(ceili(sorted.size()*0.95)-1,0,sorted.size()-1)]

func setup_transfer(root: Control) -> void:
	transfer_dialog = AcceptDialog.new()
	transfer_dialog.title = "Compartilhar criações"
	transfer_dialog.min_size = Vector2i(540,340)
	root.add_child(transfer_dialog)
	var column := VBoxContainer.new()
	transfer_dialog.add_child(column)
	var explain := Label.new()
	explain.text = "Pacote offline: mundo completo ou montagem selecionada. Copie o texto ou salve um arquivo .msl. Importe apenas criações de pessoas de confiança."
	explain.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	column.add_child(explain)
	var actions := HBoxContainer.new()
	column.add_child(actions)
	button(actions,"Gerar mundo",prepare_transfer.bind("world"))
	button(actions,"Gerar montagem",prepare_transfer.bind("assembly"))
	button(actions,"Copiar",copy_transfer)
	button(actions,"Colar",paste_transfer)
	transfer_text = TextEdit.new()
	transfer_text.custom_minimum_size = Vector2(500,130)
	transfer_text.size_flags_vertical = Control.SIZE_EXPAND_FILL
	transfer_text.wrap_mode = TextEdit.LINE_WRAPPING_BOUNDARY
	column.add_child(transfer_text)
	var files := HBoxContainer.new()
	column.add_child(files)
	button(files,"Salvar .msl",choose_transfer_file.bind(true))
	button(files,"Abrir .msl",choose_transfer_file.bind(false))
	button(files,"Validar / importar",validate_transfer)
	transfer_status = Label.new()
	transfer_status.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	column.add_child(transfer_status)
	transfer_file = FileDialog.new()
	transfer_file.access = FileDialog.ACCESS_FILESYSTEM
	transfer_file.use_native_dialog = true
	transfer_file.add_filter("*.msl","Pacote MechanicalSandbox")
	transfer_file.file_selected.connect(transfer_file_selected)
	root.add_child(transfer_file)
	var confirm := ConfirmationDialog.new()
	confirm.name = "ConfirmarImportacao"
	confirm.title = "Importar criação"
	confirm.dialog_text = "Importar o pacote validado? Um mundo substituirá a oficina atual; uma montagem será adicionada."
	root.add_child(confirm)
	confirm.confirmed.connect(apply_transfer)

func open_transfer() -> void:
	if running:
		message("Pause a simulação antes de compartilhar.")
		return
	transfer_pending.clear()
	transfer_status.text = "Gere um pacote ou cole o conteúdo recebido."
	transfer_dialog.popup_centered()

func prepare_transfer(kind: String) -> void:
	var data := world_data() if kind=="world" else assembly_data()
	if data.is_empty():
		transfer_status.text = "Selecione uma peça da montagem."
		return
	var raw := PortableSave.encode(data,kind)
	if raw.to_utf8_buffer().size()>PortableSave.MAX_BYTES:
		transfer_status.text = "Pacote excede 4 MiB."
		return
	transfer_text.text = raw
	transfer_status.text = "Pacote gerado: %d peças, %d conexões, %.1f KiB." % [data.parts.size(),data.links.size(),raw.to_utf8_buffer().size()/1024.0]

func copy_transfer() -> void:
	if transfer_text.text.is_empty():
		return
	if transfer_text.text.to_utf8_buffer().size()>524288:
		transfer_status.text = "Pacote grande: prefira salvar arquivo."
		return
	DisplayServer.clipboard_set(transfer_text.text)
	transfer_status.text = "Pacote copiado."

func paste_transfer() -> void:
	var raw := DisplayServer.clipboard_get()
	if raw.to_utf8_buffer().size()>PortableSave.MAX_BYTES:
		transfer_status.text = "Conteúdo muito grande."
		return
	transfer_text.text = raw
	transfer_status.text = "Conteúdo recebido. Valide antes de importar."

func choose_transfer_file(save: bool) -> void:
	if save and transfer_text.text.is_empty():
		transfer_status.text = "Gere um pacote primeiro."
		return
	transfer_file.file_mode = FileDialog.FILE_MODE_SAVE_FILE if save else FileDialog.FILE_MODE_OPEN_FILE
	if save:
		transfer_file.current_file = "criacao.msl"
	transfer_file.popup_centered_ratio(0.8)

func transfer_file_selected(path: String) -> void:
	if transfer_file.file_mode==FileDialog.FILE_MODE_SAVE_FILE:
		if not path.ends_with(".msl"):
			path += ".msl"
		var decoded := PortableSave.decode(transfer_text.text)
		if not decoded.error.is_empty():
			transfer_status.text = decoded.error
			return
		transfer_status.text = "Arquivo salvo." if PortableSave.write_new(path,transfer_text.text) else "Não foi possível salvar; use outro nome ou copie o texto."
	else:
		var result := PortableSave.read_text(path)
		if not result.error.is_empty():
			transfer_status.text = result.error
			return
		transfer_text.text = result.text
		transfer_status.text = "Arquivo lido. Valide antes de importar."

func validate_transfer() -> void:
	var decoded := PortableSave.decode(transfer_text.text)
	if not decoded.error.is_empty():
		transfer_status.text = decoded.error
		return
	if decoded.kind=="assembly" and parts.size()+decoded.data.parts.size()>MAX_PARTS:
		transfer_status.text = "A montagem excederia o limite de peças."
		return
	transfer_pending = decoded
	transfer_status.text = "Válido: %d peças e %d conexões." % [decoded.data.parts.size(),decoded.data.links.size()]
	var confirm: ConfirmationDialog = ui_root.get_node("ConfirmarImportacao")
	confirm.popup_centered()

func apply_transfer() -> void:
	if transfer_pending.is_empty() or running:
		return
	var data: Dictionary = transfer_pending.data
	if transfer_pending.kind=="world":
		checkpoint()
		restore_world(data)
	else:
		insert_assembly_data(data)
	transfer_pending.clear()
	transfer_dialog.hide()

func update_quarry_collapse() -> void:
	var fallen: Array = valley.quarry.collapse_step(3)
	if fallen.is_empty():
		return
	# Remove the old collision before releasing physical fragments.
	valley.quarry.flush(18)
	for position in fallen:
		collapsed_cells += 1
		if mining_drop and parts.size()<MAX_PARTS:
			var piece = spawn("rubble",position)
			piece.anchored = false
			piece.apply_scale(2.5)
			piece.set_running(true)
			piece.set_impact_reporting(destruction_enabled)
		else:
			destruction.burst(self,position,Color("#77746d"),Vector3.ZERO)
	recovery_dirty = true

func update_water_pumps(delta: float) -> void:
	var intakes := {}
	var outlets := {}
	for edge in network.links:
		if edge.kind=="water_intake":
			intakes[edge.a] = edge.b
		elif edge.kind=="water_outlet":
			outlets[edge.a] = edge.b
	for pump in parts.values():
		if pump.kind!="water_pump":
			continue
		pump.pump_measured = 0.0
		if not pump.enabled or pump.rpm<=0.1 or pump.available_torque<=0 or not intakes.has(pump.uid) or not outlets.has(pump.uid):
			continue
		var intake: Vector3 = parts[intakes[pump.uid]].global_position
		var outlet: Vector3 = parts[outlets[pump.uid]].global_position
		if pump.global_position.distance_to(intake)>50 or pump.global_position.distance_to(outlet)>50:
			continue
		var water: Dictionary = valley.river_sample(intake)
		if water.is_empty() or intake.y>float(water.level):
			continue
		var head := maxf(0.5,outlet.y-float(water.level)+0.5)
		if head>pump.pump_head:
			continue
		var watts: float = pump.available_torque*absf(pump.rpm)*TAU/60.0
		var rate: float = minf(pump.pump_rate*clampf(pump.rpm/120.0,0,2),watts*0.65/(1000.0*maxf(world_gravity,0.1)*head))
		var moved: float = valley.pump_transfer(intake,outlet,rate*delta)
		pump.pump_measured = moved/maxf(delta,0.001)
		if moved>0:
			pump.delivered_torque = minf(pump.available_torque,pump.pump_measured*1000*maxf(world_gravity,0.1)*head/(0.65*maxf(pump.rpm*TAU/60.0,0.01)))
			recovery_dirty = true

func water_pump_demo() -> void:
	clear_world()
	wide_valley = false
	dynamic_water = true
	set_terrain(4)
	valley.sculpt(Vector3(0,0,0),5,-2)
	valley.flush_edits(16)
	var battery = spawn("battery",Vector3(-8,1.5,1))
	battery.capacity = 1000000
	battery.charge = battery.capacity
	var motor = spawn("motor",Vector3(-6,1.5,1))
	motor.target_rpm = 300
	motor.motor_torque = 250
	var pump = spawn("water_pump",Vector3(-4,1.5,1))
	pump.pump_rate = 0.8
	var intake = spawn("water_port",Vector3(-27,-1,0))
	var outlet = spawn("water_port",Vector3(1,0,1))
	for part in [battery,motor,pump,intake,outlet]:
		part.anchored = true
	network.connect_parts(battery,motor,"wire")
	network.connect_parts(motor,pump,"shaft")
	network.connect_parts(pump,intake,"water_intake")
	network.connect_parts(pump,outlet,"water_outlet")
	target = Vector3(-13,0.3,0)
	distance = 33
	update_camera()
	select_part(pump)
	message("Simule para bombear água do rio. Selecione a bomba para ver a vazão.")

func rope_demo() -> void:
	clear_world()
	set_terrain(0)
	var anchor = spawn("block",Vector3(0,5,0))
	anchor.anchored = true
	var weight = spawn("weight",Vector3(3,4.6,0))
	weight.anchored = false
	weight.mass = 2
	network.connect_parts(anchor,weight,"physical_rope")
	target = Vector3(1.5,2.8,0)
	distance = 11
	update_camera()
	select_part(weight)
	message("Simule para observar o pêndulo. A corda física possui segmentos com colisão.")

func benchmark_demo() -> void:
	clear_world()
	set_terrain(0)
	destruction_enabled = false
	water_enabled = false
	wind = Vector3.ZERO
	world_gravity = 9.8
	for y in 4:
		for x in 5:
			for z in 5:
				var part = spawn("block",Vector3((x-2)*1.2,0.65+y*1.3,(z-2)*1.2))
				part.anchored = false
	target = Vector3(0,2.2,0)
	yaw = 0.65
	pitch = 0.72
	distance = 15
	update_camera()
	message("100 blocos livres. Simule e inicie o benchmark em Ajustes.")

func record_solver_benchmark(index: int,usec: int,backend: String) -> void:
	benchmark_solver_total[index] += usec
	benchmark_solver_count[index] += 1
	if backend=="C++":
		benchmark_solver_native[index] += 1

func start_benchmark() -> void:
	if not running:
		message("Inicie a simulação antes do benchmark.")
		return
	if benchmark_active:
		message("Benchmark já está sendo medido.")
		return
	benchmark_frames.clear()
	benchmark_elapsed = 0
	benchmark_physics = 0
	benchmark_ticks = 0
	benchmark_solver_total.fill(0)
	benchmark_solver_count.fill(0)
	benchmark_solver_native.fill(0)
	benchmark_context = {"versao":str(ProjectSettings.get_setting("application/config/version")),
		"plataforma":OS.get_name(),"processadores_logicos":OS.get_processor_count(),
		"perfil_cpu":cpu_profile,"perfil_grafico":graphics_profile,"grafico_efetivo":graphics_effective,"grafico_adaptativo":adaptive_graphics,"lod_terreno":terrain_lod,"terreno_nativo":terrain_native,"extensao_nativa":ClassDB.class_exists("MSLTerrain"),"limite_fps":Engine.max_fps,"pecas":parts.size(),"conexoes":network.links.size(),
		"terreno":terrain_mode,"vale_ampliado":wide_valley,"agua_dinamica":dynamic_water,"destruicao":destruction_enabled,
		"viewport":[get_viewport().get_visible_rect().size.x,get_viewport().get_visible_rect().size.y]}
	benchmark_active = true
	adaptive_quality.reset_samples()
	message("Benchmark iniciado: 20 s. Qualidade adaptativa congelada; mantenha a câmera e os ajustes constantes.")

func finish_benchmark() -> void:
	benchmark_active = false
	if benchmark_frames.is_empty():
		return
	var sorted := benchmark_frames.duplicate()
	sorted.sort()
	var average := benchmark_elapsed*1000.0/benchmark_frames.size()
	benchmark_report = benchmark_context.duplicate(true)
	benchmark_report.merge({"duracao_s":benchmark_elapsed,"quadros":benchmark_frames.size(),"fps_medio":1000.0/maxf(average,0.001),
		"quadro_medio_ms":average,"quadro_p95_ms":sorted[clampi(ceili(sorted.size()*0.95)-1,0,sorted.size()-1)],
		"quadro_max_ms":sorted.back(),"scripts_fisicos_ms":benchmark_physics/maxi(1,benchmark_ticks)/1000.0,
		"memoria_estatica_mib":Performance.get_monitor(Performance.MEMORY_STATIC)/1048576.0,
		"setores":valley.sector_count if is_instance_valid(valley) else 0},true)
	var solver_report := {}
	for i in BENCHMARK_SOLVERS.size():
		solver_report[BENCHMARK_SOLVERS[i]] = {"passos":benchmark_solver_count[i],
			"passos_cpp":benchmark_solver_native[i],
			"media_ms":float(benchmark_solver_total[i])/maxi(1,benchmark_solver_count[i])/1000.0}
	benchmark_report["solvers"] = solver_report
	message("Benchmark concluído. Veja Ajustes → Último benchmark.")

func open_benchmark_report() -> void:
	if benchmark_report.is_empty():
		message("Nenhuma medição concluída nesta sessão.")
		return
	clear_property_box()
	property_dialog.title = "Resultado do benchmark"
	var report := TextEdit.new()
	report.editable = false
	report.custom_minimum_size = Vector2(420,220)
	report.text = JSON.stringify(benchmark_report,"  ")
	property_box.add_child(report)
	button(property_box,"Copiar resultado",func(): DisplayServer.clipboard_set(JSON.stringify(benchmark_report,"  ")))
	property_dialog.popup_centered()

func set_underground_water(value: bool) -> void:
	underground_water = value
	if is_instance_valid(valley):
		valley.set_underground(value)
	recovery_dirty = true

func graphics_foliage_range() -> float:
	return [40.0,80.0,160.0][graphics_effective]

func apply_graphics() -> void:
	sun_light.shadow_enabled = graphics_effective==2
	get_viewport().msaa_3d = Viewport.MSAA_2X if graphics_effective==2 else Viewport.MSAA_DISABLED
	weather.set_rain_detail([0,80,160][graphics_effective])
	if is_instance_valid(valley):
		valley.set_foliage_range(graphics_foliage_range())
		valley.configure_lod(terrain_lod,graphics_lod_distance())

func set_graphics_profile(value: int) -> void:
	graphics_profile = clampi(value,0,2)
	graphics_effective = graphics_profile
	adaptive_quality.reset(graphics_effective)
	var config := ConfigFile.new()
	config.load("user://dispositivo.cfg")
	config.set_value("desempenho","grafico",graphics_profile)
	config.save("user://dispositivo.cfg")
	apply_graphics()
	message("Perfil gráfico aplicado. Física e CPU não foram alteradas.")

func set_adaptive_graphics(value: bool) -> void:
	adaptive_graphics = value
	graphics_effective = graphics_profile
	adaptive_quality.reset(graphics_effective)
	var config := ConfigFile.new()
	config.load("user://dispositivo.cfg")
	config.set_value("desempenho","grafico_adaptativo",value)
	config.save("user://dispositivo.cfg")
	apply_graphics()
	message("Qualidade adaptativa "+("ativada." if value else "desativada."))

func apply_device_style() -> void:
	apply_graphics()
	touch_panel.set_device_style(control_scale,control_deadzone,control_alpha)
	update_safe_layout()

func save_touch_style() -> void:
	var config := ConfigFile.new()
	config.load("user://dispositivo.cfg")
	config.set_value("interface","tamanho_controle",control_scale)
	config.set_value("interface","zona_morta",control_deadzone)
	config.set_value("interface","opacidade",control_alpha)
	config.set_value("interface","margem",interface_margin)
	config.save("user://dispositivo.cfg")
	touch_panel.set_device_style(control_scale,control_deadzone,control_alpha)
	update_safe_layout()

func open_touch_style() -> void:
	clear_property_box()
	property_dialog.title = "Ergonomia dos controles"
	var help := Label.new()
	help.text = "Preferências deste aparelho. O layout e os canais da montagem permanecem independentes."
	help.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	property_box.add_child(help)
	property_number("Tamanho dos controles (×)",0.75,1.35,control_scale,0.05,func(v): control_scale = v; save_touch_style())
	property_number("Zona morta dos joysticks",0,0.4,control_deadzone,0.02,func(v): control_deadzone = v; save_touch_style())
	property_number("Opacidade",0.35,1,control_alpha,0.05,func(v): control_alpha = v; save_touch_style())
	property_number("Margem lateral adicional (unidades)",16,48,interface_margin,2,func(v): interface_margin = v; save_touch_style())
	button(property_box,"Restaurar preferências",func():
		control_scale = 1
		control_deadzone = 0
		control_alpha = 1
		interface_margin = 24
		save_touch_style()
		open_touch_style())
	property_dialog.popup_centered()

func edit_cable(index: int) -> void:
	if running or index<0 or index>=network.links.size():
		return
	checkpoint()
	var edge: Dictionary = network.links[index]
	var a = parts[edge.a]
	var b = parts[edge.b]
	clear_property_box()
	property_dialog.title = LINK_NAMES[edge.kind]
	if edge.kind=="physical_rope":
		var distance: float = a.global_position.distance_to(b.global_position)
		var settings := PhysicalRope.sanitize(edge.get("rope",{}),distance)
		edge.rope = settings
		property_number("Comprimento (m)",maxf(0.5,distance),maxf(18,distance),maxf(distance,float(edge.length)),0.1,func(v): edge.length = v)
		property_number("Segmentos",3,12,settings.segments,1,func(v): settings.segments = int(v))
		property_number("Raio (m)",0.025,0.12,settings.radius,0.005,func(v): settings.radius = v)
		property_number("Massa linear (kg/m)",0.05,0.8,settings.density,0.05,func(v): settings.density = v)
		property_toggle("Colisões entre cordas / segmentos não adjacentes",settings.self_collision,func(v): settings.self_collision = v)
	else:
		var route: Array = network.cable_route(a,b,parts)
		var length: float = network.route_length(route)
		var info := Label.new()
		info.text = "Rota: %.2f m, %d polias-guia. As guias seguem a ordem de conexão." % [length,route.size()-2]
		info.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
		property_box.add_child(info)
		property_number("Comprimento livre (m)",a.cable_min,a.cable_max,clampf(float(edge.length),a.cable_min,a.cable_max),0.1,func(v): edge.length = v; edge.route_pending = false)
		button(property_box,"Ajustar ao comprimento da rota",func(): edge.length = clampf(length,a.cable_min,a.cable_max); edge.route_pending = false; message("Comprimento ajustado."))
		var settings := VariableCable.sanitize(edge.get("cable",{}))
		edge.cable = settings
		property_toggle("Cabo segmentado variável (experimental)",bool(edge.get("segmented",false)),func(v): edge.segmented = v; recovery_dirty = true)
		property_number("Nós físicos",3,12,settings.nodes,1,func(v): settings.nodes = int(v); recovery_dirty = true)
		property_number("Raio do cabo (m)",0.025,0.09,settings.radius,0.005,func(v): settings.radius = v; recovery_dirty = true)
		var warning := Label.new()
		warning.text = "Até dois cabos segmentados ativos, distância inicial 0,5–12 m, sem polias-guia. Quando incompatível, usa o cabo ideal original. Os vãos são elásticos e apenas os nós possuem colisão."
		warning.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
		property_box.add_child(warning)
	button(property_box,"Voltar às conexões",open_joint_picker)
	property_dialog.popup_centered()

func graphics_lod_distance() -> float:
	return [48.0,72.0,120.0][graphics_effective]

func set_terrain_lod(value: bool) -> void:
	terrain_lod = value
	var config := ConfigFile.new()
	config.load("user://dispositivo.cfg")
	config.set_value("desempenho","lod_terreno",terrain_lod)
	config.save("user://dispositivo.cfg")
	if is_instance_valid(valley):
		valley.configure_lod(value,graphics_lod_distance())

func select_ids(ids: Array,reference: int) -> void:
	select_part(null)
	multi_mode = ids.size()>1
	tool = "select"
	link_start = null
	for id in ids:
		if parts.has(id):
			selection_ids[id] = true
			parts[id].highlight.visible = true
	selected = parts.get(reference)
	if selected==null and not selection_ids.is_empty():
		selected = parts[selection_ids.keys()[0]]
	refresh_ui()

func select_connected(mechanical_only: bool) -> void:
	if running or selected==null:
		return
	var reference: int = selected.uid
	var ids := network.connected_ids([reference],mechanical_only)
	select_ids(ids.keys(),reference)
	message("%d peças selecionadas." % selection_ids.size())

func snap_group() -> void:
	if running or selected==null or snap_step<=0:
		message("Ative o encaixe em grade.")
		return
	var step := Vector3.ONE*snap_step
	var origin: Vector3 = selected.position
	move_selected(origin.snapped(step)-origin)
	update_terrain_collisions()
	open_group_move()

func confirm_align(axis: int) -> void:
	if running or selected==null:
		return
	# Alignment changes relative positions, unlike ordinary group translation.
	var dialog := ConfirmationDialog.new()
	dialog.title = "Alinhar centros"
	dialog.dialog_text = "Alinhar as peças no eixo "+["X","Y","Z"][axis]+"? As posições relativas e comprimentos de conexões podem mudar."
	ui_root.add_child(dialog)
	dialog.confirmed.connect(func(): align_group(axis); dialog.queue_free(); open_group_move())
	dialog.canceled.connect(dialog.queue_free)
	dialog.popup_centered()

func align_group(axis: int) -> void:
	if running or selected==null or axis<0 or axis>2:
		return
	checkpoint()
	var coordinate: float = selected.position[axis]
	for id in selection_ids:
		if parts.has(id):
			var pos: Vector3 = parts[id].position
			pos[axis] = coordinate
			parts[id].position = pos
	update_terrain_collisions()

func confirm_disconnect_selected() -> void:
	if running or selected==null:
		return
	var dialog := ConfirmationDialog.new()
	dialog.title = "Remover conexões"
	dialog.dialog_text = "Remover todas as conexões da peça selecionada? As outras peças serão mantidas."
	ui_root.add_child(dialog)
	dialog.confirmed.connect(func(): disconnect_selected(); dialog.queue_free())
	dialog.canceled.connect(dialog.queue_free)
	dialog.popup_centered()

func open_connection_manager() -> void:
	if running or selected==null:
		return
	clear_property_box()
	property_dialog.title = "Conexões da peça"
	var heading := Label.new()
	heading.text = "#%d • %s" % [selected.uid,Catalog.ITEMS[selected.kind].name]
	heading.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	property_box.add_child(heading)
	var count := 0
	for i in network.links.size():
		var edge: Dictionary = network.links[i]
		if selected.uid not in [edge.a,edge.b]:
			continue
		var other: int = int(edge.b if edge.a==selected.uid else edge.a)
		if not parts.has(other):
			continue
		count += 1
		var label := "%s %s #%d %s" % [LINK_NAMES[edge.kind],"→" if edge.a==selected.uid else "←",other,Catalog.ITEMS[parts[other].kind].name]
		button(property_box,label,open_connection_detail.bind(i))
	if count==0:
		var empty := Label.new()
		empty.text = "Nenhuma conexão. Use o modo conectar para adicionar."
		empty.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
		property_box.add_child(empty)
	button(property_box,"Adicionar conexão",open_connection_picker)
	property_dialog.popup_centered()

func open_connection_detail(index: int) -> void:
	if running or selected==null or index<0 or index>=network.links.size():
		return
	var edge: Dictionary = network.links[index]
	clear_property_box()
	property_dialog.title = LINK_NAMES[edge.kind]
	var summary := Label.new()
	summary.text = "#%d %s → #%d %s" % [edge.a,Catalog.ITEMS[parts[edge.a].kind].name,edge.b,Catalog.ITEMS[parts[edge.b].kind].name]
	summary.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	property_box.add_child(summary)
	var other: int = edge.b if edge.a==selected.uid else edge.a
	button(property_box,"Selecionar e focar outra peça",func():
		select_ids([other],other)
		focus_selected()
		open_connection_manager())
	if edge.kind in JointSettings.KINDS:
		button(property_box,"Configurar junta",edit_joint.bind(index))
	elif edge.kind in ["physical_rope","winch_cable"]:
		button(property_box,"Configurar cabo",edit_cable.bind(index))
	elif edge.kind=="suspension":
		property_number("Comprimento de repouso (m)",0.25,2.5,float(edge.length),0.05,func(v): checkpoint(); edge.length = v)
	elif edge.kind in ["rope","spring","damper","actuator"]:
		property_number("Comprimento de repouso (m)",0.25,100,float(edge.length),0.05,func(v): checkpoint(); edge.length = v)
	elif edge.kind=="winch_guide":
		button(property_box,"Antecipar polia na rota",reorder_guide.bind(index,-1))
		button(property_box,"Adiar polia na rota",reorder_guide.bind(index,1))
	button(property_box,"Remover somente esta conexão",remove_connection_at.bind(index))
	button(property_box,"Voltar à lista",open_connection_manager)
	property_dialog.popup_centered()

func reorder_guide(index: int,direction: int) -> void:
	if running:
		return
	checkpoint()
	if network.move_guide(index,direction):
		message("Ordem das guias alterada.")
	else:
		message("A polia já está no limite da rota.")
	open_connection_manager()

func remove_connection_at(index: int) -> void:
	if running or index<0 or index>=network.links.size():
		return
	checkpoint()
	if network.remove_connection(index):
		link_start = null
		message("Conexão removida; demais conexões preservadas.")
	open_connection_manager()

func refresh_library_preview() -> void:
	library_dialog.get_ok_button().disabled = true
	if library_list.selected<0:
		library_preview.text = "Nenhuma criação salva nesta biblioteca."
		return
	var path := save_directory.path_join(library_list.get_item_text(library_list.selected)+".json")
	var result := PortableSave.read_text(path)
	if not result.error.is_empty():
		library_preview.text = result.error
		return
	var data = JSON.parse_string(result.text)
	var error := PortableSave.validate(data)
	if not error.is_empty():
		library_preview.text = "Não será aberto: "+error
		return
	if library_mode=="assembly_load" and data.parts.is_empty():
		library_preview.text = "Montagem vazia."
		return
	var text := "%d peças • %d conexões • %.1f KiB" % [data.parts.size(),data.links.size(),result.text.to_utf8_buffer().size()/1024.0]
	if library_mode=="load":
		text += "\nAmbiente: "+TestTerrain.NAMES[clampi(int(data.get("terrain",0)),0,TestTerrain.NAMES.size()-1)]
		if bool(data.get("wide_valley",false)):
			text += " (ampliado)"
		text += "\nAbrir substitui a oficina atual."
	else:
		text += "\nInserir adiciona a montagem à oficina atual."
		if parts.size()+data.parts.size()>MAX_PARTS:
			library_preview.text = text+"\nLimite de peças excedido."
			return
	library_preview.text = text
	library_dialog.get_ok_button().disabled = false

func cave_drain_demo() -> void:
	clear_world()
	wide_valley = false
	dynamic_water = true
	underground_water = true
	rain_accumulation = false
	set_terrain(4)
	valley.sculpt(Vector3(4,0,0),4,-2)
	valley.flush_edits(16)
	for x in range(30,50,2):
		for z in [-3,-1,1,3]:
			valley.cave_water.add(Vector3(x+1,0,z),3.0)
	valley.cave_water.rebuild()
	var battery = spawn("battery",Vector3(10,1.5,1))
	battery.capacity = 1000000
	battery.charge = battery.capacity
	var motor = spawn("motor",Vector3(12,1.5,1))
	motor.target_rpm = 300
	motor.motor_torque = 250
	var pump = spawn("water_pump",Vector3(14,1.5,1))
	pump.pump_rate = 0.8
	var intake = spawn("water_port",Vector3(39,0.1,1))
	var outlet = spawn("water_port",Vector3(5,0,1))
	for part in [battery,motor,pump,intake,outlet]:
		part.anchored = true
	network.connect_parts(battery,motor,"wire")
	network.connect_parts(motor,pump,"shaft")
	network.connect_parts(pump,intake,"water_intake")
	network.connect_parts(pump,outlet,"water_outlet")
	target = Vector3(23,1,0)
	distance = 36
	update_camera()
	select_part(pump)
	message("Caverna inundada. Simule para drenar pela bomba ambiental.")

func update_sensors(delta: float) -> void:
	for part in parts.values():
		if not part.kind in Catalog.EXTRA_SENSORS:
			continue
		var depth := 0.0
		if part.kind=="water_sensor":
			if terrain_mode==4 and is_instance_valid(valley):
				var sample: Dictionary = valley.river_sample(part.global_position)
				if not sample.is_empty():
					depth = maxf(0,float(sample.level)-part.global_position.y)
			elif water_enabled:
				depth = maxf(0,1.0-part.global_position.y)
		part.sample_sensor(delta,depth)

func suspension_demo() -> void:
	clear_world()
	set_terrain(1)
	var chassis = spawn("block",Vector3(-4,1.25,0))
	chassis.apply_dimensions(Vector3(3,0.5,1.5))
	chassis.mass = 12
	chassis.part_name = "Chassi suspenso"
	var battery = spawn("battery",Vector3(-4,1.8,0))
	battery.anchored = false
	network.connect_parts(chassis,battery,"weld")
	for side in [-1,1]:
		var motor = spawn("motor",Vector3(-4,1.75,float(side)*0.60))
		motor.anchored = false
		motor.channel = 2 if side<0 else 4
		motor.target_rpm = 65
		motor.motor_torque = 18
		network.connect_parts(chassis,motor,"weld")
		network.connect_parts(battery,motor,"wire")
		for front in [-1,1]:
			var x := -4+float(front)*1.04
			var z := float(side)*0.94
			var strut = spawn("strut",Vector3(x,1.15,z))
			strut.anchored = false
			strut.spring_rate = 450
			strut.damping = 32
			strut.suspension_travel = 0.30
			network.connect_parts(chassis,strut,"weld")
			var hub = spawn("wheel_hub",Vector3(x,0.57,z))
			hub.anchored = false
			network.connect_parts(strut,hub,"suspension")
			var wheel = spawn("wheel",Vector3(x,0.57,z+float(side)*0.26))
			wheel.anchored = false
			wheel.surface_friction = 1.0
			wheel.apply_surface()
			network.connect_parts(motor,wheel,"shaft")
			network.connect_parts(hub,wheel,"hinge")
			var pivot: Vector3 = hub.to_local(wheel.global_position)
			network.links.back().joint = {"custom":true,"pivot":[pivot.x,pivot.y,pivot.z],"axis":2,"limited":false,"exclude_collision":true}
	panel_config = ControlPanel.defaults()
	panel_config[1].name = "Tração E"
	panel_config[3].name = "Tração D"
	for i in [1,3]:
		panel_config[i].mode = 1
	touch_panel_enabled = true
	rebuild_panel()
	target = Vector3(-4,1,0)
	distance = 10
	update_camera()
	select_part(chassis)
	message("Veículo com suspensão: controle os dois lados para atravessar os obstáculos.")

func sensor_demo() -> void:
	clear_world()
	set_terrain(0)
	var body = spawn("weight",Vector3(0,5,0))
	body.anchored = false
	for i in 3:
		var kind: String = Catalog.EXTRA_SENSORS[i]
		var sensor = spawn(kind,Vector3(-0.6+i*0.6,5.55,0))
		sensor.anchored = false
		network.connect_parts(body,sensor,"weld")
		var display = spawn("display",Vector3(-1.8+i*1.8,1.2,3))
		display.anchored = true
		network.connect_parts(sensor,display,"signal")
	target = Vector3(0,2.8,0)
	distance = 12
	update_camera()
	select_part(body)
	message("Inicie a simulação e acompanhe as leituras durante a queda.")

func set_native_terrain(value: bool) -> void:
	terrain_native = value
	var config := ConfigFile.new()
	config.load("user://dispositivo.cfg")
	config.set_value("desempenho","terreno_nativo",terrain_native)
	config.save("user://dispositivo.cfg")
	if is_instance_valid(valley):
		valley.native_terrain_enabled = value
		# Discard cached or in-flight geometry computed by the previous backend.
		valley.terrain_revision += 1
		valley.prefetch_cache.clear()
	message("Backend dos próximos lotes: "+("C++ (com fallback)" if value else "GDScript"))
