extends RefCounted
## A single engine worker performs serial C++ generation on its own context.
## No extra native threads; no scene nodes or mutable shared adapter.
const NativeTerrain = preload("res://src/native_terrain.gd")
const TerrainBatch = preload("res://src/terrain_batch.gd")
var keys: Array = []
var edits := {}
var results: Array = []
var adapter := NativeTerrain.new()
var task := -1
var used_native := false

func launch(input: Array,heights: Dictionary,_workers: int) -> void:
	keys = input.duplicate()
	edits = heights.duplicate()
	adapter.prepare_backend()
	task = WorkerThreadPool.add_task(run,false,"Pré-cálculo nativo do vale")

func run() -> void:
	results = adapter.calculate(keys,edits,1)
	used_native = results.size()==keys.size()
	if not used_native:
		results.clear()
		for key in keys:
			results.append(TerrainBatch.generate(key,edits))

func completed() -> bool:
	return task>=0 and WorkerThreadPool.is_task_completed(task)

func collect() -> Array:
	if task>=0:
		WorkerThreadPool.wait_for_task_completion(task)
		task = -1
	return results
