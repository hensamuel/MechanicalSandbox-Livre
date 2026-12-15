extends RefCounted
## Circuito CC com dois terminais, condutâncias nodais e referência comum.
## Capacitores por Euler implícito; diodos por aproximação linear iterativa.
const COMPONENTS = ["battery","generator","resistor","switch","fuse","relay","diode","capacitor","transistor","motor","servo","lamp","led","thruster","piston","pump","compressor","gripper"]
const LOADS = ["motor","servo","lamp","led","thruster","piston","pump","compressor","gripper"]
const NODE_KINDS = ["circuit_node","ground"]
const PORTS = ["terminal_p","terminal_n"]
const MAX_NODES = 32

static func validate(a,b,kind: String,links: Array) -> String:
	if not a.kind in COMPONENTS or not b.kind in NODE_KINDS:
		return "Conecte o componente ao nó elétrico (ou terra)."
	for edge in links:
		if edge.a==a.uid and edge.kind==kind:
			return "Terminal já conectado."
		if edge.kind=="wire" and (edge.a==a.uid or edge.b==a.uid):
			return "Remova os cabos simples antes de usar terminais."
	return ""

static func terminals(links: Array) -> Dictionary:
	var result := {}
	for edge in links:
		if edge.kind in PORTS:
			if not result.has(edge.a):
				result[edge.a] = {}
			result[edge.a][edge.kind] = edge.b
	return result

static func stamp(matrix: Array,rhs: Array,p: int,n: int,g: float,emf: float) -> void:
	if p==n:
		return
	if p>=0:
		matrix[p][p] += g
		rhs[p] += g*emf
	if n>=0:
		matrix[n][n] += g
		rhs[n] -= g*emf
	if p>=0 and n>=0:
		matrix[p][n] -= g
		matrix[n][p] -= g

static func gaussian(matrix: Array,rhs: Array) -> PackedFloat64Array:
	var count := rhs.size()
	for k in count:
		var best := k
		for i in range(k+1,count):
			if absf(matrix[i][k])>absf(matrix[best][k]):
				best = i
		if best!=k:
			var row = matrix[k]
			matrix[k] = matrix[best]
			matrix[best] = row
			var v: float = rhs[k]
			rhs[k] = rhs[best]
			rhs[best] = v
		var pivot: float = matrix[k][k]
		if absf(pivot)<1e-14:
			continue
		for i in range(k+1,count):
			var factor: float = matrix[i][k]/pivot
			if absf(factor)<1e-15:
				continue
			for j in range(k,count):
				matrix[i][j] -= factor*matrix[k][j]
			rhs[i] -= factor*rhs[k]
	var x := PackedFloat64Array()
	x.resize(count)
	for i in range(count-1,-1,-1):
		var v: float = rhs[i]
		for j in range(i+1,count):
			v -= float(matrix[i][j])*x[j]
		x[i] = v/float(matrix[i][i]) if absf(matrix[i][i])>1e-14 else 0.0
	return x

static func voltage_at(index: int,x: PackedFloat64Array) -> float:
	return x[index] if index>=0 else 0.0

static func branch(part,delta: float,guess: float) -> Vector2:
	if not part.enabled:
		return Vector2(1e-8,0)
	match part.kind:
		"battery":
			return Vector2(1.0/maxf(part.internal_resistance,0.02),part.voltage) if part.charge>0 else Vector2(1e-8,0)
		"generator":
			return Vector2(1.0/maxf(part.internal_resistance,0.02),clampf(absf(part.previous_rpm)*part.voltage/120.0,0,48)) if absf(part.previous_rpm)>10 else Vector2(1e-8,0)
		"capacitor":
			return Vector2(part.capacitance/maxf(delta,0.001),part.cap_voltage)
		"switch","fuse":
			return Vector2(50,0)
		"relay":
			return Vector2(50 if part.signal_in>=0.5 else 1e-8,0)
		"transistor":
			return Vector2(1.0/maxf(part.resistance,0.02) if part.signal_in>=part.threshold else 1e-8,0)
		"diode":
			return Vector2(20,0.7) if guess>0.7 else Vector2(1e-8,0)
		"led":
			return Vector2(1.0/maxf(part.resistance,0.1),2.0) if guess>2.0 else Vector2(1e-8,0)
		"resistor","lamp":
			return Vector2(1.0/maxf(part.resistance,0.1),0)
		_:
			return Vector2(maxf(absf(part.live_input),0.000001)/maxf(part.resistance,0.1),0)

static func solve(parts: Dictionary,ports: Dictionary,delta: float,powered: Dictionary,native = null,workers: int = 1) -> bool:
	var node_ids := {}
	var elements := []
	for id in ports:
		var part = parts[id]
		part.power = 0
		part.amps = 0
		part.measured_voltage = 0
		powered.erase(id)
		var pair: Dictionary = ports[id]
		if not pair.has("terminal_p") or not pair.has("terminal_n"):
			continue
		for node_id in [pair.terminal_p,pair.terminal_n]:
			if not node_ids.has(node_id):
				node_ids[node_id] = -1
		elements.append({"id":id,"p":pair.terminal_p,"n":pair.terminal_n})
	if node_ids.size()>MAX_NODES or elements.is_empty():
		return false
	var count := 0
	for id in node_ids:
		if parts[id].kind!="ground":
			node_ids[id] = count
			count += 1
	# A tiny reference conductance prevents singular floating networks.
	var x := PackedFloat64Array()
	x.resize(count)
	for id in node_ids:
		var idx: int = node_ids[id]
		if idx>=0:
			x[idx] = parts[id].node_voltage
	var models := {}
	var used_native := false
	if native!=null:
		var endpoints := PackedInt32Array()
		var packed := PackedFloat64Array()
		endpoints.resize(elements.size()*2)
		packed.resize(elements.size()*5)
		for i in elements.size():
			var e: Dictionary = elements[i]
			var part = parts[e.id]
			var threshold := 0.7 if part.kind=="diode" else (2.0 if part.kind=="led" else 0.0)
			var off := branch(part,delta,threshold)
			var on := branch(part,delta,threshold+1.0)
			endpoints[i*2] = node_ids[e.p]
			endpoints[i*2+1] = node_ids[e.n]
			packed[i*5] = off.x
			packed[i*5+1] = off.y
			packed[i*5+2] = on.x
			packed[i*5+3] = on.y
			packed[i*5+4] = threshold
		var result: PackedFloat64Array = native.circuit_step(x,endpoints,packed,workers)
		if result.size()==count+elements.size()*2:
			used_native = true
			for i in count:
				x[i] = result[i]
			for i in elements.size():
				models[elements[i].id] = Vector2(result[count+i*2],result[count+i*2+1])
	if not used_native:
		for iteration in 6:
			var matrix := []
			var rhs := []
			rhs.resize(count)
			rhs.fill(0.0)
			for i in count:
				var row := []
				row.resize(count)
				row.fill(0.0)
				row[i] = 1e-8
				matrix.append(row)
			for e in elements:
				var p: int = node_ids[e.p]
				var n: int = node_ids[e.n]
				var guess := voltage_at(p,x)-voltage_at(n,x)
				var model := branch(parts[e.id],delta,guess)
				models[e.id] = model
				stamp(matrix,rhs,p,n,model.x,model.y)
			x = gaussian(matrix,rhs)
	for id in node_ids:
		var part = parts[id]
		part.node_voltage = voltage_at(node_ids[id],x)
		part.measured_voltage = part.node_voltage
		if part.screen!=null:
			part.screen.text = "%.2f V" % part.node_voltage
	for e in elements:
		var part = parts[e.id]
		var v := voltage_at(node_ids[e.p],x)-voltage_at(node_ids[e.n],x)
		var model: Vector2 = models[e.id]
		var current := model.x*(v-model.y)
		part.measured_voltage = v
		part.amps = absf(current)
		if part.kind=="capacitor" and part.enabled:
			part.cap_voltage = clampf(v,-48,48)
		elif part.kind=="battery" and part.enabled:
			part.charge = clampf(part.charge+current*part.voltage*delta,0,part.capacity)
		elif part.kind=="fuse" and part.amps>part.current_limit:
			part.enabled = false
		elif part.kind in LOADS and part.enabled:
			part.power = clampf(absf(v)/12.0,0,4) if absf(current)>0.00001 else 0.0
			if part.kind=="led":
				part.power = clampf(maxf(0,current)*part.resistance/10.0,0,1)
			if part.power>0:
				powered[e.id] = true
	return used_native
