#include "msl/core.h"
#include "workshop_node.hpp"
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/godot.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/packed_float32_array.hpp>
#include <godot_cpp/variant/packed_float64_array.hpp>
#include <godot_cpp/variant/packed_vector3_array.hpp>
#include <godot_cpp/variant/packed_color_array.hpp>
#include <vector>
using namespace godot;
class MSLTerrain : public RefCounted {
    GDCLASS(MSLTerrain, RefCounted)
    msl_context* ctx_=nullptr;
    int participants_=0;
    std::vector<msl_mech_node> mech_nodes_;
    std::vector<msl_mech_result> mech_output_;
    std::vector<msl_water_cell> water_cells_;
    std::vector<msl_water_edge> water_edges_;
    std::vector<msl_water_result> water_output_;
protected:
    static void _bind_methods(){
        ClassDB::bind_method(D_METHOD("generate_batch","keys","edit_coords","edit_values","workers"), &MSLTerrain::generate_batch);
        ClassDB::bind_method(D_METHOD("surface_step","cells","edges","sills","delta","workers"), &MSLTerrain::surface_step);
        ClassDB::bind_method(D_METHOD("mechanical_step","indices","values","workers"), &MSLTerrain::mechanical_step);
        ClassDB::bind_method(D_METHOD("circuit_step","initial","endpoints","models","workers"), &MSLTerrain::circuit_step);
        ClassDB::bind_method(D_METHOD("fluid_step","indices","values","delta","workers"), &MSLTerrain::fluid_step);
        ClassDB::bind_method(D_METHOD("underground_step","volumes","neighbors","wet","gravity","mode","delta","workers"), &MSLTerrain::underground_step);
        ClassDB::bind_method(D_METHOD("last_participants"), &MSLTerrain::last_participants);
        ClassDB::bind_method(D_METHOD("topology_rebuilds"), &MSLTerrain::topology_rebuilds);
        ClassDB::bind_method(D_METHOD("abi_version"), &MSLTerrain::abi_version);
    }
public:
    ~MSLTerrain(){msl_destroy(ctx_);}
    int abi_version() const {return int(msl_abi_version());}
    int last_participants() const {return participants_;}
    int64_t topology_rebuilds() const {return int64_t(msl_topology_rebuilds(ctx_));}
    PackedFloat64Array surface_step(const PackedFloat64Array& cell_data,const PackedInt32Array& edge_data,
            const PackedFloat64Array& sills,double delta,int workers){
        participants_=0;
        if(cell_data.size()%4||edge_data.size()%3||edge_data.size()/3!=sills.size()||
           cell_data.size()/4>MSL_MAX_WATER_CELLS||sills.size()>MSL_MAX_WATER_EDGES||workers<1||workers>32)return {};
        if(!ctx_||int(msl_workers(ctx_))!=workers){msl_destroy(ctx_);ctx_=msl_create(uint32_t(workers));}
        if(!ctx_)return {};
        auto& cells=water_cells_;cells.clear();cells.reserve(cell_data.size()/4);
        auto& edges=water_edges_;edges.clear();edges.reserve(sills.size());
        for(int64_t i=0;i<cell_data.size();i+=4){
            if(cell_data[i+3]!=0&&cell_data[i+3]!=1)return {};
            cells.push_back({cell_data[i],cell_data[i+1],cell_data[i+2],uint32_t(cell_data[i+3])});
        }
        for(int64_t i=0;i<sills.size();++i)
            edges.push_back({uint32_t(edge_data[i*3]),uint32_t(edge_data[i*3+1]),sills[i],uint32_t(edge_data[i*3+2])});
        auto& output=water_output_;output.resize(cells.size());
        if(msl_surface_step(ctx_,cells.data(),cells.size(),edges.data(),edges.size(),delta,output.data(),output.size())!=MSL_OK)return {};
        participants_=int(msl_last_participants(ctx_));
        PackedFloat64Array result;result.resize(cells.size()*4);
        auto* data=result.ptrw();
        for(size_t i=0;i<output.size();++i){
            data[i*4]=output[i].depth;data[i*4+1]=output[i].vx;data[i*4+2]=output[i].vz;data[i*4+3]=output[i].first_edge;
        }
        return result;
    }
    PackedFloat64Array mechanical_step(const PackedInt32Array& indices,const PackedFloat64Array& values,int workers){
        participants_=0;
        if(indices.size()%5||values.size()%9||indices.size()/5!=values.size()/9||
           indices.size()/5>MSL_MAX_MECH_NODES||workers<1||workers>32)return {};
        if(!ctx_||int(msl_workers(ctx_))!=workers){msl_destroy(ctx_);ctx_=msl_create(uint32_t(workers));}
        if(!ctx_)return {};
        auto& nodes=mech_nodes_;nodes.clear();nodes.reserve(indices.size()/5);
        for(int64_t i=0;i<indices.size()/5;++i){
            const auto j=i*5,k=i*9;
            if(indices[j+3]<0||indices[j+4]<1)return {};
            nodes.push_back({indices[j],indices[j+1],indices[j+2],uint32_t(indices[j+3]),uint32_t(indices[j+4]),
                values[k],values[k+1],values[k+2],values[k+3],values[k+4],values[k+5],values[k+6],values[k+7],values[k+8]});
        }
        auto& output=mech_output_;output.resize(nodes.size());
        if(msl_mechanical_step(ctx_,nodes.data(),nodes.size(),output.data(),output.size())!=MSL_OK)return {};
        participants_=int(msl_last_participants(ctx_));
        PackedFloat64Array result;result.resize(output.size()*4);
        auto* data=result.ptrw();
        for(size_t i=0;i<output.size();++i){
            data[i*4]=output[i].rpm;data[i*4+1]=output[i].torque;
            data[i*4+2]=output[i].sun_rpm;data[i*4+3]=output[i].ring_rpm;
        }
        return result;
    }
    bool ensure_context(int workers){
        participants_=0;
        if(workers<1||workers>32)return false;
        if(!ctx_||int(msl_workers(ctx_))!=workers){msl_destroy(ctx_);ctx_=msl_create(uint32_t(workers));}
        return ctx_!=nullptr;
    }
    PackedFloat64Array circuit_step(const PackedFloat64Array& initial,const PackedInt32Array& endpoints,const PackedFloat64Array& models,int workers){
        if(!ensure_context(workers)||initial.size()>32||endpoints.size()%2||models.size()%5||
            endpoints.size()/2!=models.size()/5||models.size()/5>4096)return {};
        PackedFloat64Array result;result.resize(initial.size()+endpoints.size());
        if(msl_circuit_step(ctx_,initial.ptr(),initial.size(),endpoints.ptr(),models.ptr(),models.size()/5,
            result.ptrw(),result.size())!=MSL_OK)return {};
        participants_=int(msl_last_participants(ctx_));return result;
    }
    PackedFloat64Array fluid_step(const PackedInt32Array& indices,const PackedFloat64Array& values,double dt,int workers){
        if(!ensure_context(workers)||indices.size()%3||values.size()%10||indices.size()/3!=values.size()/10||
           indices.size()/3>4096)return {};
        PackedFloat64Array result;result.resize(indices.size());
        if(msl_fluid_step(ctx_,indices.ptr(),values.ptr(),indices.size()/3,dt,result.ptrw(),result.size())!=MSL_OK)return {};
        participants_=int(msl_last_participants(ctx_));return result;
    }
    PackedFloat64Array underground_step(const PackedFloat64Array& volumes,const PackedInt32Array& neighbors,
            const PackedInt32Array& wet,const PackedInt32Array& gravity,int mode,double dt,int workers){
        if(!ensure_context(workers)||(mode!=0&&mode!=1)||volumes.size()>4096||
           neighbors.size()!=volumes.size()*(mode==0?2:5)||wet.size()>volumes.size()||gravity.size()>volumes.size())return {};
        PackedFloat64Array result;result.resize(volumes.size()*2);
        if(msl_underground_step(ctx_,volumes.ptr(),volumes.size(),neighbors.ptr(),wet.ptr(),wet.size(),
           gravity.ptr(),gravity.size(),mode,dt,result.ptrw(),result.size())!=MSL_OK)return {};
        participants_=int(msl_last_participants(ctx_));return result;
    }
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
    if(level==MODULE_INITIALIZATION_LEVEL_SCENE){GDREGISTER_CLASS(MSLTerrain);GDREGISTER_CLASS(MSLImpactBody);GDREGISTER_CLASS(MSLTouchOverlay);GDREGISTER_CLASS(MSLLibraryPreview);GDREGISTER_CLASS(MSLWorldMap);GDREGISTER_CLASS(MSLWorkshop);}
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
