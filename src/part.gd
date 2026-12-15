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
var tooth_pitch := 0.04
var gear_thickness := 0.25
var tooth_depth := 0.115
var motor_torque := 80.0
var mechanical_efficiency := 1.0
var available_torque := 0.0
var delivered_torque := 0.0
signal impact_report(part_id: int,other: Object,impulse: float)
var durability := 100.0
var drill_radius := 2.4
var drill_rate := 0.6
var pump_rate := 0.3
var pump_head := 8.0
var pump_measured := 0.0
var drum_radius := 0.22
var cable_min := 0.5
var cable_max := 20.0
var cable_strength := 250.0
var cable_brake := true
var cable_tension := 0.0
var cable_length := 0.0
var grip_reach := 0.9
var grip_force := 180.0
var cargo_limit := 12.0
var grip_closed := 0.0
var grip_jaws: Array[Node3D] = []
var conveyor_slats: Array[Node3D] = []
var conveyor_phase := 0.0
var cargo_shapes: Array[CollisionShape3D] = []
var cargo_base_sizes: Array[Vector3] = []
var health := 100.0
var impact_enabled := false
var impact_cooldown := 0.0
var measured_voltage := 0.0
var internal_resistance := 0.1
var capacitance := 0.1
var cap_voltage := 0.0
var node_voltage := 0.0
var program := "a"
var program_error := ""
var load_feedback := false
var load_fraction := 0.0
var speed_factor := 1.0
var worm_starts := 1
var linear_travel := 0.8
var crank_radius := 0.25
var mechanism_phase := 0.0
var linear_position := 0.0
var damping := 12.0
var spring_rate := 75.0
var suspension_travel := 0.25
var suspension_force := 250.0
var suspension_compression := 0.0
var suspension_measured := 0.0
var sensor_previous_velocity := Vector3.ZERO
var sensor_initialized := false
var dimensions := Vector3.ONE
var sun_teeth := 12
var ring_teeth := 36
var diff_bias := 0.0
var servo_range := 90.0
var servo_torque := 30.0
var servo_target := 0.0
var servo_measured := 0.0
var finish_color := ""
var surface_friction := 0.8
var surface_bounce := 0.0
var surface_roughness := -1.0
var surface_metallic := -1.0
var planet_carrier: Node3D
var planet_sun: Node3D
var planet_gears: Array[Node3D] = []
var planet_ring: Node3D
var sun_rpm := 0.0
var ring_rpm := 0.0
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
	teeth = clampi(tooth_count, 8, 64)
	var data: Dictionary = Catalog.ITEMS[kind]
	var size: Vector3 = data.size
	mass = data.mass
	anchored = kind in ["gear","motor","pulley","sprocket","axle","generator","servo","display","battery","switch","sensor","timer","logic","resistor","fuse","relay","meter","brake","clutch","flywheel","lever","button","pot","comparator","signal_math","speed_sensor","tilt_sensor","gearbox","reservoir","air_tank","pump","compressor","valve","hydraulic","pneumatic","gauge","pwm","counter","filter","diode","differential","planetary","bevel","worm","rack","crank","damper","voltmeter","torque_meter","circuit_node","ground","capacitor","transistor","controller"]
	if kind in Catalog.EXTRA_SENSORS:
		anchored = true
		gain = 20.0 if kind=="accel_sensor" else (180.0 if kind=="gyro_sensor" else (50.0 if kind=="altitude_sensor" else 2.0))
	if kind=="strut":
		anchored = true
		spring_rate = 350
		damping = 25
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
		"strut":
			Catalog.cylinder(self,0.13,0.42,data.color)
			Catalog.cylinder(self,0.16,0.065,Color("#657582")).position.y = 0.18
			Catalog.cylinder(self,0.16,0.065,Color("#657582")).position.y = -0.18
			for i in 5:
				Catalog.cylinder(self,0.16,0.025,Color("#d9bf80")).position.y = -0.12+i*0.06
		"wheel_hub":
			Catalog.box(self,size,data.color)
			Catalog.cylinder(self,0.13,0.30,Color("#bac4cd")).rotation.x = PI/2
		"water_pump":
			Catalog.box(self,Vector3(0.8,0.16,0.7),data.color,Vector3(0,-0.27,0))
			Catalog.cylinder(self,0.28,0.46,data.color).rotation.z = PI/2
			Catalog.cylinder(spin,0.19,0.1,Color("#b2c4cc")).position.y = 0.27
			Catalog.box(self,Vector3(0.25,0.21,0.28),Color("#9bb4be"),Vector3(0.28,0.16,0))
		"water_port":
			Catalog.cylinder(self,0.16,0.3,data.color)
			Catalog.cylinder(self,0.175,0.05,Color("#546f7d")).position.y = -0.15
		"winch":
			Catalog.box(self,Vector3(0.95,0.15,0.85),data.color,Vector3(0,-0.24,0))
			for side in [-1,1]:
				Catalog.box(self,Vector3(0.12,0.55,0.70),data.color,Vector3(side*0.40,0,0))
			spin.rotation.z = PI/2
			Catalog.cylinder(spin,0.22,0.64,Color("#596674"))
			for side in [-1,1]:
				Catalog.cylinder(spin,0.30,0.08,Color("#b7c0c8")).position.y = side*0.32
			for i in 9:
				Catalog.cylinder(spin,0.235,0.035,Color("#c1b7a2")).position.y = -0.24+float(i)*0.06
		"hook":
			Catalog.box(self,Vector3(0.15,0.45,0.16),data.color,Vector3(-0.09,0.03,0))
			Catalog.box(self,Vector3(0.30,0.13,0.16),data.color,Vector3(0,-0.20,0))
			Catalog.box(self,Vector3(0.12,0.22,0.16),data.color,Vector3(0.11,-0.10,0))
			Catalog.box(self,Vector3(0.25,0.12,0.18),Color("#9ca6ad"),Vector3(0,0.21,0))
		"gripper":
			Catalog.box(self,size,data.color)
			for side in [-1,1]:
				var jaw := Node3D.new()
				spin.add_child(jaw)
				jaw.position = Vector3(side*0.32,-0.18,0)
				Catalog.box(jaw,Vector3(0.13,0.65,0.18),Color("#9cabb5"),Vector3(0,-0.30,0))
				Catalog.box(jaw,Vector3(0.24,0.12,0.18),Color("#c1c9cf"),Vector3(-side*0.08,-0.59,0))
				grip_jaws.append(jaw)
		"bucket":
			shape_node.position = Vector3(0,-0.33,0)
			var base := BoxShape3D.new()
			base.size = Vector3(1.4,0.19,1.5)
			shape_node.shape = base
			base_shape = base.duplicate()
			Catalog.box(self,base.size,data.color,shape_node.position)
			for side in [-1,1]:
				add_cargo_wall(Vector3(0.12,0.67,1.5),Vector3(side*0.64,0.08,0),data.color)
			add_cargo_wall(Vector3(1.16,0.67,0.12),Vector3(0,0.08,0.69),data.color)
			add_cargo_wall(Vector3(1.16,0.20,0.12),Vector3(0,-0.18,-0.69),Color("#c1ad80"))
		"conveyor":
			Catalog.box(self,Vector3(1.2,0.42,2.5),data.color)
			Catalog.box(self,Vector3(1.04,0.12,2.42),Color("#343c43"),Vector3(0,0.20,0))
			for i in 12:
				var slat := Catalog.box(spin,Vector3(1.0,0.035,0.07),Color("#89969d"),Vector3(0,0.278,-1.1+i*0.2))
				conveyor_slats.append(slat)
		"rubble":
			var rock := BoxMesh.new()
			rock.size = size
			var mesh := MeshInstance3D.new()
			mesh.mesh = rock
			mesh.material_override = Catalog.material(data.color)
			add_child(mesh)
		"drill":
			Catalog.box(self,Vector3(0.68,0.35,0.68),Color("#59636e"),Vector3(0,0.48,0))
			Catalog.cylinder(spin,0.15,1.0,data.color)
			var cone := CylinderMesh.new()
			cone.top_radius = 0.28
			cone.bottom_radius = 0.025
			cone.height = 0.45
			cone.radial_segments = 16
			var tip := MeshInstance3D.new()
			tip.mesh = cone
			tip.material_override = Catalog.material(data.color)
			tip.position.y = -0.52
			spin.add_child(tip)
			var transforms: Array[Transform3D] = []
			for i in 24:
				var angle := TAU*2.0*float(i)/24.0
				transforms.append(Transform3D(Basis(Vector3.UP,-angle),Vector3(cos(angle)*0.24,-0.32+float(i)/24.0*0.85,sin(angle)*0.24)))
			Catalog.repeated_boxes(spin,Vector3(0.23,0.055,0.12),Color("#c5cbd1"),transforms)
		"gear", "sprocket":
			Catalog.gear_mesh(spin, teeth)
		"bevel":
			var radius := Catalog.radius(teeth)
			var cone := CylinderMesh.new()
			cone.top_radius = radius*0.48
			cone.bottom_radius = radius*0.94
			cone.height = 0.36
			cone.radial_segments = 24
			var core := MeshInstance3D.new()
			core.mesh = cone
			core.material_override = Catalog.material(data.color)
			spin.add_child(core)
			var transforms: Array[Transform3D] = []
			for i in teeth:
				var angle := TAU*float(i)/float(teeth)
				var basis := Basis(Vector3.UP,-angle)*Basis(Vector3.BACK,-0.38)
				transforms.append(Transform3D(basis,Vector3(cos(angle)*radius*0.77,0,sin(angle)*radius*0.77)))
			Catalog.repeated_boxes(spin,Vector3(0.075,0.30,0.13),data.color,transforms)
		"worm":
			Catalog.cylinder(spin,0.16,0.95,data.color)
			var transforms: Array[Transform3D] = []
			for i in 36:
				var theta := TAU*3.0*float(i)/36.0
				transforms.append(Transform3D(Basis(Vector3.UP,-theta),Vector3(cos(theta)*0.20,-0.43+0.86*float(i)/35.0,sin(theta)*0.20)))
			Catalog.repeated_boxes(spin,Vector3(0.12,0.055,0.1),Color("#c9d3da"),transforms)
		"rack":
			Catalog.box(self,Vector3(0.42,0.16,1.8),Color("#52616e"))
			Catalog.box(spin,Vector3(0.26,0.15,1.6),data.color)
			var transforms: Array[Transform3D] = []
			for i in 13:
				transforms.append(Transform3D(Basis.IDENTITY,Vector3(0,0.12,-0.72+0.12*i)))
			Catalog.repeated_boxes(spin,Vector3(0.24,0.09,0.065),data.color,transforms)
		"crank":
			Catalog.cylinder(spin,0.40,0.20,data.color)
			Catalog.cylinder(spin,0.07,0.27,Color("#d6e0e7")).position = Vector3(0.25,0.12,0)
			Catalog.box(spin,Vector3(0.30,0.04,0.09),Color("#52616e"),Vector3(0.12,0.13,0))
		"damper":
			Catalog.cylinder(self,0.17,0.65,data.color)
			Catalog.cylinder(spin,0.075,0.55,Color("#cbd6df")).position.y = 0.32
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
		"circuit_node","ground":
			Catalog.box(self,size,data.color)
			Catalog.cylinder(self,0.09,0.12,Color("#d3bf90")).position.y = 0.12
		"capacitor":
			Catalog.cylinder(self,0.17,0.48,data.color)
			Catalog.cylinder(self,0.16,0.035,Color("#c4cbd1")).position.y = 0.25
			Catalog.box(self,Vector3(0.04,0.42,0.025),Color("#e6e8ea"),Vector3(0,0,0.17))
		"transistor":
			Catalog.box(self,size,data.color)
			for x in [-0.14,0,0.14]:
				Catalog.box(self,Vector3(0.055,0.07,0.15),Color("#c6cdd3"),Vector3(x,-0.1,0.23))
		"controller":
			Catalog.box(self,size,data.color)
			Catalog.box(self,Vector3(0.26,0.06,0.22),Color("#27353e"),Vector3(0,0.18,0))
			for i in 4:
				Catalog.box(self,Vector3(0.06,0.04,0.09),Color("#d4bc81"),Vector3((i-1.5)*0.15,0.17,0.22))
		"diode":
			Catalog.box(self,size,data.color)
			Catalog.box(self,Vector3(0.06,0.205,0.26),Color("#c4cad0"),Vector3(0.12,0,0))
		"pwm","counter","filter":
			Catalog.box(self,size,data.color)
			Catalog.box(self,Vector3(0.23,0.035,0.20),Color("#293741"),Vector3(0,size.y/2+0.02,0))
			for x in [-0.15,0.15]:
				Catalog.box(self,Vector3(0.06,0.035,0.1),Color("#d4bc81"),Vector3(x,size.y/2+0.02,0.16))
		"differential":
			Catalog.box(self,Vector3(0.64,0.52,0.62),data.color)
			var housing := Catalog.cylinder(self,0.25,0.9,Color("#59636d"))
			housing.rotation.z = PI/2
			for x in [-0.49,0.49]:
				var shaft := Catalog.cylinder(self,0.10,0.22,Color("#c7d1d8"))
				shaft.rotation.z = PI/2
				shaft.position.x = x
			Catalog.cylinder(spin,0.12,0.22,Color("#c7d1d8")).position.y = 0.32
			Catalog.box(spin,Vector3(0.23,0.04,0.06),Color("#e9bc70"),Vector3(0,0.45,0))
		"planetary":
			Catalog.cylinder(self,0.44,0.14,data.color).position.y = -0.12
			planet_ring = Node3D.new()
			add_child(planet_ring)
			var ring_mesh := TorusMesh.new()
			ring_mesh.inner_radius = 0.36
			ring_mesh.outer_radius = 0.45
			ring_mesh.rings = 32
			ring_mesh.ring_segments = 8
			var rim := MeshInstance3D.new()
			rim.mesh = ring_mesh
			rim.material_override = Catalog.material(Color("#59636d"))
			planet_ring.add_child(rim)
			planet_sun = Node3D.new()
			add_child(planet_sun)
			Catalog.cylinder(planet_sun,0.12,0.25,Color("#e1b168"))
			Catalog.box(planet_sun,Vector3(0.18,0.04,0.045),Color("#394450"),Vector3(0,0.14,0))
			planet_carrier = spin
			for i in 3:
				var planet := Node3D.new()
				var angle := TAU*float(i)/3.0
				planet.position = Vector3(cos(angle)*0.24,0,sin(angle)*0.24)
				planet_carrier.add_child(planet)
				Catalog.cylinder(planet,0.115,0.19,Color("#b4c0c9"))
				Catalog.box(planet,Vector3(0.17,0.04,0.04),Color("#59636d"),Vector3(0,0.11,0))
				planet_gears.append(planet)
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
		"speed_sensor", "tilt_sensor", "accel_sensor", "gyro_sensor", "altitude_sensor", "water_sensor", "comparator", "signal_math":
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
		"display", "meter", "gauge", "voltmeter", "torque_meter":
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
	sensor_initialized = false
	sensor_previous_velocity = linear_velocity
	suspension_compression = 0
	suspension_measured = 0
	if kind in Catalog.EXTRA_SENSORS:
		signal_value = 0
	freeze = not active or anchored
	if not active:
		linear_velocity = Vector3.ZERO
		angular_velocity = Vector3.ZERO

func animate(delta: float) -> void:
	if kind == "winch":
		spin.rotate_object_local(Vector3.UP,rpm*TAU/60.0*delta)
	elif kind == "gripper":
		for i in grip_jaws.size():
			var side := -1.0 if i==0 else 1.0
			grip_jaws[i].rotation.z = side*lerpf(0.65,-0.24,grip_closed)
	elif kind == "conveyor":
		conveyor_phase = fposmod(conveyor_phase+rpm*TAU/60.0*0.18*delta,2.4)
		for i in conveyor_slats.size():
			conveyor_slats[i].position.z = 1.2-fposmod(i*0.2+conveyor_phase,2.4)
	elif kind == "servo":
		spin.rotation.y = servo_angle
	elif kind == "rack":
		spin.position.z = linear_position
	elif kind == "crank":
		spin.rotation.y = mechanism_phase
	elif kind == "planetary":
		planet_sun.rotate_y(sun_rpm*TAU/60.0*delta)
		planet_ring.rotate_y(ring_rpm*TAU/60.0*delta)
		planet_carrier.rotate_y(rpm*TAU/60.0*delta)
		var planet_rpm: float = -(sun_rpm-rpm)*float(sun_teeth)/maxf(1.0,float(ring_teeth-sun_teeth)*0.5)
		for planet in planet_gears:
			planet.rotate_y(planet_rpm*TAU/60.0*delta)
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
	apply_dimensions(Vector3.ONE*scale_factor)

func apply_dimensions(value: Vector3) -> void:
	var requested := value.clamp(Vector3.ONE*0.5,Vector3.ONE*3.0)
	if not kind in ["block","beam","plate","weight"]:
		requested = Vector3.ONE*requested.x
	dimensions = requested
	scale_factor = dimensions.x
	for node in get_children():
		if node is Node3D:
			node.position = base_positions.get(node,Vector3.ZERO)*dimensions
			if node != shape_node and (not node is CollisionShape3D or not cargo_shapes.has(node)):
				node.scale = dimensions
	for i in cargo_shapes.size():
		var wall := BoxShape3D.new()
		wall.size = cargo_base_sizes[i]*dimensions
		cargo_shapes[i].shape = wall
	var shape: Shape3D = base_shape.duplicate()
	if shape is BoxShape3D:
		shape.size *= dimensions
	elif shape is CylinderShape3D:
		shape.radius *= dimensions.x
		shape.height *= dimensions.y
	shape_node.shape = shape
	mass = float(Catalog.ITEMS[kind].mass)*dimensions.x*dimensions.y*dimensions.z

func serialize() -> Dictionary:
	return {"id":uid, "kind":kind, "teeth":teeth, "anchored":anchored,
		"rpm":target_rpm, "channel":channel, "enabled":enabled, "capacity":capacity,
		"charge":charge, "voltage":voltage, "thrust":thrust, "logic":logic_mode,
		"period":period, "resistance":resistance, "name":part_name,
		"control_value":control_value if kind != "button" else control_rest, "control_min":control_min,
		"control_max":control_max, "control_rest":control_rest, "control_return":control_return,
		"control_invert":control_invert, "threshold":threshold, "gain":gain, "bias":bias,
		"camera_fov":camera_fov, "camera_tilt":camera_tilt, "gear_ratio":gear_ratio,"tooth_pitch":tooth_pitch,"gear_thickness":gear_thickness,
		"tooth_depth":tooth_depth,"motor_torque":motor_torque,"efficiency":mechanical_efficiency,"durability":durability,"health":health,"drill_radius":drill_radius,"drill_rate":drill_rate,"pump_rate":pump_rate,"pump_head":pump_head,"grip_reach":grip_reach,"grip_force":grip_force,"cargo_limit":cargo_limit,
		"drum_radius":drum_radius,"cable_min":cable_min,"cable_max":cable_max,"cable_strength":cable_strength,"cable_brake":cable_brake,
		"internal_resistance":internal_resistance,"capacitance":capacitance,"cap_voltage":cap_voltage,
		"program":program,"load_feedback":load_feedback, "worm_starts":worm_starts, "linear_travel":linear_travel,
		"crank_radius":crank_radius,"damping":damping,"spring_rate":spring_rate,"suspension_travel":suspension_travel,"suspension_force":suspension_force,
		"dimensions":[dimensions.x,dimensions.y,dimensions.z], "sun_teeth":sun_teeth, "ring_teeth":ring_teeth,
		"diff_bias":diff_bias, "servo_range":servo_range, "servo_torque":servo_torque,
		"finish_color":finish_color, "friction":surface_friction, "bounce":surface_bounce,
		"roughness":surface_roughness,"metallic":surface_metallic, "pressure_limit":pressure_limit, "flow_limit":flow_limit,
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

func apply_surface() -> void:
	var material := PhysicsMaterial.new()
	material.friction = surface_friction
	material.bounce = surface_bounce
	physics_material_override = material
	if Color.html_is_valid(finish_color) or surface_roughness>=0 or surface_metallic>=0:
		var color := Color.html(finish_color) if Color.html_is_valid(finish_color) else Color(0,0,0,0)
		for child in get_children():
			paint_meshes(child,color)

func paint_meshes(node: Node,color: Color) -> void:
	if node == highlight or node == camera_node:
		return
	if (node is MeshInstance3D or node is MultiMeshInstance3D) and node.material_override is StandardMaterial3D:
		var material: StandardMaterial3D = node.material_override.duplicate()
		if color.a>0:
			material.albedo_color = color
		if surface_roughness>=0:
			material.roughness = surface_roughness
		if surface_metallic>=0:
			material.metallic = surface_metallic
		if node.material_override==lamp_material:
			lamp_material = material
		node.material_override = material
	for child in node.get_children():
		paint_meshes(child,color)

func placement_half(normal: Vector3) -> float:
	if kind=="bucket":
		return (global_basis.transposed()*normal).abs().dot(Vector3(0.7,0.425,0.75)*dimensions)
	var shape: Shape3D = shape_node.shape
	var axis := (global_basis*shape_node.basis).transposed()*normal
	if shape is BoxShape3D:
		return axis.abs().dot(shape.size*0.5)
	if shape is CylinderShape3D:
		return absf(axis.y)*shape.height*0.5+Vector2(axis.x,axis.z).length()*shape.radius
	return 0.5

func pitch_radius() -> float:
	if kind=="pulley":
		return 0.4*scale_factor
	return float(teeth)*tooth_pitch*scale_factor

func rebuild_gear(count: int,pitch: float,thickness: float,depth: float) -> void:
	if not kind in ["gear","sprocket"]:
		return
	teeth = clampi(count,8,64)
	tooth_pitch = clampf(pitch,0.02,0.08)
	gear_thickness = clampf(thickness,0.10,0.70)
	tooth_depth = clampf(depth,0.04,0.20)
	for child in spin.get_children():
		spin.remove_child(child)
		child.queue_free()
	Catalog.gear_mesh(spin,teeth,tooth_pitch,gear_thickness,tooth_depth)
	var shape := CylinderShape3D.new()
	shape.radius = float(teeth)*tooth_pitch+tooth_depth*0.5
	shape.height = gear_thickness+0.09
	base_shape = shape
	var scaled := shape.duplicate() as CylinderShape3D
	scaled.radius *= scale_factor
	scaled.height *= scale_factor
	shape_node.shape = scaled
	var ring := TorusMesh.new()
	ring.inner_radius = shape.radius*1.10
	ring.outer_radius = ring.inner_radius+0.025
	ring.rings = 24
	ring.ring_segments = 6
	highlight.mesh = ring
	base_positions[highlight] = Vector3(0,-shape.height*0.5,0)
	highlight.position = base_positions[highlight]*scale_factor

func set_impact_reporting(active: bool) -> void:
	impact_enabled = active
	contact_monitor = active
	max_contacts_reported = 4 if active else 0
	impact_cooldown = 0

func _integrate_forces(state: PhysicsDirectBodyState3D) -> void:
	if not impact_enabled or freeze:
		return
	impact_cooldown = maxf(0,impact_cooldown-state.step)
	if impact_cooldown>0:
		return
	var strongest := 0.0
	var other: Object = null
	for i in state.get_contact_count():
		var impulse: float = state.get_contact_impulse(i).length()
		if impulse>strongest:
			strongest = impulse
			other = state.get_contact_collider_object(i)
	if strongest>maxf(8.0,mass*2.5):
		impact_cooldown = 0.22
		impact_report.emit(uid,other,strongest)

func add_cargo_wall(size: Vector3,offset: Vector3,color: Color) -> void:
	var node := CollisionShape3D.new()
	var box := BoxShape3D.new()
	box.size = size
	node.shape = box
	node.position = offset
	add_child(node)
	cargo_shapes.append(node)
	cargo_base_sizes.append(size)
	Catalog.box(self,size,color,offset)

func sample_sensor(delta: float,water_depth: float = 0.0) -> void:
	match kind:
		"accel_sensor":
			if sensor_initialized:
				var raw := (linear_velocity-sensor_previous_velocity).length()/maxf(0.001,delta)
				signal_value = lerpf(signal_value,raw,1.0-exp(-delta*12.0))
			else:
				signal_value = 0
			sensor_previous_velocity = linear_velocity
			sensor_initialized = true
		"gyro_sensor":
			signal_value = rad_to_deg(angular_velocity.length())
		"altitude_sensor":
			signal_value = global_position.y
		"water_sensor":
			signal_value = maxf(0,water_depth)
