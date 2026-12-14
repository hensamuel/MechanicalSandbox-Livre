extends RefCounted
## Linguagem de pilha limitada, sem acesso a arquivos, objetos ou rede.
## Até 64 instruções; entradas a,b,c,d e tempo t (segundos).
static func evaluate(program: String,inputs: Array,time: float) -> Dictionary:
	var tokens := program.strip_edges().replace("\n"," ").replace("\t"," ").split(" ",false)
	if tokens.size()>64:
		return {"value":0.0,"error":"Máximo de 64 instruções."}
	var stack: Array[float] = []
	for token in tokens:
		if token.is_valid_float():
			stack.append(clampf(float(token),-100000,100000))
		elif token in ["a","b","c","d"]:
			var index := ["a","b","c","d"].find(token)
			stack.append(float(inputs[index]) if index<inputs.size() else 0.0)
		elif token=="t":
			stack.append(time)
		elif token in ["sin","cos","abs","neg","not","clamp"]:
			if stack.is_empty():
				return {"value":0.0,"error":"Falta operando: "+token}
			var v: float = stack.pop_back()
			match token:
				"sin": v = sin(v)
				"cos": v = cos(v)
				"abs": v = absf(v)
				"neg": v = -v
				"not": v = 0.0 if v>0.5 else 1.0
				"clamp": v = clampf(v,-1,1)
			stack.append(v)
		elif token in ["+","-","*","/","min","max",">","<","and","or"]:
			if stack.size()<2:
				return {"value":0.0,"error":"Faltam operandos: "+token}
			var b: float = stack.pop_back()
			var a: float = stack.pop_back()
			var value := 0.0
			match token:
				"+": value = a+b
				"-": value = a-b
				"*": value = a*b
				"/": value = a/b if absf(b)>0.000001 else 0.0
				"min": value = minf(a,b)
				"max": value = maxf(a,b)
				">": value = 1.0 if a>b else 0.0
				"<": value = 1.0 if a<b else 0.0
				"and": value = 1.0 if a>0.5 and b>0.5 else 0.0
				"or": value = 1.0 if a>0.5 or b>0.5 else 0.0
			stack.append(clampf(value,-100000,100000))
		else:
			return {"value":0.0,"error":"Instrução desconhecida: "+token}
	if stack.size()!=1:
		return {"value":0.0,"error":"O programa deve deixar um valor na pilha."}
	return {"value":clampf(stack[0],-1,1),"error":""}
