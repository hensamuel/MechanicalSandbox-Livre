extends RefCounted
const Catalog = preload("res://src/catalog.gd")
const PATH = "user://catalogo.cfg"
const MAX_RECENT = 12

static func clean(raw) -> Array[String]:
	var result: Array[String] = []
	if raw is Array:
		for key in raw:
			if key is String and Catalog.ITEMS.has(key) and not result.has(key):
				result.append(key)
	return result

static func load_data() -> Dictionary:
	var config := ConfigFile.new()
	config.load(PATH)
	return {"favorites":clean(config.get_value("catalogo","favoritos",[])),
		"recent":clean(config.get_value("catalogo","recentes",[])).slice(0,MAX_RECENT),
		"preview":bool(config.get_value("editor","previa",false))}

static func save_data(favorites: Array,recent: Array,preview: bool) -> void:
	var config := ConfigFile.new()
	config.set_value("catalogo","favoritos",favorites)
	config.set_value("catalogo","recentes",recent)
	config.set_value("editor","previa",preview)
	config.save(PATH)
