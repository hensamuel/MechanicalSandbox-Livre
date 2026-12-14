extends RefCounted
const NAMES = ["Limpo","Nublado","Chuva"]
var mode := 0
var hour := 14.0
var cycling := false
var day_minutes := 12.0
var rain: CPUParticles3D
var lamp: OmniLight3D
var timer := 0.0
var rain_detail := 160

func setup(parent: Node3D) -> void:
	rain = CPUParticles3D.new()
	rain.amount = rain_detail
	rain.lifetime = 1.25
	rain.emitting = false
	rain.local_coords = false
	rain.emission_shape = CPUParticles3D.EMISSION_SHAPE_BOX
	rain.emission_box_extents = Vector3(10,0.1,10)
	rain.direction = Vector3.DOWN
	rain.spread = 5
	rain.gravity = Vector3(0,-8,0)
	rain.initial_velocity_min = 10
	rain.initial_velocity_max = 13
	var mesh := BoxMesh.new()
	mesh.size = Vector3(0.025,0.34,0.025)
	var mat := StandardMaterial3D.new()
	mat.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	mat.albedo_color = Color("#8aabbc")
	mesh.material = mat
	rain.mesh = mesh
	parent.add_child(rain)
	lamp = OmniLight3D.new()
	lamp.light_color = Color("#dce7ff")
	lamp.light_energy = 1.4
	lamp.omni_range = 13
	lamp.shadow_enabled = false
	lamp.visible = false
	parent.add_child(lamp)

func tick(delta: float,env: Environment,sun: DirectionalLight3D,position: Vector3,open: bool,active: bool,low: bool,flashlight: bool) -> void:
	if cycling and active:
		hour = fposmod(hour+delta*24.0/maxf(day_minutes*60.0,1.0),24)
	rain.position = position+Vector3(0,9,0)
	rain.emitting = open and mode==2 and not low and rain_detail>0
	lamp.position = position
	lamp.visible = flashlight
	timer += delta
	if timer<0.15:
		return
	timer = 0
	if not open:
		env.background_color = Color("#252d3b")
		env.ambient_light_color = Color("#dce7ff")
		env.ambient_light_energy = 0.85
		sun.light_energy = 0.8
		sun.rotation_degrees = Vector3(-55,-35,0)
		return
	var daylight := clampf(sin((hour-6)*TAU/24.0)*1.25,0,1)
	var cloud := [1.0,0.68,0.48][mode] as float
	env.background_color = Color("#142034").lerp(Color("#87b4cf"),daylight).lerp(Color("#626e80"),(1-cloud)*daylight)
	env.ambient_light_color = Color("#8eabda").lerp(Color("#e7efff"),daylight)
	env.ambient_light_energy = 0.25+daylight*0.6*cloud
	sun.light_energy = daylight*cloud*1.1
	sun.rotation_degrees = Vector3(-maxf(6,daylight*65),hour*15,0)

func serialize() -> Dictionary:
	return {"mode":mode,"hour":hour,"cycling":cycling,"day_minutes":day_minutes}

func restore(raw) -> void:
	var row: Dictionary = raw if raw is Dictionary else {}
	mode = clampi(int(row.get("mode",0)),0,2)
	hour = fposmod(float(row.get("hour",14)),24)
	cycling = bool(row.get("cycling",false))
	day_minutes = clampf(float(row.get("day_minutes",12)),1,60)
	timer = 1

func set_rain_detail(amount: int) -> void:
	rain_detail = clampi(amount,0,240)
	if is_instance_valid(rain):
		rain.amount = maxi(1,rain_detail)
		if rain_detail==0:
			rain.emitting = false
