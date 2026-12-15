"""Compare the native port with actual GDScript output, not another C++ model."""
import ctypes as c
import json
import math
import pathlib
import sys

class Sector(c.Structure):
    _fields_ = [("x", c.c_int32), ("z", c.c_int32)]

class Edit(c.Structure):
    _fields_ = [("x", c.c_int32), ("z", c.c_int32), ("delta", c.c_float)]

class Vertex(c.Structure):
    _fields_ = [(k, c.c_float) for k in "x y z nx ny nz r g b a".split()]

lib = c.CDLL(str(pathlib.Path(sys.argv[1]).resolve()))
lib.msl_create.argtypes = [c.c_uint32]
lib.msl_create.restype = c.c_void_p
lib.msl_destroy.argtypes = [c.c_void_p]
lib.msl_terrain_batch.argtypes = [c.c_void_p, c.POINTER(Sector), c.c_size_t,
    c.POINTER(Edit), c.c_size_t, c.POINTER(Vertex), c.c_size_t,
    c.POINTER(c.c_uint32), c.c_size_t]
lib.msl_terrain_batch.restype = c.c_int
data = json.loads(pathlib.Path(sys.argv[2]).read_text())
edits = (Edit * 3)(Edit(0,0,-3), Edit(-28,0,-1), Edit(62,-42,2))
keys = (Sector * len(data["samples"]))(*(Sector(*s["key"]) for s in data["samples"]))
vertices = (Vertex * (864*len(keys)))()
counts = (c.c_uint32 * len(keys))()
ctx = lib.msl_create(3)
if not ctx:
    raise RuntimeError("context")
try:
    assert lib.msl_terrain_batch(ctx,keys,len(keys),edits,3,vertices,len(vertices),counts,len(counts)) == 0
    maximum = 0.0
    for i, sample in enumerate(data["samples"]):
        assert counts[i]*10 == len(sample["values"]), sample["key"]
        for j in range(counts[i]):
            v = vertices[i*864+j]
            for k, (field, _) in enumerate(Vertex._fields_):
                actual, expected = getattr(v,field),sample["values"][j*10+k]
                error = abs(actual-expected)
                maximum = max(maximum,error)
                assert math.isfinite(actual) and error <= 0.0002, (sample["key"],j,field,actual,expected)
    print(f"Equivalência de terreno: {sum(counts)} vértices, erro máximo={maximum:.8g}")
    print("GDScript (runner, não aparelho):", json.dumps(data["benchmark"]))
finally:
    lib.msl_destroy(ctx)
