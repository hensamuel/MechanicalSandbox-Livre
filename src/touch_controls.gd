extends Control
signal channel_changed(index: int, value: float)
signal layout_changed
var layout: Array = []
var configs: Array = []
var owners := {}
var editing := false
var active := false
var blocked := false
var selected := -1
var size_multiplier := 1.0
var deadzone := 0.0
var control_opacity := 1.0

static func defaults() -> Array:
	return [{"x":0.13,"y":0.76,"size":0.40},{"x":0.87,"y":0.76,"size":0.40},{"x":0.08,"y":0.20,"size":0.22},{"x":0.26,"y":0.20,"size":0.22},{"x":0.74,"y":0.20,"size":0.22},{"x":0.92,"y":0.20,"size":0.22}]

static func sanitize(raw) -> Array:
	var result := defaults()
	if raw is Array:
		for i in mini(raw.size(),result.size()):
			if raw[i] is Dictionary:
				for key in ["x","y","size"]:
					result[i][key] = clampf(float(raw[i].get(key,result[i][key])),0.14 if key=="size" else 0.0,0.48 if key=="size" else 1.0)
	return result

func _ready() -> void:
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	resized.connect(queue_redraw)

func configure(rows: Array, placement: Array) -> void:
	release_all()
	configs = rows
	layout = sanitize(placement)
	queue_redraw()

func set_active(value: bool, edit: bool) -> void:
	if active != value or editing != edit:
		release_all()
	active = value
	editing = edit
	visible = value
	queue_redraw()

func radius_at(i: int) -> float:
	return clampf(minf(size.x,size.y)*float(layout[i].size)*0.5*size_multiplier,24,maxf(24,minf(size.x,size.y)*0.24))

func center_at(i: int) -> Vector2:
	var r := radius_at(i)
	return Vector2(lerpf(r,maxf(r,size.x-r),float(layout[i].x)),lerpf(r,maxf(r,size.y-r),float(layout[i].y)))

func pick(pos: Vector2) -> int:
	if active:
		for i in range(layout.size()-1,-1,-1):
			if pos.distance_to(center_at(i))<=radius_at(i):
				return i
	return -1

func contains_screen(pos: Vector2) -> bool:
	return pick(get_global_transform_with_canvas().affine_inverse()*pos)>=0

func _input(event: InputEvent) -> void:
	if not active or blocked:
		return
	if event is InputEventScreenTouch:
		var pos: Vector2 = get_global_transform_with_canvas().affine_inverse()*event.position
		if event.pressed:
			if begin_touch(event.index,pos):
				get_viewport().set_input_as_handled()
		elif owners.has(event.index):
			end_touch(event.index)
			get_viewport().set_input_as_handled()
	elif event is InputEventScreenDrag and owners.has(event.index):
		move_touch(event.index,get_global_transform_with_canvas().affine_inverse()*event.position)
		get_viewport().set_input_as_handled()

func begin_touch(id: int,pos: Vector2) -> bool:
	var i := pick(pos)
	if i<0 or owners.values().has(i):
		return false
	owners[id] = i
	selected = i
	if not editing and i>=2 and int(configs[i+2].mode)>=3:
		var row: Dictionary = configs[i+2]
		send(i+2,float(row.min) if int(row.mode)==4 and is_equal_approx(float(row.value),float(row.max)) else float(row.max))
	else:
		move_touch(id,pos)
	return true

func move_touch(id: int,pos: Vector2) -> void:
	if not owners.has(id):
		return
	var i: int = owners[id]
	var r := radius_at(i)
	if editing:
		layout[i].x = clampf((pos.x-r)/maxf(1,size.x-r*2),0,1)
		layout[i].y = clampf((pos.y-r)/maxf(1,size.y-r*2),0,1)
		layout_changed.emit()
	elif i<2:
		var axis := filter_axis(((pos-center_at(i))/r).limit_length(),deadzone)
		send_axis(i*2,axis.x)
		send_axis(i*2+1,-axis.y)
	elif int(configs[i+2].mode)<3:
		send_axis(i+2,clampf((center_at(i).y-pos.y)/r,-1,1))
	queue_redraw()

func send_axis(channel: int,axis: float) -> void:
	var row: Dictionary = configs[channel]
	var rest := float(row.rest)
	send(channel,lerpf(rest,float(row.max),axis) if axis>=0 else lerpf(rest,float(row.min),-axis))

func send(channel: int,value: float) -> void:
	channel_changed.emit(channel,value)
	queue_redraw()

func end_touch(id: int) -> void:
	if not owners.has(id):
		return
	var i: int = owners[id]
	owners.erase(id)
	if not editing:
		if i<2:
			send(i*2,float(configs[i*2].rest))
			send(i*2+1,float(configs[i*2+1].rest))
		elif int(configs[i+2].mode) in [1,3]:
			send(i+2,float(configs[i+2].rest))
	queue_redraw()

func release_all() -> void:
	for id in owners.keys():
		end_touch(id)

func resize_selected(amount: float) -> void:
	if selected>=0:
		layout[selected].size = clampf(float(layout[selected].size)+amount,0.14,0.48)
		layout_changed.emit()
		queue_redraw()

func axis_value(i: int) -> float:
	var row: Dictionary = configs[i]
	var v := float(row.value)
	var rest := float(row.rest)
	return clampf((v-rest)/maxf(0.001,float(row.max)-rest),0,1) if v>=rest else -clampf((rest-v)/maxf(0.001,rest-float(row.min)),0,1)

func _draw() -> void:
	if not active or configs.size()<8:
		return
	var font := ThemeDB.fallback_font
	for i in layout.size():
		var c := center_at(i)
		var r := radius_at(i)
		var accent := Color("#b9a3f0")
		draw_circle(c,r,Color(0.10,0.13,0.18,0.78))
		draw_arc(c,r,0,TAU,40,accent if editing and selected==i else Color("#8794a5"),1.5,true)
		if i<2:
			draw_line(c-Vector2(r*0.7,0),c+Vector2(r*0.7,0),Color(1,1,1,0.25))
			draw_line(c-Vector2(0,r*0.7),c+Vector2(0,r*0.7),Color(1,1,1,0.25))
			var axis := Vector2(axis_value(i*2),-axis_value(i*2+1)).limit_length()
			draw_circle(c+axis*r*0.72,r*0.23,accent)
			draw_string(font,c+Vector2(-r,-r-4),"%s / %s" % [configs[i*2].name,configs[i*2+1].name],HORIZONTAL_ALIGNMENT_CENTER,2*r,12)
		else:
			var row: Dictionary = configs[i+2]
			draw_circle(c,r*0.62,accent if absf(float(row.value)-float(row.rest))>0.02 else Color("#536173"))
			draw_string(font,c+Vector2(-r,-r-4),str(row.name),HORIZONTAL_ALIGNMENT_CENTER,2*r,12)
			draw_string(font,c+Vector2(-r,5),"%.0f%%" % (float(row.value)*100),HORIZONTAL_ALIGNMENT_CENTER,2*r,12)

static func filter_axis(axis: Vector2,zone: float) -> Vector2:
	var length := minf(axis.length(),1.0)
	var threshold := clampf(zone,0,0.4)
	if length<=threshold:
		return Vector2.ZERO
	return axis.normalized()*((length-threshold)/(1.0-threshold))

func set_device_style(multiplier: float,zone: float,opacity: float) -> void:
	release_all()
	size_multiplier = clampf(multiplier,0.75,1.35)
	deadzone = clampf(zone,0,0.4)
	control_opacity = clampf(opacity,0.35,1)
	self_modulate.a = control_opacity
	queue_redraw()
