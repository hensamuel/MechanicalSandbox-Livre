#include "msl/core.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <iostream>
#include <vector>
#define CHECK(x) do { if(!(x)){std::cerr<<"FALHA: "<<#x<<" linha "<<__LINE__<<'\n';return 1;} }while(0)
int main(){
    CHECK(msl_abi_version()==1);
    CHECK(msl_recommended_workers(8,1,0)==3);
    CHECK(msl_recommended_workers(8,1,3)==6);
    CHECK(msl_recommended_workers(16,0,3)==12);
    CHECK(msl_recommended_workers(20,0,3)==16);
    CHECK(msl_recommended_workers(20,0,0)==12);
    CHECK(msl_recommended_workers(1,1,0)==1);
    auto a=msl_create(1),b=msl_create(4); CHECK(a&&b&&msl_workers(b)==4);
    std::vector<msl_sector> keys;
    for(int x=-192;x<192;x+=24) for(int z=-192;z<192;z+=24) keys.push_back({x,z});
    std::vector<msl_vertex> s(keys.size()*MSL_SECTOR_VERTICES),p(s.size());
    std::vector<uint32_t> sc(keys.size()),pc(sc.size());
    msl_edit e{0,0,-3};
    CHECK(msl_terrain_batch(a,keys.data(),keys.size(),&e,1,s.data(),s.size(),sc.data(),sc.size())==MSL_OK);
    for(int iteration=0;iteration<8;++iteration){
        CHECK(msl_terrain_batch(b,keys.data(),keys.size(),&e,1,p.data(),p.size(),pc.data(),pc.size())==MSL_OK);
        CHECK(sc==pc);
        for(size_t i=0;i<keys.size();++i)
            CHECK(std::memcmp(s.data()+i*MSL_SECTOR_VERTICES,p.data()+i*MSL_SECTOR_VERTICES,sc[i]*sizeof(msl_vertex))==0);
    }
    bool edited=false,empty=false;
    for(size_t i=0;i<keys.size();++i){
        if(keys[i].x==24&&keys[i].z==24){CHECK(sc[i]==0);empty=true;}
        for(size_t j=0;j<sc[i];++j){
            auto v=s[i*MSL_SECTOR_VERTICES+j];
            CHECK(std::isfinite(v.y)&&v.ny>0);
            CHECK(std::abs(v.nx*v.nx+v.ny*v.ny+v.nz*v.nz-1)<1e-5);
            if(v.x==0&&v.z==0){CHECK(std::abs(v.y+3)<1e-5);edited=true;}
        }
    }
    CHECK(edited&&empty);
    CHECK(std::abs(msl_height_at(-27,0)+2.5)<1e-9);
    CHECK(msl_terrain_batch(b,keys.data(),keys.size(),&e,1,p.data(),1,pc.data(),pc.size())==MSL_INVALID);
    msl_edit dup[]={e,e};
    CHECK(msl_terrain_batch(b,keys.data(),keys.size(),dup,2,p.data(),p.size(),pc.data(),pc.size())==MSL_INVALID);
    msl_sector bad{1,0};
    CHECK(msl_terrain_batch(b,&bad,1,nullptr,0,p.data(),p.size(),pc.data(),pc.size())==MSL_INVALID);
    // Four independent islands with ordered edges, finite water and fixed reservoirs.
    std::vector<msl_water_cell> wc;
    std::vector<msl_water_edge> we;
    for(uint32_t k=0;k<16;k+=4){
        wc.insert(wc.end(),{{0,2,0,0},{0,0,0,0},{0,0,0,0},{0,0,1,1}});
        we.insert(we.end(),{{k,k+1,0,0},{k+1,k+2,3,0},{k+2,k+3,0,1}});
    }
    std::vector<msl_water_result> wa(wc.size()),wb(wc.size());
    CHECK(msl_surface_step(a,wc.data(),wc.size(),we.data(),we.size(),.25,wa.data(),wa.size())==MSL_OK);
    CHECK(msl_surface_step(b,wc.data(),wc.size(),we.data(),we.size(),.25,wb.data(),wb.size())==MSL_OK);
    for(size_t i=0;i<wa.size();++i){
        CHECK(wa[i].depth==wb[i].depth&&wa[i].vx==wb[i].vx&&wa[i].vz==wb[i].vz&&wa[i].first_edge==wb[i].first_edge);
    }
    CHECK(std::abs(wa[0].depth+wa[1].depth-2)<1e-12);
    CHECK(wa[2].depth>0&&wa[3].depth==0&&wa[2].vz<0);
    CHECK(msl_surface_step(a,wc.data(),wc.size(),we.data(),we.size(),2,wa.data(),wa.size())==MSL_INVALID);
    // Four independent transmissions: motor, reversed ratio, branching and planetary.
    std::vector<msl_mech_node> mn;
    for(int k=0;k<4;++k){
        int p=k*6;
        mn.insert(mn.end(),{
            {-1,-1,0,MSL_MECH_MOTOR,2,120,1,0,12,24,0,0,60,1},
            {p,-1,0,0,1,0,-.5,0,12,24,0,0,0,.9},
            {p,-1,0,0,1,0,1,0,12,24,0,0,0,1},
            {p+1,p+2,0,MSL_MECH_PLANETARY,1,0,1,0,12,24,0,0,0,1},
            {p+3,-1,0,MSL_MECH_FLYWHEEL,1,0,1,0,12,24,0,0,0,1},
            {-1,-1,0,0,1,0,1,0,12,24,0,0,0,1}});
    }
    std::vector<msl_mech_result> ma(mn.size()),mb(mn.size());
    CHECK(msl_mechanical_step(a,mn.data(),mn.size(),ma.data(),ma.size())==MSL_OK);
    CHECK(msl_mechanical_step(b,mn.data(),mn.size(),mb.data(),mb.size())==MSL_OK);
    for(size_t i=0;i<ma.size();++i)
        CHECK(ma[i].rpm==mb[i].rpm&&ma[i].torque==mb[i].torque&&ma[i].sun_rpm==mb[i].sun_rpm&&ma[i].ring_rpm==mb[i].ring_rpm);
    CHECK(ma[0].rpm==120&&ma[0].torque==60);
    CHECK(ma[1].rpm==-60&&std::abs(ma[1].torque-54)<1e-9);
    CHECK(ma[3].rpm==60&&ma[3].sun_rpm==-60&&ma[3].ring_rpm==120);
    CHECK(ma[4].rpm==1.67);
    auto rebuilds=msl_topology_rebuilds(b);
    mn[0].base_rpm=240;
    CHECK(msl_mechanical_step(b,mn.data(),mn.size(),mb.data(),mb.size())==MSL_OK);
    CHECK(mb[0].rpm==240&&msl_topology_rebuilds(b)==rebuilds);
    mn[0].base_rpm=120;
    CHECK(msl_mechanical_step(b,mn.data(),mn.size(),mb.data(),mb.size())==MSL_OK);
    mn[0].parent=4;
    CHECK(msl_mechanical_step(b,mn.data(),mn.size(),mb.data(),mb.size())==MSL_INVALID);
    CHECK(mb[0].rpm==120&&msl_topology_rebuilds(b)==rebuilds);
    mn[0].parent=-1;
    mn[1].parent=-1;
    CHECK(msl_mechanical_step(b,mn.data(),mn.size(),mb.data(),mb.size())==MSL_OK);
    CHECK(mb[1].rpm==0&&msl_topology_rebuilds(b)==rebuilds+1);
    // Four grounded but electrically independent circuits.
    double initial[4]={0,0,0,0};
    int32_t ce[16];double cm[40];
    for(int i=0;i<4;++i){
        ce[i*4]=i;ce[i*4+1]=-1;ce[i*4+2]=i;ce[i*4+3]=-1;
        const double data[]={10,12,10,12,0, .1,0,.1,0,0};
        std::copy(data,data+10,cm+i*10);
    }
    double ca[20],cb[20];
    CHECK(msl_circuit_step(a,initial,4,ce,cm,8,ca,20)==MSL_OK);
    CHECK(msl_circuit_step(b,initial,4,ce,cm,8,cb,20)==MSL_OK);
    for(int i=0;i<20;++i)CHECK(ca[i]==cb[i]);
    CHECK(std::abs(ca[0]-120./10.10000001)<1e-9);
    // Hydraulic reservoir, powered pump, valve, active cylinder.
    int32_t fi[]={-1,0,1, 0,1,1, 1,4,1, 2,5,7};
    double fv[]={10,10,0,100,4,0,1,0,1,.01,
                 0,10,0,100,4,1,1,0,1,.01,
                 0,10,0,100,4,0,.5,0,1,.01,
                 0,10,0,100,4,0,1,0,1,.01};
    double fa[12],fb[12];
    CHECK(msl_fluid_step(a,fi,fv,4,.25,fa,12)==MSL_OK);
    CHECK(msl_fluid_step(b,fi,fv,4,.25,fb,12)==MSL_OK);
    for(int i=0;i<12;++i)CHECK(fa[i]==fb[i]);
    CHECK(fa[9]==50&&std::abs(fa[11]-.05)<1e-12&&fa[1]==10);
    fi[0]=3;
    CHECK(msl_fluid_step(a,fi,fv,4,.25,fa,12)==MSL_INVALID);
    // Compressor charges a tank and two cylinders share its outlet flow.
    int32_t pi[]={-1,2,1, 0,3,1, 1,6,7, 1,6,7};
    double pv[]={0,2,0,300,.8,1,1,0,1,.001,
                 1,2,150,300,.4,0,1,0,1,.001,
                 0,2,0,300,.4,0,1,0,1,.001,
                 0,2,0,300,.4,0,1,0,1,.001};
    CHECK(msl_fluid_step(a,pi,pv,4,.25,fa,12)==MSL_OK);
    CHECK(msl_fluid_step(b,pi,pv,4,.25,fb,12)==MSL_OK);
    for(int i=0;i<12;++i)CHECK(fa[i]==fb[i]);
    CHECK(std::abs(fa[4]-1.1)<1e-8&&std::abs(fa[3]-165)<1e-5);
    CHECK(std::abs(fa[6]-180)<1e-6&&std::abs(fa[8]-.05)<1e-8&&std::abs(fa[11]-.05)<1e-8);
    // Nonlinear diode with two models, stable forward conduction.
    double di[]={0};int32_t de[]={0,-1,0,-1,0,-1};
    double dm[]={10,12,10,12,0, 1e-8,0,20,.7,.7, .1,0,.1,0,0};
    double dr[7];
    CHECK(msl_circuit_step(b,di,1,de,dm,3,dr,7)==MSL_OK);
    CHECK(std::abs(dr[0]-134./30.10000001)<1e-9&&dr[3]==20&&dr[4]==.7);
    double uv[]={4,0,0,0};
    int32_t un[]={2,1,3,-1,-1,3,-1,-1};
    int32_t uw[]={0};
    double ua[8],ub[8];
    CHECK(msl_underground_step(a,uv,4,un,uw,1,nullptr,0,0,.25,ua,8)==MSL_OK);
    CHECK(msl_underground_step(b,uv,4,un,uw,1,nullptr,0,0,.25,ub,8)==MSL_OK);
    for(int i=0;i<8;++i)CHECK(ua[i]==ub[i]);
    CHECK(std::abs(ua[0]+ua[1]+ua[2]+ua[3]-4)<1e-12&&ua[3]>0);
    int32_t mine[]={-1,1,-1,-1,-1, -1,-1,0,-1,-1, 0,3,-1,-1,-1, 1,-1,2,-1,-1};
    double mv[]={0,0,4,0};int32_t mw[]={2};
    CHECK(msl_underground_step(a,mv,4,mine,mw,1,mw,1,1,.25,ua,8)==MSL_OK);
    CHECK(std::abs(ua[0]+ua[1]+ua[2]+ua[3]-4)<1e-12&&ua[0]>0&&ua[2]<4);
    CHECK(msl_underground_step(a,mv,4,mine,mw,1,nullptr,0,1,.25,ua,8)==MSL_INVALID);
    {constexpr size_t n=1024;std::vector<double> initial(n,0),models;std::vector<int32_t> ends;
     auto edge=[&](int32_t p,int32_t q,double g,double e){ends.insert(ends.end(),{p,q});models.insert(models.end(),{g,e,g,e,0});};
     // Connected grounded ladder, each node has known solution near 6 V.
     for(size_t i=0;i<n;++i){edge(int32_t(i),-1,1,12);edge(int32_t(i),-1,1,0);if(i>0)edge(int32_t(i-1),int32_t(i),.5,0);}
     size_t m=ends.size()/2;std::vector<double> oa(n+2*m),ob(oa.size());
     CHECK(msl_circuit_step(a,initial.data(),n,ends.data(),models.data(),m,oa.data(),oa.size())==MSL_OK);
     CHECK(msl_circuit_step(b,initial.data(),n,ends.data(),models.data(),m,ob.data(),ob.size())==MSL_OK);
     for(size_t i=0;i<n;++i){CHECK(std::abs(oa[i]-6.)<1e-6);CHECK(oa[i]==ob[i]);}
     // Nonuniform source forces genuine iterative propagation.
     models[1]=models[3]=24;
     CHECK(msl_circuit_step(a,initial.data(),n,ends.data(),models.data(),m,oa.data(),oa.size())==MSL_OK);
     CHECK(oa[0]>oa[1]&&oa[1]>oa[2]&&std::abs(oa.back())<1e-9);
     for(size_t i=0;i<n;++i){double residual=2*oa[i]-(i==0?24.:12.)+1e-8*oa[i];if(i)residual+=.5*(oa[i]-oa[i-1]);if(i+1<n)residual+=.5*(oa[i]-oa[i+1]);CHECK(std::abs(residual)<1e-5);}
    }
    msl_destroy(a);msl_destroy(b);
    std::cout<<"TEST RESULT: PASS\n";
}
