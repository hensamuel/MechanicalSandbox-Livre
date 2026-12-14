extends RefCounted
const Catalog = preload("res://src/catalog.gd")

static func segment(mesh: ImmediateMesh,a: Vector3,b: Vector3,color: Color) -> void:
	mesh.surface_set_color(color)
	mesh.surface_add_vertex(a)
	mesh.surface_set_color(color)
	mesh.surface_add_vertex(b)

static func draw_link(mesh: ImmediateMesh,a,b,edge: Dictionary,color: Color,time: float = 0.0,animated: bool = false) -> void:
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
				if animated and absf(a.rpm)>0.1:
					var phase: float = time*a.rpm*TAU/60.0*ra
					markers(mesh,pa+n1*ra,pb+n1*signed_rb,axis,color,phase)
					markers(mesh,pb+n2*signed_rb,pa+n2*ra,axis,color,phase)
				return
	if kind in ["rope","winch_cable","physical_rope"]:
		var slack := clampf(float(edge.length)-pa.distance_to(pb),0,3)
		var last := pa
		for i in range(1,13):
			var t := float(i)/12.0
			var point := pa.lerp(pb,t)+Vector3.DOWN*4*t*(1-t)*slack*0.5
			segment(mesh,last,point,color)
			last = point
		return
	if kind in ["wire","terminal_p","terminal_n","hose","signal","water_intake","water_outlet"]:
		var offset := Vector3(0,0.25,0)
		if kind in ["terminal_p","terminal_n"]:
			pa += a.global_basis*Vector3(-0.18 if kind=="terminal_p" else 0.18,0.25,0)
			pb += Vector3.UP*0.12
		else:
			pa += offset
			pb += offset
		var sag := minf(pa.distance_to(pb)*0.08,0.4)
		var last := pa
		for i in range(1,7):
			var t := float(i)/6
			var point := pa.lerp(pb,t)+Vector3.DOWN*sag*4*t*(1-t)
			segment(mesh,last,point,color)
			last = point
		return
	segment(mesh,pa+Vector3.UP*0.35,pb+Vector3.UP*0.35,color)

static func pitch_radius(part) -> float:
	if part.kind == "pulley":
		return 0.4*part.scale_factor
	if part.kind in ["gear","sprocket"]:
		return part.pitch_radius()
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

static func markers(mesh: ImmediateMesh,a: Vector3,b: Vector3,axis: Vector3,color: Color,phase: float) -> void:
	var length := a.distance_to(b)
	if length<0.05:
		return
	var count := clampi(int(length/0.25),2,18)
	for i in count:
		var t := fposmod(float(i)/count+phase/length,1.0)
		var point := a.lerp(b,t)
		segment(mesh,point-axis*0.035,point+axis*0.035,color.lightened(0.45))
