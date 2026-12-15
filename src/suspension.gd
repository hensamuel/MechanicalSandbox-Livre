extends RefCounted
## Prismatic travel, axial spring and damping. Wheel rotation is a separate hinge.
static func axis_of(a) -> Vector3:
	return -a.global_basis.y.normalized()

static func distance(a,b) -> float:
	return (b.global_position-a.global_position).dot(axis_of(a))

static func force_value(length: float,rest: float,speed: float,stiffness: float,damping: float,limit: float) -> float:
	return clampf((rest-length)*stiffness-speed*damping,-limit,limit)

static func create_joint(parent: Node3D,a,b,edge: Dictionary) -> SliderJoint3D:
	var joint := SliderJoint3D.new()
	parent.add_child(joint)
	var axis := axis_of(a)
	var z: Vector3 = axis.cross(a.global_basis.z.normalized()).normalized()
	joint.global_transform = Transform3D(Basis(axis,z.cross(axis).normalized(),z),b.global_position)
	joint.node_a = joint.get_path_to(a)
	joint.node_b = joint.get_path_to(b)
	joint.exclude_nodes_from_collision = true
	var rest: float = edge.length
	var current := distance(a,b)
	var travel: float = a.suspension_travel
	joint.set_param(SliderJoint3D.PARAM_LINEAR_LIMIT_LOWER,maxf(0.12,rest-travel)-current)
	joint.set_param(SliderJoint3D.PARAM_LINEAR_LIMIT_UPPER,rest+travel-current)
	joint.set_param(SliderJoint3D.PARAM_ANGULAR_LIMIT_LOWER,0)
	joint.set_param(SliderJoint3D.PARAM_ANGULAR_LIMIT_UPPER,0)
	return joint

static func tick(a,b,edge: Dictionary) -> void:
	var axis := axis_of(a)
	var length := distance(a,b)
	var relative_speed: float = (b.linear_velocity-a.linear_velocity).dot(axis)
	var force := force_value(length,float(edge.length),relative_speed,a.spring_rate,a.damping,a.suspension_force) if a.enabled else 0.0
	a.suspension_compression = float(edge.length)-length
	a.suspension_measured = force
	if not a.freeze:
		a.apply_central_force(-axis*force)
	if not b.freeze:
		b.apply_central_force(axis*force)
