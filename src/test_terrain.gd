extends RefCounted
const Catalog = preload("res://src/catalog.gd")
const NAMES = ["Oficina plana","Pista de obstáculos","Rampa de testes","Piso de baixa aderência","Vale aberto (rio e caverna)"]

static func obstacle(parent: Node3D,position: Vector3,size: Vector3,rotation: float,color: Color,friction: float = 0.8) -> StaticBody3D:
	var body := StaticBody3D.new()
	parent.add_child(body)
	body.position = position
	body.rotation.z = rotation
	var shape := BoxShape3D.new()
	shape.size = size
	var collision := CollisionShape3D.new()
	collision.shape = shape
	body.add_child(collision)
	Catalog.box(body,size,color)
	var material := PhysicsMaterial.new()
	material.friction = friction
	body.physics_material_override = material
	return body

static func build(parent: Node3D,mode: int) -> void:
	for child in parent.get_children():
		parent.remove_child(child)
		child.queue_free()
	match mode:
		1:
			for i in 4:
				obstacle(parent,Vector3(4.0+i*2.2,0.07+0.045*i,0),Vector3(0.55,0.14+0.09*i,5),0,Color("#788795"))
			obstacle(parent,Vector3(1,0.65,8),Vector3(5,0.3,4),deg_to_rad(12),Color("#75848e"))
		2:
			var angle := deg_to_rad(14)
			obstacle(parent,Vector3(5.8,0.79,0),Vector3(6,0.28,5),angle,Color("#697e8b"))
			obstacle(parent,Vector3(10.2,1.38,0),Vector3(3,0.3,5),0,Color("#697e8b"))
			obstacle(parent,Vector3(14.6,0.79,0),Vector3(6,0.28,5),-angle,Color("#697e8b"))
		3:
			obstacle(parent,Vector3(5,0.015,0),Vector3(8,0.03,8),0,Color("#7496a4"),0.035)
