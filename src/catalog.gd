extends RefCounted
## Catálogo e geometrias compartilhadas. Unidade: metro.
const ITEMS = {
	"block": {"name":"Bloco", "size":Vector3(1,1,1), "mass":2.0, "color":Color("#8299ac")},
	"beam": {"name":"Viga", "size":Vector3(2,0.25,0.25), "mass":1.0, "color":Color("#b1bac2")},
	"wheel": {"name":"Roda", "size":Vector3(1,1,0.32), "mass":1.0, "color":Color("#414754")},
	"gear": {"name":"Engrenagem", "size":Vector3(1,0.28,1), "mass":1.0, "color":Color("#e1b168")},
	"motor": {"name":"Motor", "size":Vector3(0.75,0.5,0.75), "mass":2.0, "color":Color("#789be7")},
	"battery": {"name":"Bateria", "size":Vector3(0.8,0.5,0.6), "mass":2.0, "color":Color("#69c6a4")},
	"propeller": {"name":"Hélice", "size":Vector3(1.4,0.25,1.4), "mass":1.0, "color":Color("#c3d4df")},
	"display": {"name":"Display RPM", "size":Vector3(0.85,0.45,0.25), "mass":0.5, "color":Color("#364451")}
}

static func rotor(kind: String) -> bool:
	return kind in ["gear", "motor", "propeller"]

static func radius(teeth: int) -> float:
	return float(teeth) * 0.04

static func material(color: Color) -> StandardMaterial3D:
	var mat := StandardMaterial3D.new()
	mat.albedo_color = color
	mat.roughness = 0.8
	return mat

static func box(parent: Node3D, size: Vector3, color: Color, offset := Vector3.ZERO) -> MeshInstance3D:
	var node := MeshInstance3D.new()
	var mesh := BoxMesh.new()
	mesh.size = size
	node.mesh = mesh
	node.material_override = material(color)
	node.position = offset
	parent.add_child(node)
	return node

static func cylinder(parent: Node3D, radius_value: float, height: float, color: Color) -> MeshInstance3D:
	var node := MeshInstance3D.new()
	var mesh := CylinderMesh.new()
	mesh.top_radius = radius_value
	mesh.bottom_radius = radius_value
	mesh.height = height
	mesh.radial_segments = 24
	mesh.rings = 1
	node.mesh = mesh
	node.material_override = material(color)
	parent.add_child(node)
	return node

static func gear_mesh(parent: Node3D, teeth: int) -> void:
	var r := radius(teeth)
	cylinder(parent, r * 0.88, 0.25, ITEMS.gear.color)
	cylinder(parent, r * 0.25, 0.34, Color("#596778"))
	var tooth := BoxMesh.new()
	tooth.size = Vector3(0.095,0.24,0.115)
	var multi := MultiMesh.new()
	multi.transform_format = MultiMesh.TRANSFORM_3D
	multi.mesh = tooth
	multi.instance_count = teeth
	for i in teeth:
		var angle := TAU * i / teeth
		var basis := Basis(Vector3.UP, angle)
		multi.set_instance_transform(i, Transform3D(basis, basis * Vector3(0,0,r)))
	var inst := MultiMeshInstance3D.new()
	inst.multimesh = multi
	inst.material_override = material(ITEMS.gear.color)
	parent.add_child(inst)
