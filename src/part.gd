extends RigidBody3D
const Catalog = preload("res://src/catalog.gd")
var uid: int
var kind: String
var teeth := 12
var anchored := false
var rpm := 0.0
var target_rpm := 120.0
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
	anchored = Catalog.rotor(kind) or kind == "battery" or kind == "display"
	freeze = true
	var collider := CollisionShape3D.new()
	if kind == "gear" or kind == "wheel":
		var shape := CylinderShape3D.new()
		shape.radius = Catalog.radius(teeth) + 0.06 if kind == "gear" else 0.5
		shape.height = 0.28 if kind == "gear" else 0.32
		collider.shape = shape
		if kind == "wheel":
			collider.rotation.x = PI / 2.0
		size = Vector3(shape.radius * 2, shape.height, shape.radius * 2) if kind == "gear" else size
	else:
		var shape := BoxShape3D.new()
		shape.size = size
		collider.shape = shape
	add_child(collider)
	spin = Node3D.new()
	add_child(spin)
	match kind:
		"gear":
			Catalog.gear_mesh(spin, teeth)
		"motor":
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
		"display":
			Catalog.box(self, size, data.color)
			screen = Label3D.new()
			screen.text = "0 RPM"
			screen.font_size = 32
			screen.pixel_size = 0.006
			screen.position.z = 0.14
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

func set_running(active: bool) -> void:
	freeze = not active or anchored or Catalog.rotor(kind)
	if not active:
		linear_velocity = Vector3.ZERO
		angular_velocity = Vector3.ZERO

func animate(delta: float) -> void:
	if Catalog.rotor(kind):
		spin.rotate_y(rpm * TAU / 60.0 * delta)

func serialize() -> Dictionary:
	return {"id":uid, "kind":kind, "teeth":teeth, "anchored":anchored,
		"rpm":target_rpm, "p":[position.x,position.y,position.z],
		"r":[rotation.x,rotation.y,rotation.z]}
