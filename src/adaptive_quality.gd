extends RefCounted
## Visual quality only. No change to physics, scene state, FPS limit or save.
const WINDOW = 2.0
var level := 1
var elapsed := 0.0
var frames := 0
var slow := 0
var good_windows := 0
var bad_windows := 0

func reset_samples() -> void:
	elapsed = 0.0
	frames = 0
	slow = 0
	good_windows = 0
	bad_windows = 0

func reset(value: int) -> void:
	level = clampi(value,0,2)
	reset_samples()

func sample(delta: float,target_fps: int,ceiling: int) -> bool:
	if delta<=0 or delta>0.5 or not is_finite(delta):
		reset_samples()
		return false
	var budget := 1.0/float(maxi(1,target_fps))
	elapsed += delta
	frames += 1
	if delta>budget*1.35:
		slow += 1
	if elapsed<WINDOW:
		return false
	var mean := elapsed/float(frames)
	var fraction := float(slow)/frames
	elapsed = 0.0
	frames = 0
	slow = 0
	if mean>budget*1.18 or fraction>0.25:
		bad_windows += 1
		good_windows = 0
	elif mean<budget*1.08 and fraction<0.05:
		good_windows += 1
		bad_windows = 0
	else:
		good_windows = 0
		bad_windows = 0
	if bad_windows>=2 and level>0:
		level -= 1
		reset_samples()
		return true
	if good_windows>=5 and level<clampi(ceiling,0,2):
		level += 1
		reset_samples()
		return true
	return false
