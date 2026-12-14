extends CharacterBody3D
## Personagem opcional, independente das oito entradas de controle das máquinas.
var jump_requested := false
var walk_speed := 4.5
var swimming := false

func _ready() -> void:
	collision_layer = 2
	collision_mask = 1
	floor_snap_length = 0.3
	floor_max_angle = deg_to_rad(48)
	var capsule := CapsuleShape3D.new()
	capsule.radius = 0.32
	capsule.height = 1.7
	var shape := CollisionShape3D.new()
	shape.shape = capsule
	shape.position.y = 0.85
	add_child(shape)
	# The first-person camera is owned by the workshop.
	set_physics_process(false)

func step(delta: float,direction: Vector3,gravity: float,water: Dictionary) -> void:
	swimming = not water.is_empty() and global_position.y+0.65<float(water.get("level",-100))
	var speed := walk_speed*0.55 if swimming else walk_speed
	var desired := Vector3(direction.x,0,direction.z).limit_length(1)*speed
	if swimming:
		var current: Vector3 = water.velocity
		desired += current*0.35
		velocity.y = move_toward(velocity.y,clampf(direction.y,-1,1)*2.6,delta*8)
	else:
		if not is_on_floor():
			velocity.y -= gravity*delta
		elif jump_requested:
			velocity.y = 4.5
		else:
			velocity.y = -0.1
	velocity.x = move_toward(velocity.x,desired.x,delta*24)
	velocity.z = move_toward(velocity.z,desired.z,delta*24)
	jump_requested = false
	move_and_slide()
