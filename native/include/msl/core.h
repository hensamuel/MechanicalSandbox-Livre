#pragma once
#include <stddef.h>
#include <stdint.h>

#if defined(_WIN32)
  #if defined(MSL_BUILD)
    #define MSL_API __declspec(dllexport)
  #else
    #define MSL_API __declspec(dllimport)
  #endif
#else
  #define MSL_API __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* ABI v1: arrays owned by caller, no engine objects, no exceptions across ABI.
   The context owns a persistent pool. Calls on one context are serialized.
   Destroy only after all callers have finished. A worker count of 1 is serial. */
typedef struct msl_context msl_context;
typedef struct { int32_t x, z; } msl_sector;
typedef struct { int32_t x, z; float delta; } msl_edit;
typedef struct {
    float x, y, z;
    float nx, ny, nz;
    float r, g, b, a;
} msl_vertex;
enum { MSL_SECTOR_VERTICES = 864, MSL_MAX_SECTORS = 256, MSL_MAX_EDITS = 37249 };
enum { MSL_OK = 0, MSL_INVALID = 1, MSL_ERROR = 2 };

MSL_API uint32_t msl_abi_version(void);
MSL_API uint32_t msl_recommended_workers(uint32_t logical_cores, int mobile, int mode);
MSL_API msl_context* msl_create(uint32_t workers);
MSL_API void msl_destroy(msl_context* ctx);
MSL_API uint32_t msl_workers(const msl_context* ctx);
/* Number of threads that actually executed at least one task in last batch. */
MSL_API uint32_t msl_last_participants(const msl_context* ctx);
/* Rebuilds of native connectivity caches in this context. */
MSL_API uint64_t msl_topology_rebuilds(const msl_context* ctx);
/* Output has sector_count * MSL_SECTOR_VERTICES slots, each sector has a
   separate count. Order matches input, including sectors with zero vertices.
   Unused slots are unspecified. Valid sectors: aligned 24 m, [-192,168].
   Duplicate edits are rejected. No mutable caller input after call begins. */
MSL_API int msl_terrain_batch(msl_context* ctx,
    const msl_sector* sectors, size_t sector_count,
    const msl_edit* edits, size_t edit_count,
    msl_vertex* output, size_t output_capacity,
    uint32_t* counts, size_t counts_capacity);
MSL_API double msl_height_at(double x, double z);
MSL_API double msl_seeded_height_at(double x,double z,uint32_t seed);
MSL_API int msl_seeded_terrain_batch(msl_context*,const msl_sector*,size_t,const msl_edit*,size_t,msl_vertex*,size_t,uint32_t*,size_t,uint32_t seed);

/* Surface water v1. Cell and edge order must match the existing terrain graph.
   Fixed heads are reservoirs. Edges in each connected component remain ordered.
   No caller data is changed; output holds depth, flow and first touched edge. */
typedef struct { double bed, depth, fixed_head; uint32_t fixed; } msl_water_cell;
typedef struct { uint32_t a,b; double sill; uint32_t axis; } msl_water_edge;
typedef struct { double depth; float vx,vz; uint32_t first_edge; } msl_water_result;
enum { MSL_MAX_WATER_CELLS=2048, MSL_MAX_WATER_EDGES=4096 };
MSL_API int msl_surface_step(msl_context* ctx, const msl_water_cell* cells, size_t count,
    const msl_water_edge* edges, size_t edge_count, double delta,
    msl_water_result* output, size_t capacity);

/* Mechanical graph: indices refer to nodes in this batch, -1 means no input.
   Ratio contains the link/target transmission factors. Differential feedback
   is sampled on the caller thread; planetary and flywheel retain their rules.
   Output is committed only on success. Cycles or invalid values are rejected. */
enum { MSL_MECH_MOTOR=1, MSL_MECH_PLANETARY=2, MSL_MECH_FLYWHEEL=4, MSL_MECH_RATCHET_FORWARD=8, MSL_MECH_RATCHET_REVERSE=16,
       MSL_MAX_MECH_NODES=2147483646 };
typedef struct {
    int32_t parent, ring, diff_sign;
    uint32_t flags, branches;
    double base_rpm, ratio, previous_rpm, sun_teeth, ring_teeth;
    double diff_bias, wheel_delta, motor_torque, efficiency;
} msl_mech_node;
typedef struct { double rpm, torque, sun_rpm, ring_rpm; } msl_mech_result;
MSL_API int msl_mechanical_step(msl_context* ctx, const msl_mech_node* nodes,
    size_t count, msl_mech_result* output, size_t capacity);

/* Packed interfaces: immutable input; output written only on success.
   Circuit: endpoints [p,n] (-1 ground), models [g_off,emf_off,g_on,emf_on,threshold].
   Output [node voltages..., final iteration g/emf pairs...]. */
MSL_API int msl_circuit_step(msl_context*, const double* initial, size_t nodes,
    const int32_t* endpoints, const double* models, size_t elements, double* output, size_t capacity);
/* Fluid: rows of [parent,kind,flags] and 10 doubles
   [volume,capacity,pressure,pressure_limit,flow_limit,power,input,extension,stroke,area].
   Kinds 0 reservoir,1 pump,2 compressor,3 air tank,4 valve,5 hydraulic,6 pneumatic,7 gauge.
   Flags enabled=1, actuator=2, valid actuator geometry=4.
   Output [pressure,volume,extension] per row. */
MSL_API int msl_fluid_step(msl_context*, const int32_t* indices,const double* values,
    size_t count,double delta,double* output,size_t capacity);
/* Underground water: cave mode 0 has two ordered forward neighbors per cell,
   mine mode 1 has five [below,right,left,forward,back]. -1 means blocked.
   Wet order and gravity order are supplied by caller to preserve sparse solver
   iteration semantics. Output has 2*n doubles: volumes and wet insertion order
   followed by -1 sentinels. No upward pressurized flow. */
MSL_API int msl_underground_step(msl_context*,const double* volumes,size_t n,
    const int32_t* neighbors,const int32_t* wet,size_t wet_count,
    const int32_t* gravity,size_t gravity_count,int mode,double dt,double* output,size_t capacity);
#ifdef __cplusplus
}
#endif
