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

#ifdef __cplusplus
}
#endif
