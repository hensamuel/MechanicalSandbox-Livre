extends RefCounted
const Catalog = preload("res://src/catalog.gd")

static func segment(mesh: ImmediateMesh,a: Vector3,b: Vector3,color: Color) -> void:
	mesh.surface_set_color(color)
	mesh.surface_add_vertex(a)
	mesh.surface_set_color(color)
	mesh.surface_add_vertex(b)

static func draw_link(mesh: ImmediateMesh,a,b,edge: Dictionary,color: Color) -> void:
	var pa: Vector3 = a.global_position
	var pb: Vector3 = b.global_position
	var kind: String = edge.kind
	if kind in ["belt","cross_belt","chain"]:
		var axis: Vector3 = a.global_basis.y.normalized()
		var axis_b: Vector3 = b.global_basis.y.normalized()
		var direction := pb-pa
		var distance := direction.length()
		if distance>0.05 and absf(axis.dot(axis_b))>0.98 and absf(direction.normalized().dot(axis))<0.1:
			var ra := pitch_radius(a)
			var rb := pitch_radius(b)
			var radial := direction.normalized()
			var tangent := axis.cross(radial).normalized()
			var signed_rb := -rb if kind=="cross_belt" else rb
			var ratio := (ra-signed_rb)/distance
			if absf(ratio)<0.99:
				var c := sqrt(1-ratio*ratio)
				var n1 := radial*ratio+tangent*c
				var n2 := radial*ratio-tangent*c
				segment(mesh,pa+n1*ra,pb+n1*signed_rb,color)
				segment(mesh,pa+n2*ra,pb+n2*signed_rb,color)
				draw_arc(mesh,pa,axis,n1,n2,ra,-radial,color)
				draw_arc(mesh,pb,axis,n1*signf(signed_rb),n2*signf(signed_rb),rb,radial,color)
				return
	if kind == "rope":
		var slack := clampf(float(edge.length)-pa.distance_to(pb),0,3)
		var last := pa
		for i in range(1,13):
			var t := float(i)/12.0
			var point := pa.lerp(pb,t)+Vector3.DOWN*4*t*(1-t)*slack*0.5
			segment(mesh,last,point,color)
			last = point
		return
	segment(mesh,pa+Vector3.UP*0.35,pb+Vector3.UP*0.35,color)

static func pitch_radius(part) -> float:
	if part.kind == "pulley":
		return 0.4*part.scale_factor
	if part.kind in ["gear","sprocket"]:
		return Catalog.radius(part.teeth)*part.scale_factor
	return 0.25*part.scale_factor

static func draw_arc(mesh: ImmediateMesh,center: Vector3,axis: Vector3,start: Vector3,end: Vector3,radius: float,outward: Vector3,color: Color) -> void:
	var angle := start.signed_angle_to(end,axis)
	if start.rotated(axis,angle*0.5).dot(outward)<0:
		angle -= TAU*signf(angle)
	var last := center+start*radius
	for i in range(1,13):
		var point := center+start.rotated(axis,angle*float(i)/12.0)*radius
		segment(mesh,last,point,color)
		last = point
