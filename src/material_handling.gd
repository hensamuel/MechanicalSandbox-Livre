extends RefCounted
var grips := {}

func clear() -> void:
	grips.clear()

func tick(parts: Dictionary,links: Array,delta: float,gravity: float) -> void:
	var connected := {}
	for edge in links:
		if edge.kind in ["weld","hinge","slider","pin","servo_joint","fluid_actuator"]:
			connected[edge.a] = true
			connected[edge.b] = true
	for owner in grips.keys():
		if not parts.has(owner) or not parts.has(grips[owner]):
			grips.erase(owner)
	var claimed := {}
	for owner in grips:
		claimed[grips[owner]] = owner
	for part in parts.values():
		if part.kind=="gripper":
			grip_step(part,parts,connected,claimed,delta,gravity)
		elif part.kind=="conveyor":
			conveyor_step(part,parts)

func grip_step(part,parts: Dictionary,connected: Dictionary,claimed: Dictionary,delta: float,gravity: float) -> void:
	var closing: bool = part.enabled and part.power>0.01 and part.live_input>0.5
	part.grip_closed = move_toward(part.grip_closed,1.0 if closing else 0.0,delta*3.0)
	if not closing:
		if grips.has(part.uid):
			claimed.erase(grips[part.uid])
		grips.erase(part.uid)
		return
	var reach: float = part.grip_reach*part.scale_factor
	var center: Vector3 = part.to_global(Vector3(0,-0.8*part.scale_factor,0))
	if not grips.has(part.uid) and part.grip_closed>=0.65:
		var best := reach
		var candidate := -1
		for item in parts.values():
			if item==part or item.freeze or connected.has(item.uid) or claimed.has(item.uid) or item.mass>part.cargo_limit:
				continue
			if not item.kind in ["rubble","block","beam","plate","weight","tube"]:
				continue
			var d: float = item.global_position.distance_to(center)
			if d<best:
				best = d
				candidate = item.uid
		if candidate>=0:
			grips[part.uid] = candidate
			claimed[candidate] = part.uid
	if not grips.has(part.uid):
		return
	var item = parts[grips[part.uid]]
	var offset: Vector3 = center-item.global_position
	if item.freeze or item.mass>part.cargo_limit or offset.length()>reach*1.8:
		claimed.erase(item.uid)
		grips.erase(part.uid)
		return
	var strength: float = part.grip_force*clampf(part.power,0,1)
	var relative: Vector3 = item.linear_velocity-part.linear_velocity
	var force: Vector3 = (offset*item.mass*35.0-relative*item.mass*10.0+Vector3.UP*item.mass*gravity).limit_length(strength)
	item.apply_central_force(force)
	if not part.freeze:
		part.apply_force(-force,center-part.global_position)

func conveyor_step(part,parts: Dictionary) -> void:
	if not part.enabled or absf(part.rpm)<0.1 or part.available_torque<=0:
		return
	var forward: Vector3 = -part.global_basis.z.normalized()
	var scale_value: float = part.scale_factor
	var speed: float = clampf(part.rpm*TAU/60.0*0.18*scale_value,-5,5)
	var loads := []
	for item in parts.values():
		if item==part or item.freeze:
			continue
		var local: Vector3 = part.to_local(item.global_position)/scale_value
		if absf(local.x)>0.65 or absf(local.z)>1.3:
			continue
		var half: float = item.placement_half(part.global_basis.y.normalized())/scale_value
		var bottom: float = local.y-half
		if bottom>=0.15 and bottom<=0.48 and local.y>0.15:
			loads.append(item)
	if loads.is_empty():
		return
	var max_force: float = minf(part.thrust,part.available_torque/maxf(0.05,0.18*scale_value))/loads.size()
	for item in loads:
		var rel: Vector3 = item.linear_velocity-part.linear_velocity
		var force := forward*clampf((speed-rel.dot(forward))*item.mass*8,-max_force,max_force)
		item.apply_central_force(force)
		if not part.freeze:
			part.apply_force(-force,item.global_position-part.global_position)
