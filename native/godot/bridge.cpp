#include "msl/core.h"
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/godot.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/packed_float32_array.hpp>
#include <godot_cpp/variant/packed_vector3_array.hpp>
#include <godot_cpp/variant/packed_color_array.hpp>
#include <vector>
using namespace godot;
class MSLTerrain : public RefCounted {
    GDCLASS(MSLTerrain, RefCounted)
    msl_context* ctx_=nullptr;
    int participants_=0;
protected:
    static void _bind_methods(){
        ClassDB::bind_method(D_METHOD("generate_batch","keys","edit_coords","edit_values","workers"), &MSLTerrain::generate_batch);
        ClassDB::bind_method(D_METHOD("last_participants"), &MSLTerrain::last_participants);
        ClassDB::bind_method(D_METHOD("abi_version"), &MSLTerrain::abi_version);
    }
public:
    ~MSLTerrain(){msl_destroy(ctx_);}
    int abi_version() const {return int(msl_abi_version());}
    int last_participants() const {return participants_;}
    Array generate_batch(const PackedInt32Array& keys,const PackedInt32Array& coords,
                         const PackedFloat32Array& values,int workers){
        participants_=0;
        if(keys.size()%2 || coords.size()%2 || coords.size()/2!=values.size() ||
           keys.size()/2>MSL_MAX_SECTORS || values.size()>MSL_MAX_EDITS || workers<1 || workers>32) return {};
        if(!ctx_ || int(msl_workers(ctx_))!=workers){
            msl_destroy(ctx_);ctx_=msl_create(uint32_t(workers));
        }
        if(!ctx_)return {};
        std::vector<msl_sector> sectors; sectors.reserve(keys.size()/2);
        std::vector<msl_edit> edits; edits.reserve(values.size());
        for(int64_t i=0;i<keys.size();i+=2) sectors.push_back({keys[i],keys[i+1]});
        for(int64_t i=0;i<values.size();++i) edits.push_back({coords[i*2],coords[i*2+1],values[i]});
        std::vector<msl_vertex> verts(sectors.size()*MSL_SECTOR_VERTICES);
        std::vector<uint32_t> counts(sectors.size());
        if(msl_terrain_batch(ctx_,sectors.data(),sectors.size(),edits.data(),edits.size(),
                verts.data(),verts.size(),counts.data(),counts.size())!=MSL_OK) return {};
        participants_=int(msl_last_participants(ctx_));
        Array result; result.resize(sectors.size());
        // Only the caller uses Godot arrays. Native workers never touch Godot objects.
        for(size_t i=0;i<sectors.size();++i){
            PackedVector3Array pos,norm;
            PackedColorArray colors;
            pos.resize(counts[i]);norm.resize(counts[i]);colors.resize(counts[i]);
            auto* p=pos.ptrw();auto* n=norm.ptrw();auto* c=colors.ptrw();
            for(uint32_t j=0;j<counts[i];++j){
                const auto& v=verts[i*MSL_SECTOR_VERTICES+j];
                p[j]=Vector3(v.x,v.y,v.z);n[j]=Vector3(v.nx,v.ny,v.nz);
                c[j]=Color(v.r,v.g,v.b,v.a);
            }
            Array row;row.resize(3);row[0]=pos;row[1]=norm;row[2]=colors;result[i]=row;
        }
        return result;
    }
};
static void initialize(ModuleInitializationLevel level){
    if(level==MODULE_INITIALIZATION_LEVEL_SCENE) GDREGISTER_CLASS(MSLTerrain);
}
static void terminate(ModuleInitializationLevel){}
extern "C" {
GDExtensionBool GDE_EXPORT msl_library_init(GDExtensionInterfaceGetProcAddress proc,
        GDExtensionClassLibraryPtr library,GDExtensionInitialization* init){
    GDExtensionBinding::InitObject obj(proc,library,init);
    obj.register_initializer(initialize);obj.register_terminator(terminate);
    obj.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_SCENE);
    return obj.init();
}
}
