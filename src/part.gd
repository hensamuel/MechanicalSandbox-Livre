extends RigidBody3D
const Catalog = preload("res://src/catalog.gd")
var uid: int
var kind: String
var teeth := 12
var anchored := false
var rpm := 0.0
var target_rpm := 120.0
var channel := 0
var power := 1.0
var enabled := true
var capacity := 24000.0
var charge := 24000.0
var voltage := 12.0
var signal_value := 0.0
var live_input := 0.0
var thrust := 30.0
var servo_angle := 0.0
var rest_transform := Transform3D.IDENTITY
var lamp_material: StandardMaterial3D
var scale_factor := 1.0
var shape_node: CollisionShape3D
var signal_in := 0.0
var logic_mode := 0
var period := 2.0
var elapsed := 0.0
var resistance := 4.0
var current_limit := 5.0
var amps := 0.0
var previous_rpm := 0.0
var gear_ratio := 0.5
var pressure := 0.0
var pressure_limit := 600.0
var flow_limit := 0.12
var fluid_volume := 2.0
var fluid_capacity := 2.0
var fluid_medium := "oil"
var stroke := 0.7
var piston_area := 0.001
var extension := 0.0
var fluid_force := 0.0
var duty := 0.5
var pulse_count := 0
var count_limit := 10
var last_high := false
var filter_state := 0.0
var track_speed := 0.0
var track_phase := 0.0
var track_treads: MultiMeshInstance3D
var control_value := 0.0
var control_min := -1.0
var control_max := 1.0
var control_rest := 0.0
var control_return := false
var control_invert := false
var threshold := 0.5
var gain := 1.0
var bias := 0.0
var camera_fov := 65.0
var camera_tilt := 0.0
var camera_node: Camera3D
var part_name := ""
var base_positions := {}
var base_shape: Shape3D
var spin: Node3D
var screen: Label3D
var highlight: MeshInstance3D

func setup(id: int, type: String, tooth_count: int) -> void:
	uid = id
	kind = type
	teeth = clampi(tooth_count, 8, 32)
	var data: Dictionary = Catalog.ITEMS[kind]
	var size: Vector3 = data.size
	mass = data.mass
	anchored = kind in ["gear","motor","pulley","sprocket","axle","generator","servo","display","battery","switch","sensor","timer","logic","resistor","fuse","relay","meter","brake","clutch","flywheel","lever","button","pot","comparator","signal_math","speed_sensor","tilt_sensor","gearbox","reservoir","air_tank","pump","compressor","valve","hydraulic","pneumatic","gauge","pwm","counter","filter","diode"]
	if kind in ["air_tank","compressor","pneumatic"]:
		fluid_medium = "air"
		pressure_limit = 300.0
	if kind == "air_tank":
		pressure = 0.0
		fluid_volume = 0.0
	if kind in ["button","pot"]:
		control_min = 0.0
	if kind == "button":
		control_return = true
	freeze = true
	var collider := CollisionShape3D.new()
	if kind in ["gear","wheel","sprocket","pulley","brake","clutch","flywheel"]:
		var shape := CylinderShape3D.new()
		shape.radius = Catalog.radius(teeth) + 0.06 if kind in ["gear","sprocket"] else (0.4 if kind == "pulley" else 0.5)
		shape.height = 0.32 if kind == "wheel" else 0.28
		collider.shape = shape
		if kind == "wheel":
			collider.rotation.x = PI / 2.0
		size = Vector3(shape.radius * 2, shape.height, shape.radius * 2) if kind == "gear" else size
	else:
		var shape := BoxShape3D.new()
		shape.size = size
		collider.shape = shape
	add_child(collider)
	shape_node = collider
	base_shape = collider.shape.duplicate()
	spin = Node3D.new()
	add_child(spin)
	match kind:
		"gear", "sprocket":
			Catalog.gear_mesh(spin, teeth)
		"pulley":
			Catalog.cylinder(spin,0.4,0.22,data.color)
			Catalog.cylinder(spin,0.43,0.04,Color("#596778")).position.y = 0.11
			Catalog.cylinder(spin,0.43,0.04,Color("#596778")).position.y = -0.11
			Catalog.box(spin,Vector3(0.3,0.03,0.06),Color("#f4e5b3"),Vector3(0,0.15,0))
		"brake", "clutch", "flywheel":
			Catalog.cylinder(spin,0.48 if kind == "flywheel" else 0.35,0.24,data.color)
			Catalog.box(spin,Vector3(0.6,0.05,0.08),Color("#555e6b"),Vector3(0,0.15,0))
		"reservoir", "air_tank":
			Catalog.cylinder(self,0.28,0.78,data.color)
			for y in [-0.27,0.27]:
				Catalog.cylinder(self,0.30,0.06,Color("#35434e")).position.y = y
			Catalog.cylinder(self,0.10,0.14,Color("#b5c2c9")).position.y = 0.44
		"pump", "compressor":
			Catalog.box(self,size,data.color)
			Catalog.cylinder(self,0.17,0.45,Color("#b4c1c8")).rotation.z = PI/2
			for x in [-0.2,0.2]:
				Catalog.cylinder(self,0.07,0.15,Color("#303c45")).position = Vector3(x,0.32,0)
		"valve":
			Catalog.box(self,size,data.color)
			Catalog.cylinder(spin,0.12,0.12,Color("#303b45")).position.y = 0.23
			Catalog.box(spin,Vector3(0.34,0.06,0.08),Color("#d7d1b8"),Vector3(0,0.32,0))
		"hydraulic", "pneumatic":
			Catalog.cylinder(self,0.17,0.80,data.color)
			Catalog.cylinder(self,0.19,0.08,Color("#343f4a")).position.y = 0.4
			Catalog.cylinder(spin,0.065,0.65,Color("#cbd6df")).position.y = 0.34
			Catalog.cylinder(spin,0.12,0.08,Color("#8695a2")).position.y = 0.67
		"diode":
			Catalog.box(self,size,data.color)
			Catalog.box(self,Vector3(0.06,0.205,0.26),Color("#c4cad0"),Vector3(0.12,0,0))
		"pwm","counter","filter":
			Catalog.box(self,size,data.color)
			Catalog.box(self,Vector3(0.23,0.035,0.20),Color("#293741"),Vector3(0,size.y/2+0.02,0))
			for x in [-0.15,0.15]:
				Catalog.box(self,Vector3(0.06,0.035,0.1),Color("#d4bc81"),Vector3(x,size.y/2+0.02,0.16))
		"gearbox":
			Catalog.box(self,size,data.color)
			Catalog.box(self,Vector3(0.63,0.08,0.63),Color("#4c555f"),Vector3(0,0.3,0))
			Catalog.cylinder(spin,0.12,0.32,Color("#c7d1d8")).position.y = 0.41
			Catalog.box(spin,Vector3(0.26,0.04,0.06),Color("#e9bc70"),Vector3(0,0.59,0))
		"track":
			Catalog.box(self,Vector3(0.44,0.22,1.3),data.color)
			for z in [-0.60,0.0,0.60]:
				var roller := Catalog.cylinder(self,0.27,0.44,Color("#8c99a4"))
				roller.rotation.z = PI/2
				roller.position.z = z
			var tread := BoxMesh.new()
			tread.size = Vector3(0.5,0.075,0.13)
			var multi := MultiMesh.new()
			multi.transform_format = MultiMesh.TRANSFORM_3D
			multi.mesh = tread
			multi.instance_count = 28
			track_treads = MultiMeshInstance3D.new()
			track_treads.multimesh = multi
			track_treads.material_override = Catalog.material(Color("#2b333b"))
			spin.add_child(track_treads)
			update_track_mesh()
		"tube":
			Catalog.cylinder(self,0.15,1.8,data.color)
		"axle":
			Catalog.cylinder(spin,0.09,1.4,data.color)
			Catalog.box(spin,Vector3(0.15,0.1,0.05),Color("#596778"),Vector3(0,0.65,0))
		"lever":
			Catalog.box(self,size,data.color)
			spin.position.y = 0.13
			Catalog.cylinder(spin,0.065,0.42,Color("#c0c7ce")).position.y = 0.19
			Catalog.cylinder(spin,0.11,0.12,Color("#253140")).position.y = 0.43
		"button":
			Catalog.box(self,size,data.color)
			spin.position.y = 0.13
			Catalog.cylinder(spin,0.16,0.12,Color("#e15f52"))
		"pot":
			Catalog.box(self,size,data.color)
			spin.position.y = 0.15
			Catalog.cylinder(spin,0.16,0.13,Color("#273440"))
			Catalog.box(spin,Vector3(0.045,0.02,0.13),Color("#e3e7eb"),Vector3(0,0.08,0))
		"camera":
			Catalog.box(self,size,data.color)
			var lens := Catalog.cylinder(self,0.18,0.16,Color("#202b38"))
			lens.rotation.x = PI/2
			lens.position.z = -0.34
			var glass := Catalog.cylinder(self,0.12,0.025,Color("#5793aa"))
			glass.rotation.x = PI/2
			glass.position.z = -0.43
			camera_node = Camera3D.new()
			camera_node.position.z = -0.48
			camera_node.fov = camera_fov
			camera_node.near = 0.05
			camera_node.far = 120.0
			add_child(camera_node)
		"speed_sensor", "tilt_sensor", "comparator", "signal_math":
			Catalog.box(self,size,data.color)
			Catalog.box(self,Vector3(0.22,0.04,0.16),Color("#233b3b"),Vector3(0,size.y/2+0.02,0))
			for i in 3:
				Catalog.box(self,Vector3(0.055,0.03,0.09),Color("#d4bc81"),Vector3((i-1)*0.11,size.y/2+0.015,0.15))
		"switch":
			Catalog.box(self,size,data.color)
			Catalog.box(spin,Vector3(0.12,0.28,0.12),Color("#e6e9ef"),Vector3(0,0.2,0))
		"lamp", "led":
			var bulb := Catalog.cylinder(self,0.11 if kind == "led" else 0.21,0.25 if kind == "led" else 0.4,data.color)
			lamp_material = bulb.material_override
			lamp_material.emission_enabled = true
			lamp_material.emission = Color("#fff2aa")
			lamp_material.emission_energy_multiplier = 0.0
		"sensor":
			Catalog.box(self,size,data.color)
			Catalog.box(self,Vector3(0.3,0.12,0.04),Color("#273844"),Vector3(0,0,0.24))
		"thruster":
			Catalog.cylinder(self,0.27,0.9,data.color)
			Catalog.cylinder(self,0.19,0.05,Color("#e3bd91")).position.y = -0.47
		"spring":
			Catalog.cylinder(self,0.16,0.85,data.color)
		"piston":
			Catalog.cylinder(self,0.17,0.7,data.color)
			Catalog.cylinder(spin,0.08,0.65,Color("#dde4e8")).position.y = 0.36
		"motor", "generator", "servo":
			Catalog.box(self, size, data.color)
			var shaft := Catalog.cylinder(spin, 0.12, 0.3, Color("#e0e5ee"))
			shaft.position.y = 0.35
			Catalog.box(spin, Vector3(0.36,0.06,0.1), Color("#f0c06b"), Vector3(0,0.49,0))
		"wheel":
			var tire := Catalog.cylinder(self, 0.5, 0.32, data.color)
			tire.rotation.x = PI / 2.0
			var hub := Catalog.cylinder(self, 0.22, 0.34, Color("#b7c4d0"))
			hub.rotation.x = PI / 2.0
		"propeller":
			Catalog.cylinder(spin, 0.12, 0.3, data.color)
			for i in 3:
				var blade := Catalog.box(spin, Vector3(0.64,0.07,0.16), data.color)
				var angle := TAU * i / 3.0
				blade.position = Vector3(cos(angle),0,sin(angle)) * 0.35
				blade.rotation.y = -angle
		"battery":
			Catalog.box(self, size, data.color)
			Catalog.box(self, Vector3(0.13,0.10,0.13), Color("#ff7575"), Vector3(-0.2,0.3,0))
			Catalog.box(self, Vector3(0.13,0.10,0.13), Color("#303741"), Vector3(0.2,0.3,0))
		"display", "meter", "gauge":
			Catalog.box(self, size, data.color)
			screen = Label3D.new()
			screen.text = "0 kPa" if kind == "gauge" else "0 RPM"
			screen.font_size = 32
			screen.pixel_size = 0.006
			screen.position.z = size.z*0.5+0.015
			screen.modulate = Color("#8effbb")
			add_child(screen)
		_:
			Catalog.box(self, size, data.color)
	var marker := TorusMesh.new()
	marker.inner_radius = maxf(size.x,size.z) * 0.56
	marker.outer_radius = marker.inner_radius + 0.025
	marker.rings = 24
	marker.ring_segments = 6
	highlight = MeshInstance3D.new()
	highlight.mesh = marker
	var mat := Catalog.material(Color("#bda1ff"))
	mat.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	highlight.material_override = mat
	highlight.position.y = -size.y * 0.5
	highlight.visible = false
	add_child(highlight)
	for node in get_children():
		if node is Node3D:
			base_positions[node] = node.position

func set_running(active: bool) -> void:
	freeze = not active or anchored
	if not active:
		linear_velocity = Vector3.ZERO
		angular_velocity = Vector3.ZERO

func animate(delta: float) -> void:
	if kind == "servo":
		spin.rotation.y = servo_angle
	elif kind == "track":
		track_phase = fposmod(track_phase+track_speed*delta/maxf(scale_factor,0.1),2.4+TAU*0.31)
		update_track_mesh()
	elif Catalog.rotor(kind) and kind != "wheel":
		spin.rotate_y(rpm * TAU / 60.0 * delta)
	elif kind == "switch":
		spin.rotation.z = -0.5 if enabled else 0.5
	elif kind == "piston":
		spin.position.y = live_input * 0.3
	elif kind in ["hydraulic","pneumatic"]:
		spin.position.y = extension*scale_factor
	elif kind == "valve":
		spin.rotation.y = clampf(live_input,-1,1)*PI/2
	if kind == "lever":
		spin.rotation.x = -control_value*0.8
	elif kind == "button":
		spin.position.y = (0.13-0.055*clampf(control_value,0,1))*scale_factor
	elif kind == "pot":
		spin.rotation.y = control_value*2.35
	if lamp_material != null:
		lamp_material.emission_energy_multiplier = 1.8 * clampf(power,0,1)
	if camera_node != null:
		camera_node.fov = camera_fov
		camera_node.rotation.x = deg_to_rad(camera_tilt)

func set_control(value: float) -> void:
	control_value = clampf(value,minf(control_min,control_max),maxf(control_min,control_max))

func output_control() -> float:
	return -control_value if control_invert else control_value

func apply_scale(value: float) -> void:
	scale_factor = clampf(value,0.5,3.0)
	for node in get_children():
		if node is Node3D:
			node.position = base_positions.get(node,Vector3.ZERO)*scale_factor
			if node != shape_node:
				node.scale = Vector3.ONE * scale_factor
	var shape: Shape3D = base_shape.duplicate()
	if shape is BoxShape3D:
		shape.size *= scale_factor
	elif shape is CylinderShape3D:
		shape.radius *= scale_factor
		shape.height *= scale_factor
	shape_node.shape = shape
	mass = float(Catalog.ITEMS[kind].mass) * pow(scale_factor,3.0)

func serialize() -> Dictionary:
	return {"id":uid, "kind":kind, "teeth":teeth, "anchored":anchored,
		"rpm":target_rpm, "channel":channel, "enabled":enabled, "capacity":capacity,
		"charge":charge, "voltage":voltage, "thrust":thrust, "logic":logic_mode,
		"period":period, "resistance":resistance, "name":part_name,
		"control_value":control_value if kind != "button" else control_rest, "control_min":control_min,
		"control_max":control_max, "control_rest":control_rest, "control_return":control_return,
		"control_invert":control_invert, "threshold":threshold, "gain":gain, "bias":bias,
		"camera_fov":camera_fov, "camera_tilt":camera_tilt, "gear_ratio":gear_ratio, "pressure_limit":pressure_limit, "flow_limit":flow_limit,
		"fluid_volume":fluid_volume, "fluid_capacity":fluid_capacity, "fluid_medium":fluid_medium,
		"stroke":stroke, "piston_area":piston_area, "extension":extension,
		"duty":duty, "count_limit":count_limit, "current_limit":current_limit, "mass":mass, "scale":scale_factor, "p":[position.x,position.y,position.z],
		"r":[rotation.x,rotation.y,rotation.z]}

func update_track_mesh() -> void:
	if track_treads == null:
		return
	var straight := 1.2
	var radius := 0.31
	var arc := PI*radius
	var length := straight*2+arc*2
	for i in 28:
		var d := fposmod(float(i)/28.0*length+track_phase,length)
		var pos := Vector3.ZERO
		var angle := 0.0
		if d<straight:
			pos = Vector3(0,radius,-0.6+d)
		elif d<straight+arc:
			var theta := (d-straight)/radius
			pos = Vector3(0,cos(theta)*radius,0.6+sin(theta)*radius)
			angle = theta
		elif d<straight*2+arc:
			pos = Vector3(0,-radius,0.6-(d-straight-arc))
			angle = PI
		else:
			var theta := (d-2*straight-arc)/radius
			pos = Vector3(0,-cos(theta)*radius,-0.6-sin(theta)*radius)
			angle = PI+theta
		track_treads.multimesh.set_instance_transform(i,Transform3D(Basis(Vector3.RIGHT,angle),pos))
