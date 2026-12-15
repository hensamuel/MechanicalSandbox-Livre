extends RefCounted
## Catálogo e geometrias compartilhadas. Unidade: metro.
const ITEMS = {
	"block": {"name":"Bloco", "size":Vector3(1,1,1), "mass":2.0, "color":Color("#8299ac")},
	"beam": {"name":"Viga", "size":Vector3(2,0.25,0.25), "mass":1.0, "color":Color("#b1bac2")},
	"wheel": {"name":"Roda", "size":Vector3(1,1,0.32), "mass":1.0, "color":Color("#414754")},
	"gear": {"name":"Engrenagem", "size":Vector3(1,0.28,1), "mass":1.0, "color":Color("#e1b168")},
	"motor": {"name":"Motor", "size":Vector3(0.75,0.5,0.75), "mass":2.0, "color":Color("#789be7")},
	"battery": {"name":"Bateria", "size":Vector3(0.8,0.5,0.6), "mass":2.0, "color":Color("#69c6a4")},
	"propeller": {"name":"Hélice", "size":Vector3(1.4,0.25,1.4), "mass":1.0, "color":Color("#c3d4df")},
	"display": {"name":"Display RPM", "size":Vector3(0.85,0.45,0.25), "mass":0.5, "color":Color("#364451")},
	"plate": {"name":"Placa", "size":Vector3(2,0.15,2), "mass":2.0, "color":Color("#8092a8")},
	"axle": {"name":"Eixo", "size":Vector3(0.18,1.4,0.18), "mass":0.5, "color":Color("#b5bec9")},
	"pulley": {"name":"Polia", "size":Vector3(0.8,0.24,0.8), "mass":0.6, "color":Color("#c9a586")},
	"sprocket": {"name":"Roda dentada", "size":Vector3(1,0.28,1), "mass":1.0, "color":Color("#c0c7ce")},
	"switch": {"name":"Interruptor", "size":Vector3(0.55,0.25,0.55), "mass":0.25, "color":Color("#e0ad55")},
	"lamp": {"name":"Lâmpada", "size":Vector3(0.45,0.45,0.45), "mass":0.25, "color":Color("#b6c4ce")},
	"weight": {"name":"Contrapeso", "size":Vector3(0.8,0.8,0.8), "mass":12.0, "color":Color("#646b77")},
	"sensor": {"name":"Sensor distância", "size":Vector3(0.45,0.35,0.45), "mass":0.3, "color":Color("#5ebbc5")},
	"servo": {"name":"Servo", "size":Vector3(0.65,0.45,0.65), "mass":1.0, "color":Color("#bc91e6")},
	"thruster": {"name":"Propulsor", "size":Vector3(0.55,0.9,0.55), "mass":1.5, "color":Color("#da886f")},
	"spring": {"name":"Mola", "size":Vector3(0.35,0.85,0.35), "mass":0.5, "color":Color("#b6d1d9")},
	"piston": {"name":"Atuador", "size":Vector3(0.35,1.2,0.35), "mass":1.5, "color":Color("#95adb9")},
	"generator": {"name":"Gerador", "size":Vector3(0.7,0.5,0.7), "mass":2.0, "color":Color("#7eb9a3")},
	"brake": {"name":"Freio", "size":Vector3(0.8,0.3,0.8), "mass":1.5, "color":Color("#d17e7e")},
	"clutch": {"name":"Embreagem", "size":Vector3(0.7,0.3,0.7), "mass":1.0, "color":Color("#b9a0a2")},
	"flywheel": {"name":"Volante", "size":Vector3(1.1,0.2,1.1), "mass":4.0, "color":Color("#abb9c9")},
	"timer": {"name":"Temporizador", "size":Vector3(0.5,0.3,0.5), "mass":0.3, "color":Color("#b19be1")},
	"logic": {"name":"Porta lógica", "size":Vector3(0.5,0.3,0.5), "mass":0.3, "color":Color("#9c8ee1")},
	"resistor": {"name":"Resistor", "size":Vector3(0.6,0.2,0.25), "mass":0.2, "color":Color("#caac83")},
	"fuse": {"name":"Fusível", "size":Vector3(0.55,0.2,0.25), "mass":0.2, "color":Color("#c5d8cf")},
	"relay": {"name":"Relé", "size":Vector3(0.5,0.3,0.5), "mass":0.3, "color":Color("#d2a368")},
	"meter": {"name":"Medidor", "size":Vector3(0.85,0.45,0.25), "mass":0.5, "color":Color("#364451")},
	"wing": {"name":"Asa", "size":Vector3(2,0.12,0.65), "mass":0.5, "color":Color("#d0d8df")},
	"float": {"name":"Flutuador", "size":Vector3(1.6,0.55,0.55), "mass":0.5, "color":Color("#80c5d8")},
	"tube": {"name":"Tubo", "size":Vector3(0.3,1.8,0.3), "mass":0.6, "color":Color("#a0aeba")},
	"lever": {"name":"Alavanca analógica", "size":Vector3(0.6,0.22,0.6), "mass":0.3, "color":Color("#65778a")},
	"button": {"name":"Botão momentâneo", "size":Vector3(0.45,0.25,0.45), "mass":0.2, "color":Color("#c85e54")},
	"pot": {"name":"Potenciômetro", "size":Vector3(0.45,0.25,0.45), "mass":0.2, "color":Color("#788a9c")},
	"comparator": {"name":"Comparador", "size":Vector3(0.6,0.25,0.45), "mass":0.2, "color":Color("#6e9d86")},
	"signal_math": {"name":"Operação analógica", "size":Vector3(0.6,0.25,0.45), "mass":0.2, "color":Color("#8f84ac")},
	"led": {"name":"LED", "size":Vector3(0.25,0.3,0.25), "mass":0.1, "color":Color("#7cba90")},
	"speed_sensor": {"name":"Sensor velocidade", "size":Vector3(0.45,0.3,0.45), "mass":0.2, "color":Color("#5ebbc5")},
	"tilt_sensor": {"name":"Sensor inclinação", "size":Vector3(0.45,0.3,0.45), "mass":0.2, "color":Color("#5ebbc5")},
	"camera": {"name":"Câmera", "size":Vector3(0.55,0.4,0.6), "mass":0.4, "color":Color("#546779")},
	"gearbox": {"name":"Caixa de redução", "size":Vector3(0.8,0.55,0.8), "mass":2.0, "color":Color("#9d927a")},
	"track": {"name":"Esteira de tração", "size":Vector3(0.5,0.65,1.8), "mass":3.0, "color":Color("#46505b")},
	"reservoir": {"name":"Reservatório de óleo", "size":Vector3(0.75,0.8,0.65), "mass":2.0, "color":Color("#537f86")},
	"air_tank": {"name":"Reservatório de ar", "size":Vector3(0.65,1.0,0.65), "mass":2.0, "color":Color("#7697ad")},
	"pump": {"name":"Bomba hidráulica", "size":Vector3(0.7,0.55,0.7), "mass":2.0, "color":Color("#537f86")},
	"compressor": {"name":"Compressor", "size":Vector3(0.7,0.6,0.7), "mass":2.0, "color":Color("#7697ad")},
	"valve": {"name":"Válvula proporcional", "size":Vector3(0.6,0.35,0.6), "mass":0.6, "color":Color("#a48d66")},
	"hydraulic": {"name":"Cilindro hidráulico", "size":Vector3(0.4,1.0,0.4), "mass":1.5, "color":Color("#537f86")},
	"pneumatic": {"name":"Cilindro pneumático", "size":Vector3(0.35,1.0,0.35), "mass":1.0, "color":Color("#7697ad")},
	"gauge": {"name":"Manômetro", "size":Vector3(0.55,0.55,0.2), "mass":0.3, "color":Color("#596776")},
	"pwm": {"name":"Gerador PWM", "size":Vector3(0.5,0.25,0.5), "mass":0.2, "color":Color("#8f84ac")},
	"counter": {"name":"Contador de pulsos", "size":Vector3(0.5,0.3,0.5), "mass":0.2, "color":Color("#8f84ac")},
	"filter": {"name":"Filtro RC de sinal", "size":Vector3(0.5,0.25,0.5), "mass":0.2, "color":Color("#8f84ac")},
	"diode": {"name":"Diodo", "size":Vector3(0.45,0.2,0.25), "mass":0.1, "color":Color("#5a626b")},
	"differential": {"name":"Diferencial", "size":Vector3(1.0,0.55,0.65), "mass":2.0, "color":Color("#9d927a")},
	"planetary": {"name":"Redutor planetário", "size":Vector3(0.9,0.4,0.9), "mass":2.0, "color":Color("#9d927a")},
	"bevel": {"name":"Engrenagem cônica", "size":Vector3(1,0.45,1), "mass":1.0, "color":Color("#d9b376")},
	"worm": {"name":"Parafuso sem-fim", "size":Vector3(0.55,1.0,0.55), "mass":0.8, "color":Color("#a9b7c2")},
	"rack": {"name":"Cremalheira", "size":Vector3(0.35,0.30,1.8), "mass":0.8, "color":Color("#b8c4ce")},
	"crank": {"name":"Manivela excêntrica", "size":Vector3(0.9,0.25,0.9), "mass":1.0, "color":Color("#c6a477")},
	"damper": {"name":"Amortecedor", "size":Vector3(0.35,0.9,0.35), "mass":1.2, "color":Color("#7d9bad")},
	"voltmeter": {"name":"Voltímetro", "size":Vector3(0.85,0.45,0.25), "mass":0.5, "color":Color("#364451")},
	"torque_meter": {"name":"Medidor de torque", "size":Vector3(0.85,0.45,0.25), "mass":0.5, "color":Color("#364451")},
	"circuit_node": {"name":"Nó elétrico", "size":Vector3(0.32,0.16,0.32), "mass":0.1, "color":Color("#c5ad74")},
	"ground": {"name":"Terra elétrico", "size":Vector3(0.32,0.16,0.32), "mass":0.1, "color":Color("#71818d")},
	"capacitor": {"name":"Capacitor", "size":Vector3(0.35,0.55,0.35), "mass":0.2, "color":Color("#607787")},
	"transistor": {"name":"Transistor controlado", "size":Vector3(0.48,0.28,0.35), "mass":0.2, "color":Color("#58636c")},
	"controller": {"name":"Controlador programável", "size":Vector3(0.8,0.3,0.55), "mass":0.4, "color":Color("#66857e")},
	"drill": {"name":"Broca de escavação", "size":Vector3(0.8,1.3,0.8), "mass":2.5, "color":Color("#b2a17e")},
	"rubble": {"name":"Fragmento de rocha", "size":Vector3(0.55,0.48,0.60), "mass":3.0, "color":Color("#969187")},
	"gripper": {"name":"Garra elétrica", "size":Vector3(0.9,0.35,0.65), "mass":2.0, "color":Color("#bca16e")},
	"bucket": {"name":"Caçamba aberta", "size":Vector3(1.4,0.85,1.5), "mass":3.0, "color":Color("#b69b66")},
	"conveyor": {"name":"Esteira transportadora", "size":Vector3(1.2,0.55,2.5), "mass":4.0, "color":Color("#697a85")},
	"winch": {"name":"Guincho mecânico", "size":Vector3(0.95,0.65,0.85), "mass":3.5, "color":Color("#8995a0")},
	"hook": {"name":"Gancho de içamento", "size":Vector3(0.35,0.55,0.30), "mass":0.6, "color":Color("#c6ae76")},
	"water_pump": {"name":"Bomba de água ambiental", "size":Vector3(0.8,0.7,0.7), "mass":3.0, "color":Color("#578b9d")},
	"water_port": {"name":"Terminal de captação / descarga", "size":Vector3(0.35,0.3,0.35), "mass":0.5, "color":Color("#94b4c1")},
	"strut": {"name":"Suspensão telescópica", "size":Vector3(0.32,0.48,0.32), "mass":1.2, "color":Color("#bc995e")},
	"wheel_hub": {"name":"Manga de eixo", "size":Vector3(0.24,0.32,0.28), "mass":0.8, "color":Color("#8594a4")},
	"accel_sensor": {"name":"Sensor de aceleração", "size":Vector3(0.42,0.28,0.42), "mass":0.2, "color":Color("#5ebbc5")},
	"gyro_sensor": {"name":"Sensor de rotação angular", "size":Vector3(0.42,0.28,0.42), "mass":0.2, "color":Color("#68a6c6")},
	"altitude_sensor": {"name":"Sensor de altitude", "size":Vector3(0.42,0.28,0.42), "mass":0.2, "color":Color("#88b9ab")},
	"water_sensor": {"name":"Sensor de profundidade de água", "size":Vector3(0.42,0.28,0.42), "mass":0.2, "color":Color("#5796b8")}

}

const EXTRA_SENSORS = ["accel_sensor","gyro_sensor","altitude_sensor","water_sensor"]

static func sensor_unit(kind: String) -> String:
	match kind:
		"accel_sensor": return "m/s²"
		"gyro_sensor": return "°/s"
		_: return "m"

static func rotor(kind: String) -> bool:
	return kind in ["gear", "motor", "propeller", "pulley", "sprocket", "axle", "wheel", "generator", "servo", "brake", "clutch", "flywheel", "gearbox", "track", "differential", "planetary", "bevel", "worm", "rack", "crank", "drill", "conveyor", "winch", "water_pump"]

static func radius(teeth: int) -> float:
	return float(teeth) * 0.04

static var box_cache := {}
static var cylinder_cache := {}

static func material(color: Color) -> StandardMaterial3D:
	var mat := StandardMaterial3D.new()
	mat.albedo_color = color
	mat.roughness = 0.8
	return mat

static func box(parent: Node3D, size: Vector3, color: Color, offset := Vector3.ZERO) -> MeshInstance3D:
	var node := MeshInstance3D.new()
	var mesh: BoxMesh
	if box_cache.has(size):
		mesh = box_cache[size]
	else:
		mesh = BoxMesh.new()
		mesh.size = size
		if box_cache.size()<256:
			box_cache[size] = mesh
	node.mesh = mesh
	node.material_override = material(color)
	node.position = offset
	parent.add_child(node)
	return node

static func cylinder(parent: Node3D, radius_value: float, height: float, color: Color) -> MeshInstance3D:
	var node := MeshInstance3D.new()
	var key := Vector2(radius_value,height)
	var mesh: CylinderMesh
	if cylinder_cache.has(key):
		mesh = cylinder_cache[key]
	else:
		mesh = CylinderMesh.new()
		mesh.top_radius = radius_value
		mesh.bottom_radius = radius_value
		mesh.height = height
		mesh.radial_segments = 24
		mesh.rings = 1
		if cylinder_cache.size()<256:
			cylinder_cache[key] = mesh
	node.mesh = mesh
	node.material_override = material(color)
	parent.add_child(node)
	return node

static func gear_mesh(parent: Node3D, teeth: int, pitch: float = 0.04, thickness: float = 0.25, tooth_depth: float = 0.115) -> void:
	var r := float(teeth)*pitch
	cylinder(parent, maxf(r-tooth_depth*0.5,r*0.6), thickness, ITEMS.gear.color)
	cylinder(parent, r*0.25, thickness+0.09, Color("#596778"))
	var tooth := BoxMesh.new()
	tooth.size = Vector3(pitch*2.375,thickness*0.96,tooth_depth)
	var multi := MultiMesh.new()
	multi.transform_format = MultiMesh.TRANSFORM_3D
	multi.mesh = tooth
	multi.instance_count = teeth
	for i in teeth:
		var angle := TAU * i / teeth
		var basis := Basis(Vector3.UP, angle)
		multi.set_instance_transform(i, Transform3D(basis, basis * Vector3(0,0,r)))
	var inst := MultiMeshInstance3D.new()
	inst.multimesh = multi
	inst.material_override = material(ITEMS.gear.color)
	parent.add_child(inst)

const GROUPS = {
	"Estrutura": ["block","beam","plate","tube","weight","rubble"],
	"Mecânica": ["gear","axle","pulley","sprocket","spring","piston","brake","clutch","flywheel","gearbox","differential","planetary","bevel","worm","rack","crank","damper","drill","gripper","bucket","conveyor","winch","hook","strut","wheel_hub"],
	"Movimento": ["wheel","motor","servo","propeller","thruster","wing","float","track"],
	"Eletricidade": ["battery","generator","switch","resistor","fuse","relay","lamp","led","meter","diode","circuit_node","ground","capacitor","transistor"],
	"Controle": ["lever","button","pot","timer","logic","comparator","signal_math","pwm","counter","filter","controller"],
	"Instrumentos": ["sensor","speed_sensor","tilt_sensor","accel_sensor","gyro_sensor","altitude_sensor","water_sensor","display","camera","voltmeter","torque_meter"],
	"Fluidos": ["reservoir","air_tank","pump","compressor","valve","hydraulic","pneumatic","gauge","water_pump","water_port"]
}

static func manual_control(kind: String) -> bool:
	return kind in ["lever","button","pot"]

# Immutable geometry, but instance materials remain independently editable.
static func repeated_boxes(parent: Node3D,size: Vector3,color: Color,transforms: Array[Transform3D]) -> MultiMeshInstance3D:
	var mesh: BoxMesh
	if box_cache.has(size):
		mesh = box_cache[size]
	else:
		mesh = BoxMesh.new()
		mesh.size = size
		if box_cache.size()<256:
			box_cache[size] = mesh
	var multi := MultiMesh.new()
	multi.transform_format = MultiMesh.TRANSFORM_3D
	multi.mesh = mesh
	multi.instance_count = transforms.size()
	for i in transforms.size():
		multi.set_instance_transform(i,transforms[i])
	var node := MultiMeshInstance3D.new()
	node.multimesh = multi
	node.material_override = material(color)
	parent.add_child(node)
	return node
