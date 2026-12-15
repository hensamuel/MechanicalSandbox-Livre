#include "workshop_detail.hpp"
#include <numeric>
namespace msl::app::detail {
void account_fluid(const std::vector<Part>& p,const std::vector<int>& hose,const std::vector<size_t>& fp,const std::vector<int>& fids,std::vector<double>& out,double dt){
    size_t n=p.size();
    auto at=[&](size_t i,int field)->double&{return out[3*size_t(fids[i])+field];};
    auto upstream=[&](size_t i,bool air,bool& open)->int{
        open=true;int j=hose[i];
        for(size_t hop=0;j>=0&&hop<n;++hop){
            auto& q=p[size_t(j)];if(q.air!=air){open=false;return -1;}
            if(one(q.kind,{"valve","directional_valve"})&&(!q.enabled||std::abs(q.live_input)<.001))open=false;
            if(!air&&q.kind=="reservoir")return j;
            if(air&&(q.kind=="air_tank"||q.kind=="compressor"))return j;
            j=hose[size_t(j)];
        }
        return -1;
    };
    struct Request{size_t from,to;double liters;bool tank_fill;};
    std::vector<Request> air;
    std::vector<double> take(n),give(n),delta(n),scale_take(n,1.),scale_give(n,1.),air_demand(n),air_budget(n),volume(n);
    std::vector<int> oil_source(n,-1),air_source(n,-1);
    for(auto i:fp){
        auto& q=p[i];volume[i]=q.fluid_volume;
        if(q.kind=="compressor")air_budget[i]=q.enabled?q.flow_limit*std::clamp(std::abs(q.live_input)*q.power,0.,1.)*dt:0;
        else if(q.kind=="air_tank")air_budget[i]=q.enabled?q.fluid_volume:0;
    }
    for(auto i:fp){
        auto& q=p[i];
        if(q.kind=="air_tank"){
            // Both compressor->tank and tank->tank transfers are limited by a
            // shared source budget. Incoming volume cannot be spent until the next tick.
            bool open;int src=upstream(i,true,open);
            if(src>=0&&open&&q.enabled&&p[size_t(src)].enabled&&hose[i]>=0&&at(size_t(hose[i]),0)>q.pressure+.001){
                double flow=std::min(q.flow_limit,p[size_t(src)].flow_limit);
                for(int j=hose[i];j>=0&&j!=src;j=hose[size_t(j)])if(one(p[size_t(j)].kind,{"valve","directional_valve"}))flow=std::min(flow,p[size_t(j)].flow_limit)*std::clamp(std::abs(p[size_t(j)].live_input),0.,1.);
                double request=std::max(0.,std::min(q.fluid_capacity-q.fluid_volume,flow*dt));
                if(request>0){air.push_back({size_t(src),i,request,true});air_demand[size_t(src)]+=request;}
            }
        }else if(one(q.kind,{"hydraulic","double_cylinder","pneumatic"})){
            bool open;int src=upstream(i,q.air,open);double movement=at(i,2)-q.extension;
            if(!q.enabled||!open||src<0||!p[size_t(src)].enabled){movement=0;at(i,0)=0;}
            if(movement>0&&at(i,0)<=.001)movement=0;
            delta[i]=movement;
            if(src<0||!open||!q.enabled||!p[size_t(src)].enabled)continue;
            double liters=movement*q.area*1000;
            if(!q.air){oil_source[i]=src;if(liters>0)take[size_t(src)]+=liters;else give[size_t(src)]-=liters;}
            else{air_source[i]=src;if(at(i,0)>.001&&std::abs(liters)>0){air.push_back({size_t(src),i,std::abs(liters),false});air_demand[size_t(src)]+=std::abs(liters);}}
        }
    }
    for(auto i:fp)if(p[i].kind=="reservoir"){
        double room=p[i].fluid_capacity-volume[i];
        if(take[i]>volume[i]+give[i]&&take[i]>0)scale_take[i]=(volume[i]+give[i])/take[i];
        if(give[i]>room+take[i]&&give[i]>0)scale_give[i]=(room+take[i])/give[i];
        volume[i]=std::clamp(volume[i]+give[i]*scale_give[i]-take[i]*scale_take[i],0.,p[i].fluid_capacity);
        at(i,1)=volume[i];
    }
    for(auto i:fp)if(oil_source[i]>=0){
        auto j=size_t(oil_source[i]);double scale=delta[i]>=0?scale_take[j]:scale_give[j];
        delta[i]*=scale;if(scale<1&&delta[i]>=0&&volume[j]<1e-8)at(i,0)=0;
    }
    for(auto& r:air){
        double scale=air_demand[r.from]>0?std::min(1.,air_budget[r.from]/air_demand[r.from]):0.;
        double moved=r.liters*scale;
        if(p[r.from].kind=="air_tank")volume[r.from]-=moved;
        if(r.tank_fill)volume[r.to]+=moved;else delta[r.to]*=scale;
    }
    for(auto i:fp)if(p[i].kind=="air_tank"){at(i,1)=std::clamp(volume[i],0.,p[i].fluid_capacity);at(i,0)=p[i].pressure_limit*at(i,1)/std::max(.001,p[i].fluid_capacity);}
    for(auto i:fp){
        auto& q=p[i];
        if(one(q.kind,{"hydraulic","double_cylinder","pneumatic"}))at(i,2)=std::clamp(q.extension+delta[i],0.,q.stroke);
        if(q.air&&(one(q.kind,{"valve","directional_valve"})||q.kind=="pneumatic"||q.kind=="gauge")){
            bool open;int src=upstream(i,true,open);if(!open||src<0||!p[size_t(src)].enabled)at(i,0)=0;
            else if(p[size_t(src)].kind=="air_tank")at(i,0)=std::min(at(i,0),at(size_t(src),0));
        }
    }
}
}
