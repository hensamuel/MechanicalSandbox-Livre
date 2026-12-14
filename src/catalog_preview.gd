extends SubViewportContainer
const Part = preload("res://src/part.gd")
var viewport_3d: SubViewport
var model: Node3D
var camera: Camera3D
var angle := 0.0
var distance := 3.0

func _ready() -> void:
	custom_minimum_size = Vector2(220,180)
	stretch = true
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	viewport_3d = SubViewport.new()
	viewport_3d.size = Vector2i(220,180)
	viewport_3d.own_world_3d = true
	viewport_3d.render_target_update_mode = SubViewport.UPDATE_WHEN_VISIBLE
	add_child(viewport_3d)
	var env := WorldEnvironment.new()
	env.environment = Environment.new()
	env.environment.background_mode = Environment.BG_COLOR
	env.environment.background_color = Color("#1e2531")
	env.environment.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	env.environment.ambient_light_color = Color("#dce7ff")
	env.environment.ambient_light_energy = 0.9
	viewport_3d.add_child(env)
	var light := DirectionalLight3D.new()
	light.rotation_degrees = Vector3(-50,-40,0)
	light.shadow_enabled = false
	viewport_3d.add_child(light)
	camera = Camera3D.new()
	camera.fov = 40
	viewport_3d.add_child(camera)
	camera.current = true

func show_piece(kind: String,teeth: int = 12) -> void:
	if not is_instance_valid(viewport_3d):
		return
	if is_instance_valid(model):
		viewport_3d.remove_child(model)
		model.queue_free()
	var part = Part.new()
	part.setup(-1,kind,teeth)
	part.collision_layer = 0
	part.collision_mask = 0
	viewport_3d.add_child(part)
	model = part
	distance = maxf(1.4,part.placement_half(Vector3.RIGHT)*4.5)
	distance = maxf(distance,part.placement_half(Vector3.UP)*4.5)
	distance = maxf(distance,part.placement_half(Vector3.BACK)*4.5)
	angle = 0.65
	update_view()

func update_view() -> void:
	camera.position = Vector3(sin(angle),0.6,cos(angle)).normalized()*distance
	camera.look_at(Vector3.ZERO)

func _process(delta: float) -> void:
	if is_visible_in_tree() and is_instance_valid(model):
		angle = fposmod(angle+delta*0.45,TAU)
		update_view()
