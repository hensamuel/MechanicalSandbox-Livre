extends RefCounted
const Catalog = preload("res://src/catalog.gd")
const MAX_DEBRIS = 24
var debris: Array[Dictionary] = []

func clear(parent: Node3D) -> void:
	for row in debris:
		var body = row.body
		if is_instance_valid(body):
			parent.remove_child(body)
			body.queue_free()
	debris.clear()

func tick(parent: Node3D,delta: float) -> void:
	for i in range(debris.size()-1,-1,-1):
		debris[i].time -= delta
		if debris[i].time<=0:
			var body = debris[i].body
			if is_instance_valid(body):
				parent.remove_child(body)
				body.queue_free()
			debris.remove_at(i)

func burst(parent: Node3D,position: Vector3,color: Color,velocity: Vector3) -> void:
	for i in mini(4,MAX_DEBRIS-debris.size()):
		var body := RigidBody3D.new()
		var size := Vector3.ONE*(0.18+0.045*i)
		body.mass = 0.15
		body.collision_layer = 4
		body.collision_mask = 1
		var shape := BoxShape3D.new()
		shape.size = size
		var collision := CollisionShape3D.new()
		collision.shape = shape
		body.add_child(collision)
		Catalog.box(body,size,color)
		parent.add_child(body)
		var direction := Vector3(cos(i*TAU/4),0.6,sin(i*TAU/4))
		body.global_position = position+direction*0.25
		body.linear_velocity = velocity*0.35+direction*2.0
		body.angular_velocity = Vector3(i+1,2,1)
		debris.append({"body":body,"time":6.0})
