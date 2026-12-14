extends RefCounted
## Independent rigid capsules, joined at their endpoints.
const Catalog = preload("res://src/catalog.gd")
const MAX_ROPES = 4
const MAX_SEGMENTS = 12
var ropes: Array[Dictionary] = []

func build(parent: Node3D,parts: Dictionary,links: Array,gravity: float) -> void:
	clear(parent)
	for edge in links:
		if edge.kind!="physical_rope" or not parts.has(edge.a) or not parts.has(edge.b):
			continue
		if ropes.size()>=MAX_ROPES:
			break
		var a: RigidBody3D = parts[edge.a]
		var b: RigidBody3D = parts[edge.b]
		var start := a.global_position
		var finish := b.global_position
		var distance := start.distance_to(finish)
		if distance<0.05:
			continue
		var settings := sanitize(edge.get("rope",{}),distance)
		var count: int = settings.segments
		var length := maxf(distance,minf(18.0,float(edge.length)))
		var sag_axis := Vector3.DOWN.slide((finish-start).normalized()).normalized()
		if sag_axis.length_squared()<0.01:
			sag_axis = Vector3.RIGHT
		var low := 0.0
		var high := length
		for i in 14:
			var mid := (low+high)*0.5
			if path_length(start,finish,sag_axis,mid,count)>length:
				high = mid
			else:
				low = mid
		var points: Array[Vector3] = []
		for i in range(count+1):
			var t := float(i)/count
			points.append(start.lerp(finish,t)+sag_axis*4*t*(1-t)*(low+high)*0.5)
		var bodies: Array[RigidBody3D] = []
		var joints: Array[Joint3D] = []
		for i in count:
			var from := points[i]
			var to := points[i+1]
			var axis := (to-from).normalized()
			var helper := Vector3.RIGHT if absf(axis.dot(Vector3.RIGHT))<0.95 else Vector3.BACK
			var x := helper.cross(axis).normalized()
			var basis := Basis(x,axis,x.cross(axis).normalized())
			var span := from.distance_to(to)
			var radius := minf(float(settings.radius),span*0.20)
			var body := RigidBody3D.new()
			body.mass = maxf(0.025,span*float(settings.density))
			body.gravity_scale = gravity/9.8
			body.collision_layer = 8
			body.collision_mask = 9 if settings.self_collision else 1
			body.linear_damp = 0.8
			body.angular_damp = 0.8
			body.continuous_cd = true
			var collider := CollisionShape3D.new()
			var capsule := CapsuleShape3D.new()
			capsule.radius = radius
			capsule.height = span
			collider.shape = capsule
			body.add_child(collider)
			var visual := MeshInstance3D.new()
			var mesh := CapsuleMesh.new()
			mesh.radius = radius
			mesh.height = span
			mesh.radial_segments = 8
			mesh.rings = 3
			visual.mesh = mesh
			visual.material_override = Catalog.material(Color("#b7a58a"))
			body.add_child(visual)
			parent.add_child(body)
			body.global_transform = Transform3D(basis,(from+to)*0.5)
			# Rope segments collide with terrain and other machine bodies, but not their endpoint parts.
			body.add_collision_exception_with(a)
			body.add_collision_exception_with(b)
			bodies.append(body)
		for i in range(count+1):
			var left: RigidBody3D = a if i==0 else bodies[i-1]
			var right: RigidBody3D = b if i==count else bodies[i]
			var joint := PinJoint3D.new()
			parent.add_child(joint)
			joint.global_position = points[i]
			joint.node_a = joint.get_path_to(left)
			joint.node_b = joint.get_path_to(right)
			joint.exclude_nodes_from_collision = true
			joints.append(joint)
		ropes.append({"a":edge.a,"b":edge.b,"bodies":bodies,"joints":joints})

static func path_length(a: Vector3,b: Vector3,axis: Vector3,sag: float,count: int) -> float:
	var last := a
	var length := 0.0
	for i in range(1,count+1):
		var t := float(i)/count
		var p := a.lerp(b,t)+axis*4*t*(1-t)*sag
		length += p.distance_to(last)
		last = p
	return length

func remove_at(parent: Node3D,index: int) -> void:
	var row: Dictionary = ropes[index]
	for joint in row.joints:
		if is_instance_valid(joint):
			parent.remove_child(joint)
			joint.queue_free()
	for body in row.bodies:
		if is_instance_valid(body):
			parent.remove_child(body)
			body.queue_free()
	ropes.remove_at(index)

func forget(parent: Node3D,id: int) -> void:
	for i in range(ropes.size()-1,-1,-1):
		if id in [ropes[i].a,ropes[i].b]:
			remove_at(parent,i)

func clear(parent: Node3D) -> void:
	for i in range(ropes.size()-1,-1,-1):
		remove_at(parent,i)

func body_count() -> int:
	var n := 0
	for row in ropes:
		n += row.bodies.size()
	return n

func points() -> Array:
	var result: Array = []
	for row in ropes:
		for body in row.bodies:
			if is_instance_valid(body):
				result.append(body.global_position)
	return result

static func sanitize(raw,distance: float) -> Dictionary:
	var row: Dictionary = raw if raw is Dictionary else {}
	return {"segments":clampi(int(row.get("segments",ceili(distance/0.6))),3,MAX_SEGMENTS),
		"radius":clampf(float(row.get("radius",0.065)),0.025,0.12),
		"density":clampf(float(row.get("density",0.16)),0.05,0.8),
		"self_collision":bool(row.get("self_collision",false))}
