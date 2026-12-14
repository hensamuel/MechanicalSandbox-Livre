extends RefCounted
## Discrete stretch-only cable with variable rest length. No pin-joint resizing.
## Each internal node is a collision sphere; spans transmit equal/opposite forces.
const Catalog = preload("res://src/catalog.gd")
const MAX_CABLES = 2
const MAX_NODES = 12
var cables: Array[Dictionary] = []

func build(parent: Node3D,parts: Dictionary,network,gravity: float) -> void:
	clear(parent,network)
	for edge in network.links:
		if edge.kind!="winch_cable" or not bool(edge.get("segmented",false)) or cables.size()>=MAX_CABLES:
			continue
		var a: RigidBody3D = parts[edge.a]
		var b: RigidBody3D = parts[edge.b]
		# Guides use the existing ideal route solver, never both force models.
		if network.cable_route(a,b,parts).size()!=2:
			continue
		var distance := a.global_position.distance_to(b.global_position)
		if distance<0.5 or distance>12.0:
			continue
		var settings := sanitize(edge.get("cable",{}))
		var count: int = settings.nodes
		var nodes: Array[RigidBody3D] = []
		var meshes: Array[MeshInstance3D] = []
		if bool(edge.get("route_pending",false)):
			edge.length = clampf(distance,a.cable_min,a.cable_max)
		var length := clampf(float(edge.length),a.cable_min,a.cable_max)
		var axis := (b.global_position-a.global_position).normalized()
		var sag_axis := Vector3.DOWN.slide(axis).normalized()
		if sag_axis.length_squared()<0.01:
			sag_axis = Vector3.RIGHT.slide(axis).normalized()
		var slack := initial_sag(a.global_position,b.global_position,sag_axis,length,count+1)
		var node_radius := minf(float(settings.radius),distance/float(count+1)*0.4)
		for i in count:
			var body := RigidBody3D.new()
			body.mass = 0.30
			body.gravity_scale = gravity/9.8
			body.collision_layer = 8
			body.collision_mask = 1
			body.linear_damp = 1.8
			body.continuous_cd = true
			var collision := CollisionShape3D.new()
			var sphere := SphereShape3D.new()
			sphere.radius = node_radius
			collision.shape = sphere
			body.add_child(collision)
			parent.add_child(body)
			var t := float(i+1)/(count+1)
			body.global_position = a.global_position.lerp(b.global_position,t)+sag_axis*4*t*(1-t)*slack
			body.add_collision_exception_with(a)
			body.add_collision_exception_with(b)
			nodes.append(body)
		for i in range(count+1):
			var visual := MeshInstance3D.new()
			var cylinder := CylinderMesh.new()
			cylinder.top_radius = node_radius
			cylinder.bottom_radius = node_radius
			cylinder.height = 1.0
			cylinder.radial_segments = 6
			cylinder.rings = 1
			visual.mesh = cylinder
			visual.material_override = Catalog.material(Color("#b7a58a"))
			parent.add_child(visual)
			meshes.append(visual)
		cables.append({"a":edge.a,"b":edge.b,"edge":edge,"nodes":nodes,"meshes":meshes,"tension":0.0})
		network.segmented_active[edge.a] = true
		edge.route_pending = false
		update_visual(cables.back(),parts)

static func sanitize(raw) -> Dictionary:
	var row: Dictionary = raw if raw is Dictionary else {}
	return {"nodes":clampi(int(row.get("nodes",8)),3,MAX_NODES),"radius":clampf(float(row.get("radius",0.055)),0.025,0.09)}

func chain(row: Dictionary,parts: Dictionary) -> Array:
	var result: Array = [parts[row.a]]
	result.append_array(row.nodes)
	result.append(parts[row.b])
	return result

func tick(parts: Dictionary,delta: float,gravity: float) -> void:
	for row in cables:
		if not parts.has(row.a) or not parts.has(row.b):
			continue
		var a = parts[row.a]
		var edge: Dictionary = row.edge
		var bodies := chain(row,parts)
		var length := clampf(float(edge.length),a.cable_min,a.cable_max)
		var drum: float = maxf(0.03,a.drum_radius*a.scale_factor)
		var motor_limit: float = minf(a.cable_strength,a.available_torque/drum)
		var powered: bool = a.enabled and absf(a.rpm)>0.1 and motor_limit>0
		var actual := 0.0
		for i in range(1,bodies.size()):
			actual += bodies[i-1].global_position.distance_to(bodies[i].global_position)
		if powered:
			# Limit reel speed to keep discrete constraints stable.
			var travel := clampf(a.rpm*TAU/60.0*drum,-2.0,2.0)*delta
			if travel<0 or float(row.tension)<motor_limit:
				length = clampf(length-travel,a.cable_min,a.cable_max)
		elif not a.cable_brake:
			length = clampf(maxf(length,actual),a.cable_min,a.cable_max)
		edge.length = length
		a.cable_length = length
		var span := length/float(bodies.size()-1)
		var limit: float = a.cable_strength if a.cable_brake else (motor_limit if powered else 0.0)
		# A conservative stiffness/damping pair for 60 Hz with 0.3 kg internal bodies.
		var maximum := 0.0
		for i in range(1,bodies.size()):
			var left: RigidBody3D = bodies[i-1]
			var right: RigidBody3D = bodies[i]
			var difference := right.global_position-left.global_position
			var distance := difference.length()
			if distance<=span or distance<0.001:
				continue
			var axis := difference/distance
			var speed := (right.linear_velocity-left.linear_velocity).dot(axis)
			var tension := clampf((distance-span)*100.0+speed*4.0,0,limit)
			maximum = maxf(maximum,tension)
			if not left.freeze:
				left.apply_central_force(axis*tension)
			if not right.freeze:
				right.apply_central_force(-axis*tension)
		row.tension = maximum
		a.cable_tension = maximum
		for body in row.nodes:
			body.gravity_scale = gravity/9.8
		update_visual(row,parts)

func update_visual(row: Dictionary,parts: Dictionary) -> void:
	var bodies := chain(row,parts)
	for i in row.meshes.size():
		var visual: MeshInstance3D = row.meshes[i]
		var start: Vector3 = bodies[i].global_position
		var finish: Vector3 = bodies[i+1].global_position
		var difference := finish-start
		var distance := difference.length()
		visual.visible = distance>0.001
		if not visual.visible:
			continue
		var axis := difference/distance
		var helper := Vector3.RIGHT if absf(axis.dot(Vector3.RIGHT))<0.95 else Vector3.BACK
		var x := helper.cross(axis).normalized()
		visual.global_transform = Transform3D(Basis(x,axis*distance,x.cross(axis).normalized()),(start+finish)*0.5)

func remove_at(parent: Node3D,network,index: int) -> void:
	var row: Dictionary = cables[index]
	network.segmented_active.erase(row.a)
	for node in row.nodes+row.meshes:
		if is_instance_valid(node):
			parent.remove_child(node)
			node.queue_free()
	cables.remove_at(index)

func forget(parent: Node3D,network,id: int) -> void:
	for i in range(cables.size()-1,-1,-1):
		if id in [cables[i].a,cables[i].b]:
			remove_at(parent,network,i)

func clear(parent: Node3D,network) -> void:
	for i in range(cables.size()-1,-1,-1):
		remove_at(parent,network,i)
	network.segmented_active.clear()

func points() -> Array:
	var result: Array = []
	for row in cables:
		for body in row.nodes:
			result.append(body.global_position)
			result.append(body.global_position+body.linear_velocity*0.5)
	return result

func body_count() -> int:
	var count := 0
	for row in cables:
		count += row.nodes.size()
	return count

static func sag_length(start: Vector3,finish: Vector3,axis: Vector3,sag: float,spans: int) -> float:
	var previous := start
	var length := 0.0
	for i in range(1,spans+1):
		var t := float(i)/spans
		var point := start.lerp(finish,t)+axis*4*t*(1-t)*sag
		length += previous.distance_to(point)
		previous = point
	return length

static func initial_sag(start: Vector3,finish: Vector3,axis: Vector3,length: float,spans: int) -> float:
	if length<=start.distance_to(finish):
		return 0.0
	# Bound initial excursion so a very long cable does not spawn far outside the workshop.
	var low := 0.0
	var high := minf(3.0,length*0.5)
	if sag_length(start,finish,axis,high,spans)<=length:
		return high
	for i in 16:
		var middle := (low+high)*0.5
		if sag_length(start,finish,axis,middle,spans)>length:
			high = middle
		else:
			low = middle
	return low
