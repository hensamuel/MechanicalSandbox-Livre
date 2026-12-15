#include "msl/workshop.hpp"
#include <algorithm>
#include "msl/performance.hpp"
#include "msl/render_opt.hpp"
#include "msl/part_geometry.hpp"
#include "msl/cable_geometry.hpp"
#include <cmath>
#include <iostream>
using namespace msl::app;
#define CHECK(x) do{if(!(x)){std::cerr<<"FAIL "<<__LINE__<<" "<<#x<<'\n';return 1;}}while(0)
int main(){
    Workshop w(3);std::array<double,8> controls{};controls[0]=1;
    int b=w.add("battery",{0,1,0}),m=w.add("motor",{2,1,0}),g=w.add("gear",{4,1,0}),g2=w.add("gear",{5,1,0});
    CHECK(b&&m&&g&&g2);w.find(g2)->teeth=24;
    CHECK(w.connect(b,m,"wire").empty());CHECK(w.connect(m,g,"shaft").empty());CHECK(w.connect(g,g2,"gear").empty());
    CHECK(!w.connect(g2,g,"gear").empty());
    CHECK(w.step(1./60,controls));CHECK(std::abs(w.find(m)->rpm-120)<1e-8);CHECK(std::abs(w.find(g2)->rpm+60)<1e-8);CHECK(w.find(b)->charge<24000);
    auto save=w.state();auto bad=save;bad.parts[0].id=m;CHECK(!w.replace(bad).empty());CHECK(w.state().parts.size()==4);
    w.erase(g);CHECK(w.state().links.size()==1);CHECK(w.replace(save).empty());CHECK(w.state().parts.size()==4);
    w.clear();b=w.add("battery",{});int r=w.add("resistor",{}),l=w.add("lamp",{}),pos=w.add("circuit_node",{}),mid=w.add("circuit_node",{}),neg=w.add("ground",{});
    for(auto c:std::vector<Link>{{b,pos,"terminal_p"},{b,neg,"terminal_n"},{r,pos,"terminal_p"},{r,mid,"terminal_n"},{l,mid,"terminal_p"},{l,neg,"terminal_n"}})CHECK(w.connect(c.a,c.b,c.kind).empty());
    CHECK(w.step(.016,controls));CHECK(std::abs(w.find(l)->amps-12./8.1)<.0001);
    w.clear();b=w.add("battery",{});int res=w.add("reservoir",{}),pump=w.add("pump",{}),valve=w.add("valve",{}),c=w.add("hydraulic",{}),block=w.add("block",{0,1,0});
    CHECK(w.connect(b,pump,"wire").empty());CHECK(w.connect(res,pump,"hose").empty());CHECK(w.connect(pump,valve,"hose").empty());CHECK(w.connect(valve,c,"hose").empty());CHECK(w.connect(c,block,"fluid_actuator").empty());
    CHECK(w.step(.016,controls));CHECK(w.find(c)->pressure>0&&w.find(c)->extension>0);CHECK(std::abs(w.find(res)->fluid_volume+w.find(c)->extension*w.find(c)->area*1000-2)<1e-9);
    CHECK(std::abs(evaluate("a b + 2 /",{.4,.8},0).value-.6)<1e-9);
    CHECK(!evaluate("a +",{1},0).error.empty());
    w.clear();b=w.add("battery",{});m=w.add("motor",{});int lever=w.add("lever",{}),ctrl=w.add("controller",{}),display=w.add("display",{});
    w.find(lever)->channel=1;w.find(ctrl)->program="a .5 *";
    CHECK(w.connect(b,m,"wire").empty());CHECK(w.connect(lever,ctrl,"signal").empty());CHECK(w.connect(ctrl,m,"signal").empty());CHECK(w.connect(m,display,"signal").empty());
    CHECK(!w.connect(ctrl,ctrl,"signal").empty());
    controls[0]=.8;CHECK(w.step(.016,controls));CHECK(std::abs(w.find(m)->rpm-48)<1e-8);CHECK(std::abs(w.find(display)->sensor_value-48)<1e-8);
    controls[0]=0;CHECK(w.step(.016,controls));CHECK(w.find(m)->rpm==0&&w.find(m)->live_input==0);
    w.clear();auto& terrain=w.runtime().terrain;terrain.mode=4;
    double old=surface_height(terrain,0,0);
    auto changed=sculpt(terrain,0,0,4,-2);CHECK(changed.size()==4&&std::abs(surface_height(terrain,0,0)-old+2)<1e-8);
    auto tiles=w.terrain_batch(changed);CHECK(tiles.size()==4&&!tiles.front().vertices.empty());
    CHECK(sculpt(terrain,24,0,2,-1).empty());CHECK(validate_terrain(terrain).empty());
    CHECK(occupied(terrain,{3,3,5}));CHECK(carve(terrain,{3,3,5}));CHECK(!occupied(terrain,{3,3,5}));CHECK(!carve(terrain,{3,0,5}));
    CHECK(!mine_mesh(terrain,{0,0,4}).empty());CHECK(mine_chunks().size()==18);
    CHECK(base_water(terrain,-27,0).present&&!base_water(terrain,0,0).present);
    auto world=w.state();world.terrain.removed.insert({0,0,0});CHECK(!w.replace(world).empty());
    w.clear();int frame=w.add("block",{}),wheel=w.add("wheel",{1,0,0}),strut=w.add("strut",{0,1,0}),hub=w.add("wheel_hub",{0,.5,0});
    CHECK(w.connect(frame,wheel,"hinge").empty());CHECK(!w.connect(wheel,frame,"weld").empty());CHECK(w.connect(strut,hub,"suspension",.5).empty());
    CHECK(!w.connect(frame,hub,"suspension",.5).empty());CHECK(std::abs(spring_force(.3,.5,.1,100,6,250)-19.4)<1e-9);
    CHECK(spring_force(.3,.5,0,100,6,250,true)==0);
    auto invalid_joint=w.state();invalid_joint.links[0].joint.axis=4;CHECK(!w.replace(invalid_joint).empty());
    w.clear();auto& flood=w.runtime().terrain;flood.mode=4;flood.water.enabled=true;flood.water.underground=true;
    CHECK(add_water(flood,1,0,1,4)==4);CHECK(add_water(flood,23,1,1,4)==4);
    CHECK(add_water(flood,35,3,35,4)==4); // air in initial mine corridor
    auto volume=water_volume(flood);CHECK(std::abs(volume-12)<1e-8);
    for(int i=0;i<20;++i)CHECK(w.water_step(.1));
    CHECK(std::abs(water_volume(flood)-volume)<1e-7);CHECK(!dynamic_water_mesh(flood).empty());
    flood.water.rain=true;CHECK(w.water_step(.1));CHECK(water_volume(flood)>volume);
    auto invalid_water=w.state();invalid_water.terrain.water.cave[{0,0}]=15;CHECK(!w.replace(invalid_water).empty());
    CHECK(catalog().size()==111);w.clear();for(auto& s:catalog())CHECK(w.add(s.kind,{})>0);CHECK(Workshop::validate(w.state()).empty());
    w.clear();int servo=w.add("servo",{}),arm=w.add("beam",{}),rack=w.add("rack",{}),piston=w.add("piston",{}),winch=w.add("winch",{}),hook=w.add("hook",{}),guide=w.add("pulley",{}),water_pump=w.add("water_pump",{}),intake=w.add("water_port",{}),outlet=w.add("water_port",{});
    CHECK(w.connect(servo,arm,"servo_joint").empty());CHECK(w.connect(rack,arm,"linear_drive").empty());CHECK(w.connect(piston,arm,"actuator").empty());
    CHECK(w.connect(winch,hook,"winch_cable",3).empty());CHECK(w.connect(winch,guide,"winch_guide").empty());CHECK(w.connect(arm,hook,"physical_rope",2).empty());
    CHECK(w.connect(water_pump,intake,"water_intake").empty());CHECK(w.connect(water_pump,outlet,"water_outlet").empty());CHECK(!w.connect(water_pump,intake,"water_outlet").empty());
    CHECK(w.step(.016,controls));CHECK(w.state().links.size()==8);
    w.clear();auto& wet=w.runtime().terrain;wet.mode=4;wet.water.enabled=true;wet.water.underground=true;
    CHECK(add_water(wet,1,0,1,4)==4);double level=surface_height(wet,1,1);CHECK(transfer_water(wet,1,level,1,3,level,1,1)==1);CHECK(std::abs(water_volume(wet)-4)<1e-9);
    w.clear();int p1=w.add("block",{0,1,0}),p2=w.add("wheel",{1,1,0});CHECK(w.connect(p1,p2,"hinge").empty());auto group=w.connected(p1);CHECK(group.size()==2);
    auto assembly=w.assembly(group);std::vector<int> inserted;CHECK(w.insert_assembly(assembly,{0,0,3},inserted).empty());CHECK(inserted.size()==2&&w.state().parts.size()==4&&w.state().links.size()==2&&w.state().links.back().a!=p1);
    CHECK(w.translate(inserted,{0,1,0}));CHECK(w.find(inserted[0])->position.y==2);CHECK(w.rotate_group(inserted,1,1.57079632679));CHECK(std::abs(w.find(inserted[0])->position.x-.5)<1e-8);
    auto bad_assembly=assembly;bad_assembly.links[0].a=999999;CHECK(!w.insert_assembly(bad_assembly,{},inserted).empty());CHECK(w.state().parts.size()==4);
    w.clear();auto& wide=w.runtime().terrain;wide.mode=4;wide.wide=true;CHECK(all_sectors(true).size()==256);CHECK(region_sectors(180,180,2,true).size()==9);
    CHECK(!sculpt(wide,150,150,4,-1).empty());CHECK(validate_terrain(wide).empty());CHECK(!w.terrain_batch(region_sectors(150,150,1,true)).empty());
    CHECK(add_water(wide,151,0,151,4)==0);wide.water.enabled=true;CHECK(add_water(wide,151,0,151,4)==4);CHECK(w.water_step(.1));
    TerrainState unsupported;unsupported.mode=4;CHECK(collapse(unsupported).empty());for(int x=0;x<12;++x)for(int z=0;z<12;++z)carve(unsupported,{x,1,z});
    auto fallen=collapse(unsupported,3);CHECK(fallen.size()==3);for(auto k:fallen)CHECK(!occupied(unsupported,k));
    w.clear();int wr=w.add("winch",{}),hr=w.add("hook",{2,0,0});CHECK(w.connect(wr,hr,"winch_cable",2).empty());auto settings=w.state();settings.links[0].segmented=true;settings.links[0].cable_nodes=12;CHECK(w.replace(settings).empty());settings.links[0].cable_nodes=13;CHECK(!w.replace(settings).empty());CHECK(w.state().links[0].cable_nodes==12);
    // Cached topology cannot retain dangling IDs, including direct runtime edits.
    w.clear();b=w.add("battery",{});m=w.add("motor",{});CHECK(w.connect(b,m,"wire").empty());controls.fill(0);CHECK(w.step(.016,controls));auto builds=w.topology_rebuilds();CHECK(w.step(.016,controls));CHECK(w.topology_rebuilds()==builds);
    w.runtime().links[0].b=999999;CHECK(!w.step(.016,controls));w.runtime().links[0].b=m;CHECK(w.step(.016,controls));CHECK(w.topology_rebuilds()==builds+1);
    // Two parallel loads exceed the fuse together: neither receives energy on the trip tick.
    w.clear();b=w.add("battery",{});int fuse=w.add("fuse",{}),la=w.add("lamp",{}),lb=w.add("lamp",{});w.find(fuse)->current_limit=5;CHECK(w.connect(b,fuse,"wire").empty());CHECK(w.connect(fuse,la,"wire").empty());CHECK(w.connect(fuse,lb,"wire").empty());CHECK(w.step(.016,controls));CHECK(!w.find(fuse)->enabled&&w.find(la)->power==0&&w.find(lb)->power==0&&w.find(b)->charge==w.find(b)->capacity);
    w.clear();b=w.add("battery",{});la=w.add("lamp",{});w.find(b)->charge=.1;CHECK(w.connect(b,la,"wire").empty());CHECK(w.step(.1,controls));CHECK(w.find(b)->charge<1e-9&&w.find(la)->power>0&&w.find(la)->power<1);CHECK(w.step(.1,controls));CHECK(w.find(la)->power==0);
    CHECK(cable_tension(1,1.1,5,100)==0);CHECK(std::abs(cable_tension(1.2,1,0,100)-20)<1e-8);CHECK(reel_length(2,3,100,2,.2,100,50,true,.5,10,.1)==2);
    CHECK(reel_length(2,3,0,0,.2,100,0,false,.5,10,.1)==3);CHECK(reel_length(2,3,-100,2,.2,100,50,true,.5,10,.1)>2);
    CHECK(motor_speed(0,120,1,1,.1,0,.016)>0&&motor_speed(0,120,1,1,.1,0,.016)<120);
    w.clear();for(int k=0;k<150;++k){int a=w.add("block",{});CHECK(a>0&&w.erase(a));CHECK(w.step(.016,controls));}CHECK(w.state().parts.empty());
    ChannelConfig channel;channel.low=-.25;channel.high=.75;channel.rest=.1;channel.value=.1;channel.invert=true;CHECK(channel_output(channel,1)==-.75);CHECK(channel_output(channel,-1)==.25);
    w.clear();b=w.add("battery",{});m=w.add("motor",{});w.find(m)->channel=1;w.runtime().panel[0]=channel;CHECK(w.connect(b,m,"wire").empty());controls[0]=1;CHECK(w.step(.016,controls));CHECK(std::abs(w.find(m)->rpm+90)<1e-8);
    auto no_snap=w.state();no_snap.snap_step=0;CHECK(w.replace(no_snap).empty());
    // Bounded nodal energy and same-tick fuse re-solve.
    w.clear();b=w.add("battery",{});la=w.add("lamp",{});pos=w.add("circuit_node",{});neg=w.add("ground",{});w.find(b)->charge=.05;
    for(auto edge:std::vector<Link>{{b,pos,"terminal_p"},{b,neg,"terminal_n"},{la,pos,"terminal_p"},{la,neg,"terminal_n"}})CHECK(w.connect(edge.a,edge.b,edge.kind).empty());
    CHECK(w.step(.1,controls));CHECK(w.find(la)->amps*w.find(la)->measured_voltage*.1<=.050001&&w.find(b)->charge<.000001);
    // Closed hydraulic inventory: two cylinders share one reservoir.
    w.clear();b=w.add("battery",{});res=w.add("reservoir",{});pump=w.add("pump",{});valve=w.add("valve",{});c=w.add("hydraulic",{});int c2=w.add("hydraulic",{});block=w.add("block",{0,1,0});int block2=w.add("block",{0,2,0});w.find(res)->fluid_volume=.01;
    CHECK(w.connect(b,pump,"wire").empty());CHECK(w.connect(res,pump,"hose").empty());CHECK(w.connect(pump,valve,"hose").empty());CHECK(w.connect(valve,c,"hose").empty());CHECK(w.connect(valve,c2,"hose").empty());CHECK(w.connect(c,block,"fluid_actuator").empty());CHECK(w.connect(c2,block2,"fluid_actuator").empty());
    for(int i=0;i<30;++i){CHECK(w.step(.1,controls));double total=w.find(res)->fluid_volume+w.find(c)->extension*w.find(c)->area*1000+w.find(c2)->extension*w.find(c2)->area*1000;CHECK(std::abs(total-.01)<1e-8);}
    w.find(valve)->enabled=false;double extension=w.find(c)->extension;CHECK(w.step(.1,controls));CHECK(w.find(c)->extension==extension);
    // Compressor cannot create more tank volume than its supply budget.
    w.clear();b=w.add("battery",{});int comp=w.add("compressor",{}),tank1=w.add("air_tank",{}),tank2=w.add("air_tank",{});CHECK(w.connect(b,comp,"wire").empty());CHECK(w.connect(comp,tank1,"hose").empty());CHECK(w.connect(comp,tank2,"hose").empty());CHECK(w.step(.1,controls));
    CHECK(w.find(tank1)->fluid_volume+w.find(tank2)->fluid_volume<=w.find(comp)->flow_limit*.1+1e-9);CHECK(w.find(tank1)->fluid_volume>0&&w.find(tank2)->fluid_volume>0);
    std::vector<PulleyGuide> guides{{{0,0,0},{0,1,0},.5,0}};
    auto route=routed_cable({-2,0,0},{2,0,0},guides);CHECK(route.tangent&&route.length>4&&route.length<4.3);CHECK(route.contacts[0].wrap>0);
    auto poly=route_polyline({-2,0,0},{2,0,0},guides,route);CHECK(poly.size()>3);
    auto moving=routed_cable({-1,0,3},{1,0,3},guides);CHECK(moving.tangent&&moving.contacts[0].wrap>2);
    guides[0].friction=.2;auto tension=span_tensions(100,guides,moving,true);CHECK(tension[0]==100&&tension[1]>0&&tension[1]<100);
    tension=span_tensions(100,guides,moving,false);CHECK(tension[1]==100&&tension[0]<100);
    CHECK(!routed_cable({0,5,0},{2,0,0},guides).tangent);
    for(auto& spec:catalog()){Part p;p.kind=spec.kind;p.dimensions=spec.size;auto g=part_geometry(p);CHECK(!g.groups.empty()&&!g.colliders.empty()&&g.colliders.size()<=8);for(auto& group:g.groups){CHECK(!group.vertices.empty()&&group.vertices.size()%3==0);for(auto& v:group.vertices)CHECK(std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z)&&std::isfinite(v.nx)&&std::isfinite(v.ny)&&std::isfinite(v.nz));}CHECK(g.maximum.x>g.minimum.x&&g.maximum.y>g.minimum.y&&g.maximum.z>g.minimum.z);CHECK(!part_category(p.kind).empty());}
    Part geom_gear;geom_gear.kind="gear";auto geom_first=part_geometry(geom_gear);auto geom_key=geometry_key(geom_gear);geom_gear.teeth=36;auto geom_second=part_geometry(geom_gear);CHECK(geometry_key(geom_gear)!=geom_key&&geom_second.maximum.x>geom_first.maximum.x&&geom_second.groups[0].vertices.size()>geom_first.groups[0].vertices.size());
    Part geom_bucket;geom_bucket.kind="bucket";CHECK(part_geometry(geom_bucket).colliders.size()==5);
    w.clear();int ea=w.add("block",{0,2,0}),eb=w.add("wheel",{2,2,0});CHECK(w.connect(ea,eb,"hinge",2).empty());CHECK(w.transform_group({ea,eb},{1,0,0},{0,1.57079632679,0},1).empty());CHECK(std::abs(w.find(ea)->position.z-1)<1e-8);CHECK(w.lock_group({ea},true).empty());auto edit_old=w.find(ea)->position;CHECK(!w.transform_group({ea,eb},{1,0,0},{},1).empty()&&w.find(ea)->position.x==edit_old.x);CHECK(w.lock_group({ea},false).empty());CHECK(w.transform_group({ea,eb},{},{},2).empty()&&w.find(ea)->scale==2);std::vector<int> repeated;CHECK(w.pattern({ea,eb},{4,0,0},3,2,repeated).empty()&&repeated.size()==6&&w.state().links.size()==4);CHECK(std::abs(w.find(repeated[0])->position.z+w.find(ea)->position.z)<1e-8);CHECK(!w.pattern({ea,eb},{},9,-1,repeated).empty());CHECK(w.state().parts.size()==8);
    {ChannelConfig q;q.low=-.5;q.high=.7;q.rest=.1;CHECK(std::abs(touch_axis(q,-1)+.5)<1e-9&&std::abs(touch_axis(q,1)-.7)<1e-9&&touch_axis(q,0)==q.rest);auto bad=w.state();bad.touch_layout[0].size=1;CHECK(!w.replace(bad).empty());}
    {auto plan=plan_stream(true,0,0,2,{{150,150,30,0,2}});CHECK(plan.physical.contains({144,144})&&plan.physical.contains({168,144}));CHECK(plan.visual.size()>plan.physical.size());CHECK(plan.retain.size()>=plan.visual.size());auto terrain=TerrainState{};terrain.mode=4;terrain.wide=true;std::unique_ptr<msl_context,decltype(&msl_destroy)> ctx(msl_create(1),msl_destroy);auto full=generate_terrain(ctx.get(),terrain,{{-96,-96}});CHECK(full.size()==1);auto low=terrain_lod(full[0].vertices,{-96,-96},3);CHECK(low.size()<full[0].vertices.size()&&low.size()%3==0);for(auto& v:full[0].vertices)if(v.x==-96||v.x==-72||v.z==-96||v.z==-72)CHECK(std::any_of(low.begin(),low.end(),[&](auto& q){return q.x==v.x&&q.y==v.y&&q.z==v.z;}));auto hole=generate_terrain(ctx.get(),terrain,{{24,24}});CHECK(hole.size()==1&&terrain_lod(hole[0].vertices,{24,24},4).size()==hole[0].vertices.size());}
    {TerrainState env;env.mode=4;env.wide=true;auto rows=sector_scenery(env,{-96,-96});CHECK(!rows.empty());auto id=rows[0].id;env.scenery_damage[id]=1;auto restored=sector_scenery(env,{-96,-96});CHECK(std::none_of(restored.begin(),restored.end(),[&](auto& r){return r.id==id;}));CHECK(affected_mine_chunks({3,3,3}).size()==4);CHECK(affected_mine_chunks({1,1,1}).size()==1);env.water.enabled=env.water.rain=env.water.catchment_rain=true;std::unique_ptr<msl_context,decltype(&msl_destroy)> ctx(msl_create(1),msl_destroy);CHECK(step_water(env,ctx.get(),1));CHECK(env.water.rain_input>0&&env.water.rain_cursor==64);CHECK(std::abs(water_volume(env)-env.water.rain_input-env.water.source_input+env.water.source_output)<1e-4);}
    {TimingWindow<4> timing;for(double v:{1.,2.,3.,4.,5.})timing.add(v);auto stats=timing.stats();CHECK(stats.n==4&&stats.median==3&&stats.peak==5);QualityController quality;CHECK(quality.update(0,35,1)==0&&quality.update(0,35,1)==0&&quality.update(0,35,1)==1);}
    {WaterSample sample{true,1,2,0};auto dry=hydro_force(sample,3,1,1,2,9.8,45,0,0,0),wet=hydro_force(sample,0,1,1,2,9.8,45,0,-1,0);CHECK(dry.submersion==0&&dry.lift==0&&wet.submersion==1&&wet.lift>0&&wet.lift<=2*9.8*6&&wet.drag_x>0&&wet.drag_y>0);}
    {Workshop large(2);for(int i=0;i<4200;++i)CHECK(large.add("block",{double(i%100),2,double(i/100)})>0);std::array<double,8> ch{};CHECK(large.step(1./60,ch));CHECK(Workshop::validate(large.state()).empty());CHECK(large.state().parts.size()==4200);}
    {using namespace msl::app;Life l;l.survival=true;initialize_life(l);TerrainState env;env.mode=4;env.wide=true;generate_life_sector(l,env,{0,24});CHECK(l.generated.size()==1&&!l.entities.empty());auto before=l.entities.size();generate_life_sector(l,env,{0,24});CHECK(l.entities.size()==before);CHECK(!craft(l,0).empty());grant(l,Item::wood,10);grant(l,Item::stone,10);CHECK(craft(l,0).empty()&&l.items[int(Item::pickaxe)]==1);CHECK(craft(l,2).empty());l.px=5;l.pz=5;CHECK(plant(l,env,5,5).empty());int crop=l.next_id-1;for(int i=0;i<90;++i)life_tick(l,env,1,12,false,false,0);CHECK(l.entities.at(crop).growth>=.999);l.entities.at(crop).growth=1;CHECK(interact(l,crop,true).empty()&&l.items[int(Item::wheat)]==3);l.entities.emplace(99999,WorldEntity{99999,EntityKind::villager,5,5,1,0,false,12});CHECK(trade(l,99999,Item::wheat,3,false).empty());CHECK(l.items[int(Item::coin)]==3);CHECK(trade(l,99999,Item::berry,1,true).empty());CHECK(eat(l,Item::berry).empty());auto inv=l.items;l.rules.keep_inventory=true;respawn(l);CHECK(l.items==inv&&l.deaths==1);l.rules.keep_inventory=false;respawn(l);CHECK(l.items==Inventory{}&&l.deaths==2);CHECK(validate_life(l).empty());l.px=l.pz=0;grant(l,Item::wheat,2);l.entities.emplace(99997,WorldEntity{99997,EntityKind::cow,0,0,3,0,false,0});l.entities.emplace(99998,WorldEntity{99998,EntityKind::cow,1,0,3,0,false,0});auto n=l.entities.size();CHECK(feed_animal(l,99997).empty()&&feed_animal(l,99998).empty()&&l.entities.size()==n+1);for(auto& p:catalog()){auto price=part_cost(p.kind);CHECK(std::any_of(price.begin(),price.end(),[](int n){return n>0;}));}}
    for(int i=0;i<int(example_names().size());++i){State example;auto error=make_example(i,example);if(!error.empty())std::cerr<<i<<": "<<error<<"\n";CHECK(error.empty()&&!example.parts.empty()&&!example.links.empty());Workshop demo(1);CHECK(demo.replace(std::move(example)).empty());std::array<double,8> ch{};ch.fill(.5);for(int tick=0;tick<120;++tick)CHECK(demo.step(1./60,ch));}
    {auto clear=bake_ambient({{{0,0,0},{1,1,1}}});auto roof=bake_ambient({{{0,0,0},{1,1,1}},{{0,2,0},{6,.3,6}}});CHECK(clear.size()==1&&clear[0]==1&&roof[0]<.8&&roof[1]==1);}
    {Workshop phase(2);std::array<double,8> ch{};int battery=phase.add("battery",{}),motor=phase.add("stepper_motor",{}),gear=phase.add("helical_gear",{}),ratchet=phase.add("ratchet",{}),bearing=phase.add("bearing",{});
     CHECK(phase.connect(battery,motor,"wire").empty());CHECK(phase.connect(motor,gear,"shaft").empty());CHECK(phase.connect(gear,ratchet,"shaft").empty());CHECK(phase.connect(ratchet,bearing,"shaft").empty());CHECK(phase.step(1./60,ch));CHECK(phase.find(bearing)->rpm>0&&phase.find(motor)->torque>0);phase.find(motor)->target_rpm=-120;CHECK(phase.step(1./60,ch));CHECK(phase.find(ratchet)->rpm==0&&phase.find(bearing)->rpm==0);phase.find(ratchet)->gear_ratio=-1;CHECK(phase.step(1./60,ch));CHECK(phase.find(bearing)->rpm<0);
     auto p=*phase.find(gear);auto key=geometry_key(p);p.helix_angle=-25;CHECK(geometry_key(p)!=key);CHECK(!part_geometry(p).groups.empty());}
    {Workshop phase(1);std::array<double,8> ch{};int a=phase.add("lever",{}),b=phase.add("lever",{}),clock=phase.add("lever",{}),mem=phase.add("logic_memory",{}),mux=phase.add("multiplexer",{}),out=phase.add("display",{});
     phase.find(a)->channel=1;phase.find(b)->channel=2;phase.find(clock)->channel=3;
     CHECK(phase.connect(a,mem,"signal").empty()&&phase.connect(clock,mem,"signal").empty());
     CHECK(phase.connect(mem,mux,"signal").empty()&&phase.connect(b,mux,"signal").empty()&&phase.connect(clock,mux,"signal").empty()&&phase.connect(mux,out,"signal").empty());
     ch[0]=.25;ch[1]=-.5;ch[2]=1;CHECK(phase.step(.016,ch));CHECK(std::abs(phase.find(mem)->memory_value-.25)<1e-8);CHECK(std::abs(phase.find(out)->sensor_value+.5)<1e-8);
     ch[0]=.8;CHECK(phase.step(.016,ch));CHECK(std::abs(phase.find(mem)->memory_value-.25)<1e-8);ch[2]=0;CHECK(phase.step(.016,ch));CHECK(std::abs(phase.find(out)->sensor_value-.25)<1e-8);
     auto state=phase.state();CHECK(phase.replace(state).empty());CHECK(std::abs(phase.find(mem)->memory_value-.25)<1e-8);}
    {Workshop phase(1);std::array<double,8> ch{};int b=phase.add("battery",{}),lamp=phase.add("lamp",{}),sensor=phase.add("current_sensor",{}),display=phase.add("display",{});CHECK(phase.connect(b,lamp,"wire").empty());CHECK(phase.connect(lamp,sensor,"signal").empty());CHECK(phase.connect(sensor,display,"signal").empty());CHECK(phase.step(.016,ch));CHECK(phase.find(sensor)->sensor_value>0);CHECK(phase.step(.016,ch));CHECK(phase.find(display)->sensor_value>0);}
    {Workshop phase(2);State state;constexpr int count=12000;state.parts.reserve(count);state.links.reserve(count-1);
     for(int i=1;i<=count;++i){Part p;p.id=i;p.kind=i==1?"lever":"signal_math";if(i==1)p.control=.375;state.parts.push_back(p);if(i>1)state.links.push_back({i-1,i,"signal"});}
     CHECK(phase.replace(std::move(state)).empty());std::array<double,8> ch{};CHECK(phase.step(.016,ch));CHECK(std::abs(phase.find(count)->signal-.375)<1e-8);auto builds=phase.topology_rebuilds();CHECK(phase.step(.016,ch)&&phase.topology_rebuilds()==builds);}
    {Workshop phase(2);State state;constexpr int count=12000;state.parts.reserve(count);state.links.reserve(count-1);
     for(int i=1;i<=count;++i){Part p;p.id=i;p.kind="axle";if(i==count)p.measured_load=.8;state.parts.push_back(p);if(i>1)state.links.push_back({i-1,i,"shaft"});}
     CHECK(phase.replace(std::move(state)).empty());phase.report_loads();CHECK(std::abs(phase.find(1)->load_fraction-.8)<1e-8);}
    {Workshop phase(2);std::array<double,8> ch{};int source=phase.add("regulated_supply",{}),motor=phase.add("brushless_motor",{}),gear=phase.add("variable_gearbox",{}),clutch=phase.add("progressive_clutch",{}),out=phase.add("axle",{});CHECK(phase.connect(source,motor,"wire").empty());CHECK(phase.connect(motor,gear,"shaft").empty()&&phase.connect(gear,clutch,"shaft").empty()&&phase.connect(clutch,out,"shaft").empty());phase.find(gear)->channel=1;phase.find(clutch)->channel=2;ch[0]=1;ch[1]=1;for(int i=0;i<60;++i)CHECK(phase.step(.016,ch));CHECK(phase.find(source)->charge<24000&&phase.find(out)->rpm>0);ch[1]=0;CHECK(phase.step(.016,ch)&&phase.find(out)->rpm==0);}
    {Workshop phase(1);int a=phase.add("lever",{}),b=phase.add("lever",{}),pid=phase.add("pid_controller",{});phase.find(a)->control=.7;phase.find(b)->control=.2;CHECK(phase.connect(a,pid,"signal").empty()&&phase.connect(b,pid,"signal").empty());std::array<double,8> ch{};CHECK(phase.step(.1,ch));CHECK(phase.find(pid)->signal>.49&&phase.find(pid)->signal<.6);phase.find(b)->control=.7;CHECK(phase.step(.1,ch));CHECK(std::isfinite(phase.find(pid)->signal));}
    {Workshop phase(1);int b=phase.add("battery",{}),ind=phase.add("inductor",{}),pos=phase.add("circuit_node",{}),neg=phase.add("ground",{});for(int id:{b,ind}){CHECK(phase.connect(id,pos,"terminal_p").empty()&&phase.connect(id,neg,"terminal_n").empty());}std::array<double,8> ch{};CHECK(phase.step(.01,ch));double i=phase.find(ind)->inductor_current;CHECK(i>0);CHECK(phase.step(.01,ch)&&phase.find(ind)->inductor_current>i);}
    {Workshop phase(1);State state;for(int i=0;i<40;++i){Part a;a.id=i*4+1;a.kind="battery";Part b=a;b.id++;b.kind="lamp";Part p=a;p.id+=2;p.kind="circuit_node";Part g=a;g.id+=3;g.kind="ground";state.parts.insert(state.parts.end(),{a,b,p,g});for(int id:{a.id,b.id}){state.links.push_back({id,p.id,"terminal_p"});state.links.push_back({id,g.id,"terminal_n"});}}CHECK(phase.replace(std::move(state)).empty());std::array<double,8> ch{};CHECK(phase.step(.016,ch));CHECK(phase.find(158)->amps>0);}
    {Part p;p.kind="custom_block";p.bore=.6;CHECK(part_geometry(p).colliders.size()==4);Workshop phase(1);int a=phase.add("block",{}),b=phase.add("block",{});CHECK(phase.connect(a,b,"universal").empty());}
    {Workshop phase(1);int b=phase.add("battery",{}),r=phase.add("reservoir",{}),p=phase.add("pump",{}),v=phase.add("directional_valve",{}),c=phase.add("double_cylinder",{}),cargo=phase.add("block",{2,0,0});CHECK(phase.connect(b,p,"wire").empty()&&phase.connect(r,p,"hose").empty()&&phase.connect(p,v,"hose").empty()&&phase.connect(v,c,"hose").empty()&&phase.connect(c,cargo,"fluid_actuator").empty());std::array<double,8> ch{};CHECK(phase.step(.1,ch)&&phase.find(c)->extension==0);CHECK(phase.connect(c,r,"fluid_return").empty());CHECK(phase.step(.1,ch)&&phase.find(c)->extension>0);CHECK(std::abs(phase.find(r)->fluid_volume+phase.find(c)->extension*phase.find(c)->area*1000-2)<1e-8);}
    {Life l;l.enabled=true;l.survival=true;l.px=0;l.pz=0;WorldEntity chest{1000001,EntityKind::chest,1,0};l.entities.emplace(chest.id,chest);l.next_id=1000002;grant(l,Item::wood,12);CHECK(chest_transfer(l,chest.id,Item::wood,6,true).empty());CHECK(l.items[int(Item::wood)]==6&&l.entities.at(chest.id).stored[int(Item::wood)]==6);CHECK(chest_transfer(l,chest.id,Item::wood,7,false)!="");CHECK(chest_transfer(l,chest.id,Item::wood,6,false).empty()&&l.items[int(Item::wood)]==12);WorldEntity wolf{1000002,EntityKind::wolf,1,1};l.entities.emplace(wolf.id,wolf);l.next_id++;grant(l,Item::meat,3);CHECK(tame_wolf(l,wolf.id).empty()&&l.entities.at(wolf.id).tamed&&l.items[int(Item::meat)]==0);CHECK(validate_life(l).empty());}
    {CHECK(ackermann_angle(.5,2.5,1.5,true)>ackermann_angle(.5,2.5,1.5,false));CHECK(ackermann_angle(-.5,2.5,1.5,false)<ackermann_angle(-.5,2.5,1.5,true));CHECK(cable_body_budget(0,false)>cable_body_budget(2,true));CHECK(cable_demand(4,1,0)>250);Workshop phase(1);int lever=phase.add("lever",{}),steer=phase.add("steering_controller",{}),scope=phase.add("oscilloscope",{});phase.find(lever)->control=.5;CHECK(phase.connect(lever,steer,"signal").empty()&&phase.connect(steer,scope,"signal").empty());std::array<double,8> ch{};for(int i=0;i<150;++i)CHECK(phase.step(.016,ch));CHECK(phase.find(scope)->scope_samples.size()==120&&phase.find(scope)->sensor_value>.5);int a=phase.add("block",{});for(int i=0;i<10;++i){int b=phase.add("block",{double(i+1),0,0});CHECK(phase.connect(a,b,"physical_rope",2).empty());}}
    {TerrainState t;t.mode=4;t.wide=true;std::set<Biome> biomes;for(int x=-192;x<192;x+=24)for(int z=-192;z<192;z+=24)biomes.insert(biome_at(t,x,z));CHECK(biomes.size()==4);Life l;l.enabled=l.survival=true;grant(l,Item::sand,3);grant(l,Item::coal,1);CHECK(craft(l,5).empty()&&l.items[int(Item::glass)]==2);grant(l,Item::copper,1);CHECK(craft(l,8).empty()&&l.items[int(Item::copper_wire)]==4);l.rules.crop_irrigation=true;int id=l.next_id++;l.entities.emplace(id,WorldEntity{id,EntityKind::crop,0,0});life_tick(l,t,1,12,false,false,0);CHECK(l.entities.at(id).growth<.01);l.entities.emplace(l.next_id,WorldEntity{l.next_id,EntityKind::well,1,1});++l.next_id;double before=l.entities.at(id).growth;life_tick(l,t,1,12,false,false,0);CHECK(l.entities.at(id).growth-before>.01);CHECK(validate_life(l).empty());}
    {Workshop phase(2);State state;constexpr int depth=12000;for(int i=1;i<=depth+2;++i){Part q;q.id=i;q.kind=i==1?"battery":i<=depth?"switch":"lamp";state.parts.push_back(q);if(i>1)state.links.push_back({i<=depth?i-1:depth,i,"wire"});}CHECK(phase.replace(std::move(state)).empty());std::array<double,8> ch{};CHECK(phase.step(.016,ch));CHECK(std::abs(phase.find(1)->amps-6)<1e-8&&phase.find(depth+2)->power>.99);phase.find(depth/2)->enabled=false;CHECK(phase.step(.016,ch)&&phase.find(depth+2)->power==0);}
    {Workshop phase(1);int delay=phase.add("signal_delay",{}),math=phase.add("signal_math",{});phase.find(math)->bias=.2;phase.find(math)->gain=.5;CHECK(phase.connect(delay,math,"signal").empty()&&phase.connect(math,delay,"signal").empty());std::array<double,8> ch{};CHECK(phase.step(.016,ch)&&std::abs(phase.find(math)->signal-.2)<1e-8);CHECK(phase.step(.016,ch)&&std::abs(phase.find(math)->signal-.3)<1e-8);for(int i=0;i<20;++i)CHECK(phase.step(.016,ch));CHECK(std::abs(phase.find(math)->signal-.4)<1e-6);}
    std::cout<<"WORKSHOP CORE PASS\n";
}
