extends RefCounted
const KINDS = ["weld","hinge","pin","slider"]
const AXES = [Vector3.RIGHT,Vector3.UP,Vector3.BACK]

static func sanitize(raw,kind: String) -> Dictionary:
	var row: Dictionary = raw if raw is Dictionary else {}
	var point = row.get("pivot",[0,0,0])
	var pivot := [0.0,0.0,0.0]
	if point is Array and point.size()==3:
		for i in 3:
			pivot[i] = clampf(float(point[i]),-10,10)
	var angular := kind=="hinge"
	var lower := clampf(float(row.get("lower",-90 if angular else -0.5)),-179 if angular else -10,179 if angular else 10)
	var upper := clampf(float(row.get("upper",90 if angular else 0.5)),lower,179 if angular else 10)
	return {"custom":bool(row.get("custom",false)),"pivot":pivot,"axis":clampi(int(row.get("axis",0 if kind=="slider" else 2)),0,2),
		"limited":bool(row.get("limited",false)),"lower":lower,"upper":upper,"exclude_collision":bool(row.get("exclude_collision",true)),
		"breakable":bool(row.get("breakable",false)),"break_impulse":clampf(float(row.get("break_impulse",80)),5,2000),
		"break_distance":clampf(float(row.get("break_distance",0.4)),0.05,2.0)}

static func transform(a: Node3D,b: Node3D,kind: String,row: Dictionary) -> Transform3D:
	if not row.custom:
		return Transform3D(Basis.IDENTITY,(a.global_position+b.global_position)*0.5)
	var local: Array = row.pivot
	var origin := a.to_global(Vector3(float(local[0]),float(local[1]),float(local[2])))
	var direction: Vector3 = (a.global_basis*AXES[int(row.axis)]).normalized()
	var helper := Vector3.UP if absf(direction.dot(Vector3.UP))<0.95 else Vector3.BACK
	var basis: Basis
	if kind=="slider":
		var z: Vector3 = direction.cross(helper).normalized()
		basis = Basis(direction,z.cross(direction).normalized(),z)
	else:
		var x := helper.cross(direction).normalized()
		basis = Basis(x,direction.cross(x).normalized(),direction)
	return Transform3D(basis,origin)

static func configure(joint: Joint3D,row: Dictionary) -> void:
	joint.exclude_nodes_from_collision = row.exclude_collision
	if joint is HingeJoint3D:
		joint.set_flag(HingeJoint3D.FLAG_USE_LIMIT,row.limited)
		joint.set_param(HingeJoint3D.PARAM_LIMIT_LOWER,deg_to_rad(float(row.lower)))
		joint.set_param(HingeJoint3D.PARAM_LIMIT_UPPER,deg_to_rad(float(row.upper)))
	elif joint is SliderJoint3D and row.limited:
		joint.set_param(SliderJoint3D.PARAM_LINEAR_LIMIT_LOWER,float(row.lower))
		joint.set_param(SliderJoint3D.PARAM_LINEAR_LIMIT_UPPER,float(row.upper))
