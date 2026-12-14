extends Control
## Handles projected from world axes; touch picking is independent of physics.
const AXES = [Vector3.RIGHT,Vector3.UP,Vector3.BACK]
const COLORS = [Color("#eb7878"),Color("#78c99e"),Color("#77a9ee")]
var endpoints: Array[Vector2] = []
var origin := Vector2.ZERO
var world_length := 1.0
var active_axis := -1
var rotation_mode := false

func _ready() -> void:
	mouse_filter = Control.MOUSE_FILTER_IGNORE

func update_projection(camera: Camera3D,pivot: Vector3,active: bool,rotate: bool) -> void:
	visible = active and not camera.is_position_behind(pivot)
	rotation_mode = rotate
	endpoints.clear()
	if not visible:
		queue_redraw()
		return
	origin = camera.unproject_position(pivot)
	world_length = clampf(camera.global_position.distance_to(pivot)*0.15,0.6,6.0)
	if camera.projection==Camera3D.PROJECTION_ORTHOGONAL:
		world_length = camera.size*0.16
	for axis in AXES:
		endpoints.append(camera.unproject_position(pivot+axis*world_length))
	queue_redraw()

func pick(pos: Vector2) -> int:
	if not visible:
		return -1
	var best := 24.0
	var selected := -1
	for i in endpoints.size():
		if endpoints[i].distance_to(origin)<18:
			continue
		var d := endpoints[i].distance_to(pos)
		if d<best:
			best = d
			selected = i
	return selected

func project_drag(axis: int,delta: Vector2) -> float:
	if axis<0 or axis>=endpoints.size():
		return 0.0
	var line := endpoints[axis]-origin
	if line.length()<18:
		return 0.0
	return delta.dot(line.normalized())/line.length()*world_length

func _draw() -> void:
	if not visible:
		return
	var font := ThemeDB.fallback_font
	for i in endpoints.size():
		var point := endpoints[i]
		if point.distance_to(origin)<18:
			continue
		var color: Color = COLORS[i]
		draw_line(origin,point,Color(0.04,0.06,0.09,0.85),7,true)
		draw_line(origin,point,color,3,true)
		draw_circle(point,13,Color(0.08,0.11,0.16,0.94))
		draw_arc(point,13,0,TAU,24,color,3 if i==active_axis else 1.5,true)
		draw_string(font,point+Vector2(-12,5),["X","Y","Z"][i],HORIZONTAL_ALIGNMENT_CENTER,24,14,color)
	draw_circle(origin,4,Color.WHITE)
	if rotation_mode:
		draw_string(font,origin+Vector2(-45,24),"GIRAR",HORIZONTAL_ALIGNMENT_CENTER,90,12,Color.WHITE)
