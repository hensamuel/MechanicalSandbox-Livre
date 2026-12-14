extends RefCounted
const COUNT = 8
const MODES = ["Alavanca", "Retorno ao centro", "Acelerador", "Botão", "Interruptor"]

static func defaults() -> Array:
	var result := []
	for i in COUNT:
		result.append({"name":"Canal %d" % (i+1),"mode":0,"value":0.0,"min":-1.0,"max":1.0,"rest":0.0,"invert":false})
	return result

static func sanitize(raw) -> Array:
	var result := defaults()
	if not raw is Array:
		return result
	for i in mini(raw.size(),COUNT):
		if not raw[i] is Dictionary:
			continue
		var row: Dictionary = raw[i]
		var low := clampf(float(row.get("min",-1)),-1,1)
		var high := clampf(float(row.get("max",1)),low,1)
		var rest := clampf(float(row.get("rest",0)),low,high)
		var mode := clampi(int(row.get("mode",0)),0,4)
		result[i] = {"name":str(row.get("name",result[i].name)).left(24),"mode":mode,
			"value":rest if mode in [1,3] else clampf(float(row.get("value",rest)),low,high),
			"min":low,"max":high,"rest":rest,"invert":bool(row.get("invert",false))}
	return result

static func output(row: Dictionary, raw: float) -> float:
	var value := clampf(raw,float(row.min),float(row.max))
	return -value if row.invert else value

static func reset_transient(rows: Array) -> Array:
	return sanitize(rows)
