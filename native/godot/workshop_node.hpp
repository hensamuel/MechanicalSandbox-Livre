#pragma once
#include "msl/workshop.hpp"
#include "save_codec.hpp"
#include "msl/cable_geometry.hpp"
#include "msl/part_geometry.hpp"
#include "msl/performance.hpp"
#include "msl/render_opt.hpp"
#include "touch_overlay.hpp"
#include "library_preview.hpp"
#include <godot_cpp/classes/convex_polygon_shape3d.hpp>
#include <godot_cpp/classes/multi_mesh.hpp>
#include <godot_cpp/classes/multi_mesh_instance3d.hpp>
#include <godot_cpp/classes/occluder_instance3d.hpp>
#include <godot_cpp/classes/box_occluder3d.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/progress_bar.hpp>
#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/directional_light3d.hpp>
#include <godot_cpp/classes/static_body3d.hpp>
#include <godot_cpp/classes/rigid_body3d.hpp>
#include <godot_cpp/classes/collision_shape3d.hpp>
#include <godot_cpp/classes/box_shape3d.hpp>
#include <godot_cpp/classes/cylinder_shape3d.hpp>
#include <godot_cpp/classes/capsule_shape3d.hpp>
#include <godot_cpp/classes/sphere_shape3d.hpp>
#include <godot_cpp/classes/capsule_mesh.hpp>
#include <godot_cpp/classes/physics_direct_body_state3d.hpp>
#include <godot_cpp/classes/cpu_particles3d.hpp>
#include <godot_cpp/classes/character_body3d.hpp>
#include <godot_cpp/classes/omni_light3d.hpp>
#include <godot_cpp/classes/input.hpp>
#include <godot_cpp/classes/box_mesh.hpp>
#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/concave_polygon_shape3d.hpp>
#include <godot_cpp/classes/physics_material.hpp>
#include <godot_cpp/classes/joint3d.hpp>
#include <godot_cpp/classes/generic6_dof_joint3d.hpp>
#include <godot_cpp/classes/hinge_joint3d.hpp>
#include <godot_cpp/classes/pin_joint3d.hpp>
#include <godot_cpp/classes/slider_joint3d.hpp>
#include <godot_cpp/classes/world3d.hpp>
#include <godot_cpp/classes/physics_direct_space_state3d.hpp>
#include <godot_cpp/classes/physics_ray_query_parameters3d.hpp>
#include <godot_cpp/variant/packed_color_array.hpp>
#include <godot_cpp/variant/packed_vector3_array.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/classes/cylinder_mesh.hpp>
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/standard_material3d.hpp>
#include <godot_cpp/classes/immediate_mesh.hpp>
#include <godot_cpp/classes/world_environment.hpp>
#include <godot_cpp/classes/environment.hpp>
#include <godot_cpp/classes/canvas_layer.hpp>
#include <godot_cpp/classes/panel_container.hpp>
#include <godot_cpp/classes/theme.hpp>
#include <godot_cpp/classes/style_box_flat.hpp>
#include <godot_cpp/classes/text_server.hpp>
#include <godot_cpp/classes/v_box_container.hpp>
#include <godot_cpp/classes/h_box_container.hpp>
#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/option_button.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/h_slider.hpp>
#include <godot_cpp/classes/line_edit.hpp>
#include <godot_cpp/classes/label3d.hpp>
#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/classes/input_event_mouse_motion.hpp>
#include <godot_cpp/classes/input_event_screen_touch.hpp>
#include <godot_cpp/classes/input_event_screen_drag.hpp>
#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/file_dialog.hpp>
#include <godot_cpp/classes/confirmation_dialog.hpp>
#include <godot_cpp/classes/text_edit.hpp>
#include <godot_cpp/classes/scroll_container.hpp>
#include <godot_cpp/classes/dir_access.hpp>
#include <godot_cpp/classes/json.hpp>
#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <algorithm>
#include <future>
#include <chrono>
#include <numeric>
#include <random>
#include <iterator>
#include <cmath>
#include <unordered_map>
#include <unordered_set>
#include <memory>
#include <string>

namespace godot {
class MSLImpactBody: public RigidBody3D {
    GDCLASS(MSLImpactBody,RigidBody3D)
protected:
    static void _bind_methods(){}
public:
    double impact=0,cooldown=0;
    String scenery_id;
    void _integrate_forces(PhysicsDirectBodyState3D* state) override{
        if(!state)return;cooldown=std::max(0.,cooldown-double(state->get_step()));if(cooldown>0)return;
        double peak=0;String scenery;
        for(int i=0;i<state->get_contact_count();++i){double force=state->get_contact_impulse(i).length();if(force>peak){peak=force;auto* other=state->get_contact_collider_object(i);scenery=other&&other->has_meta("scenery_id")?String(other->get_meta("scenery_id")):String();}}
        if(peak>8){impact=std::max(impact,peak);scenery_id=scenery;cooldown=.15;}
    }
};
class MSLWorkshop : public Node3D {
    GDCLASS(MSLWorkshop,Node3D)
    using Model=msl::app::Workshop;
    using Part=msl::app::Part;
    using State=msl::app::State;
    using Vec=msl::app::Vec3;
    using Item=msl::app::Item;using EntityKind=msl::app::EntityKind;
    int life_selected_=0;double life_clock_=0,life_render_clock_=0,fall_peak_=0;bool life_dirty_=true;Label* life_label_=nullptr;Control* hotbar_panel_=nullptr;HBoxContainer* vitals_panel_=nullptr;std::array<Button*,8> hotbar_buttons_{};std::array<ProgressBar*,4> vitals_{};OptionButton* example_select_=nullptr;OptionButton* recipe_select_=nullptr;OptionButton* item_select_=nullptr;std::map<msl::app::SectorKey,MultiMeshInstance3D*> life_batches_;std::map<int,StaticBody3D*> life_colliders_;Ref<BoxMesh> life_cube_;Ref<ShaderMaterial> life_material_;Ref<ImageTexture> atlas_;Ref<StandardMaterial3D> batch_material_;std::map<std::string,MultiMeshInstance3D*> part_batches_;bool part_batch_dirty_=true;double batch_clock_=0;size_t batched_parts_=0;std::map<int,Vector3> life_collider_positions_;std::map<msl::app::SectorKey,uint64_t> life_batch_hash_;struct BakedSector {uint64_t hash=0;std::vector<float> visibility;};std::map<msl::app::SectorKey,BakedSector> light_bake_;bool occlusion_=true;
    struct Visual {bool batched=false;MSLImpactBody* body=nullptr;MeshInstance3D* mesh=nullptr;Ref<StandardMaterial3D> material;Node3D* rotor=nullptr;Label3D* display=nullptr;Vector3 previous_velocity;std::vector<std::pair<msl::app::Motion,Node3D*>> animated;Ref<MultiMesh> belt;double belt_offset=0;};
    std::unique_ptr<Model> model_;
    std::unordered_map<int,Visual> visuals_;
    State before_;
    std::vector<State> undo_,redo_;
    std::vector<int> group_;
    bool multi_=false;
    bool gizmo_drag_=false;int gizmo_touch_=-2;Vector2 gizmo_start_,gizmo_screen_axis_;double gizmo_units_=0,gizmo_delta_=0;Vector3 gizmo_center_;std::vector<std::pair<int,Transform3D>> gizmo_original_;
    int edit_mode_=0,edit_axis_=0;double edit_step_=.25,edit_angle_=15,edit_scale_=1.1;bool editing_transform_=false,editing_pattern_=false;
    Node3D* ghost_=nullptr;Ref<StandardMaterial3D> ghost_material_;std::string ghost_key_;bool ghost_valid_=false,ghost_overlap_=false,pending_pick_=false;Vector3 ghost_position_;Vector2 pick_point_;MeshInstance3D* gizmo_=nullptr;Ref<ImmediateMesh> gizmo_mesh_;Ref<StandardMaterial3D> gizmo_material_;
    int library_mode_=0;
    bool inventory_dialog_=false;ConfirmationDialog* property_dialog_=nullptr;
    TextEdit* property_text_=nullptr;
    LineEdit* search_=nullptr;
    std::vector<int> catalog_indices_;
    double recovery_clock_=0;
    bool recovery_dirty_=false;
    int recovery_slot_=0;
    bool has_before_=false;
    bool physics_test_=false,test_ok_=true;
    int test_ticks_=0,test_winch_=0,test_hook_=0,test_servo_=0,test_cylinder_=0,test_wheel_=0,test_motor_=0;
    RigidBody3D* test_cable_node_=nullptr;Joint3D* test_other_joint_=nullptr;
    struct JointRuntime { Joint3D* node=nullptr;int a=0,b=0;std::string kind;Vector3 anchor_a,anchor_b,axis_a;int ticks=0; };
    std::vector<JointRuntime> joints_;
    std::vector<RigidBody3D*> rope_bodies_;
    std::vector<Joint3D*> rope_joints_;
    struct RopeGroup {int a=0,b=0;std::vector<RigidBody3D*> bodies;std::vector<Joint3D*> joints;};
    struct CableRuntime {int a=0,b=0;std::vector<RigidBody3D*> nodes;double tension=0;};
    std::vector<RopeGroup> ropes_;
    std::vector<CableRuntime> cables_;
    std::unordered_map<int,int> held_;
    std::map<msl::app::VoxelKey,double> drill_progress_;
    double drill_clock_=0;
    int camera_part_=0;
    CPUParticles3D* rain_=nullptr;
    CharacterBody3D* explorer_=nullptr;
    OmniLight3D* flashlight_=nullptr;
    Vector3 explore_spawn_,explore_move_;State explore_controls_;bool explore_sprint_=false;
    double explore_pitch_=0,geology_clock_=0;
    bool jump_requested_=false,flash_on_=false;
    int second_touch_=-1;
    Vector2 second_pointer_;
    double pinch_distance_=0;
    std::vector<std::pair<RigidBody3D*,double>> debris_;
    bool simulation_dirty_=true;
    struct GeometryCache {msl::app::PartGeometry geometry;std::vector<Ref<ArrayMesh>> meshes;std::vector<Ref<Shape3D>> shapes;Ref<BoxMesh> tread;};
    std::unordered_map<std::string,GeometryCache> geometry_cache_;
    Camera3D* camera_=nullptr;
    Node3D* terrain_root_=nullptr;
    MeshInstance3D* dynamic_water_=nullptr;
    std::vector<msl_vertex> last_water_mesh_;
    double physics_stream_clock_=0;double water_clock_=0,stream_clock_=0,weather_clock_=0,profile_clock_=0;
    std::future<std::vector<msl::app::TerrainMesh>> prefetch_;
    std::map<msl::app::SectorKey,std::vector<msl_vertex>> prefetched_;
    uint64_t terrain_revision_=0,prefetch_revision_=0;
    int worker_mode_=0,graphics_mode_=0,slow_windows_=0,fast_windows_=0;
    bool adaptive_=true;
    msl::app::TimingWindow<> frame_times_,physics_times_,solver_times_,water_times_,render_times_,stream_times_;
    msl::app::QualityController quality_controller_;bool diagnostics_=false;Label* diagnostics_label_=nullptr;double diagnostics_clock_=0,benchmark_clock_=0,benchmark_elapsed_=0;bool benchmark_active_=false;Ref<FileAccess> benchmark_file_;uint64_t benchmark_ticks_=0;double visual_clock_=0;unsigned participants_peak_=0;
    DirectionalLight3D* sun_=nullptr;
    Ref<Environment> environment_;
    std::map<msl::app::SectorKey,std::vector<StaticBody3D*>> scenery_;
    std::map<msl::app::SectorKey,StaticBody3D*> terrain_tiles_;
    std::map<msl::app::SectorKey,MeshInstance3D*> distant_tiles_;std::map<msl::app::SectorKey,int> distant_lod_;std::array<MultiMeshInstance3D*,3> distant_scenery_{};bool distant_scenery_dirty_=true;size_t stream_pending_=0;double stream_peak_ms_=0;
    std::map<msl::app::VoxelKey,StaticBody3D*> mine_tiles_;
    Ref<StandardMaterial3D> terrain_material_,rock_material_,water_material_;
    OptionButton* terrain_select_=nullptr;
    VBoxContainer* terrain_controls_=nullptr;
    FileDialog* library_=nullptr;
    ConfirmationDialog* preview_library_=nullptr;LineEdit* library_search_=nullptr;OptionButton* library_list_=nullptr;Label* library_details_=nullptr;MSLLibraryPreview* library_preview_=nullptr;std::vector<String> library_paths_;String library_path_,library_kind_;
    bool library_save_=false;
    bool library_external_=false,editing_link_=false,editing_channel_=false;
    int property_link_index_=-1;
    int terrain_tool_=0;
    bool pan_=false,pending_tap_=false;
    Vector2 pending_point_;
    Label* status_=nullptr;
    Label* inspection_=nullptr;
    Button* play_=nullptr;
    PanelContainer* bottom_ui_=nullptr;
    MSLTouchOverlay* touch_overlay_=nullptr;bool touch_edit_=false;
    OptionButton* catalog_=nullptr;
    OptionButton* category_=nullptr;OptionButton* link_list_=nullptr;std::vector<int> link_indices_;std::vector<VBoxContainer*> panels_;std::vector<Button*> tabs_;int panel_index_=0;Ref<Theme> ui_theme_;ConfirmationDialog* form_dialog_=nullptr;VBoxContainer* form_rows_=nullptr;Dictionary form_data_;std::vector<std::pair<String,LineEdit*>> form_fields_;int form_mode_=0;
    OptionButton* links_=nullptr;
    OptionButton* channel_select_=nullptr;
    HSlider* slider_=nullptr;
    LineEdit* program_=nullptr;
    MeshInstance3D* lines_=nullptr;
    Ref<ImmediateMesh> line_mesh_;
    Ref<StandardMaterial3D> line_material_;
    std::array<double,8> channels_{};
    int active_channel_=0;
    int selected_=0,origin_=0;
    bool running_=false,placing_=false,linking_=false,drag_=false,moved_=false;
    int touch_=-1;
    Vector2 pointer_;
    double yaw_=.65,pitch_=.65,distance_=15.,refresh_=0.;
    Vector3 focus_{0,1,0};
    static constexpr const char* kinds_[]={"wire","shaft","gear","belt","cross_belt","chain","terminal_p","terminal_n","hose","fluid_actuator","planet_ring","diff_left","diff_right","rope","spring","signal","bevel_drive","worm_drive","damper","weld","hinge","pin","slider","suspension","actuator","servo_joint","linear_drive","winch_cable","winch_guide","physical_rope","water_intake","water_outlet","universal","fluid_return","fuel_line","item_route","charge_target"};
    static constexpr const char* link_labels_[]={"Cabo elétrico","Eixo","Engrenamento","Correia","Correia cruzada","Corrente","Terminal +","Terminal −","Mangueira","Haste","Coroa planetária","Diferencial E","Diferencial D","Corda","Mola","Sinal","Cônica","Sem-fim","Amortecedor","Solda","Dobradiça","Pino","Deslizante","Suspensão","Atuador","Servo","Saída linear","Cabo de guincho","Polia-guia","Corda física","Captação","Descarga","Junta universal","Retorno hidráulico","Linha de combustível","Rota de itens","Saída de recarga"};
    static Vector3 v(Vec a){return Vector3(a.x,a.y,a.z);}
    static Vec plain(Vector3 a){return {a.x,a.y,a.z};}
    static Array arr(Vec p){Array a;a.append(p.x);a.append(p.y);a.append(p.z);return a;}
    static std::string str(const String& a){return std::string(a.utf8().get_data());}
    static String gs(const std::string& a){return String::utf8(a.c_str());}
    static Color color(uint32_t n){return Color(float((n>>16)&255)/255.f,float((n>>8)&255)/255.f,float(n&255)/255.f);}
    static bool number(const Variant& a){return (a.get_type()==Variant::INT||a.get_type()==Variant::FLOAT)&&std::isfinite(double(a));}
    static bool integer(const Variant& a){return number(a)&&std::floor(double(a))==double(a)&&std::abs(double(a))<=1000000;}
    static bool vector(const Variant& a,Vec& out){
        if(a.get_type()!=Variant::ARRAY)return false;Array r=a;
        if(r.size()!=3||!number(r[0])||!number(r[1])||!number(r[2]))return false;
        out={double(r[0]),double(r[1]),double(r[2])};return true;
    }
    void message(const String& t){if(status_)status_->set_text(t);}
    void apply_quality(int quality){graphics_mode_=std::clamp(quality,0,2);Engine::get_singleton()->set_max_fps(graphics_mode_==2?30:60);if(sun_)sun_->set_shadow(graphics_mode_==0&&!OS::get_singleton()->has_feature("mobile"));if(rain_&&rain_->get_amount()!=(graphics_mode_==0?160:graphics_mode_==1?70:20))rain_->set_amount(graphics_mode_==0?160:graphics_mode_==1?70:20);}
    void sync_performance(){auto& state=model_->state();worker_mode_=state.cpu_profile;adaptive_=state.adaptive_graphics;auto* os=OS::get_singleton();model_->set_workers(msl_recommended_workers(os->get_processor_count(),os->has_feature("mobile"),worker_mode_));apply_quality(state.performance);}
    String performance_line(){return "FPS "+String::num(Engine::get_singleton()->get_frames_per_second(),1)+" • P95 "+String::num(frame_times_.stats().p95,2)+" ms | física "+String::num(physics_times_.stats().p95,2)+" | solver "+String::num(solver_times_.stats().p95,2)+" | água "+String::num(water_times_.stats().p95,2)+" | stream "+String::num(stream_times_.stats().p95,2)+" | workers "+String::num_int64(participants_peak_)+"/"+String::num_int64(model_->workers())+" | setores "+String::num_int64(terrain_tiles_.size())+"+"+String::num_int64(distant_tiles_.size());}
    void benchmark_stop(){if(!benchmark_active_)return;benchmark_active_=false;if(benchmark_file_.is_valid()){benchmark_file_->flush();benchmark_file_->close();benchmark_file_.unref();}message("Diagnóstico salvo: user://benchmark-fase3.csv");}
    void benchmark_start(){if(benchmark_active_){benchmark_stop();return;}benchmark_file_=FileAccess::open("user://benchmark-fase3.csv",FileAccess::WRITE);if(benchmark_file_.is_null()){message("Não foi possível criar o relatório.");return;}benchmark_file_->store_line("segundos,ticks,pecas,links,perfil,workers,participantes,frame_p50_ms,frame_p95_ms,frame_p99_ms,physics_p95_ms,solver_p95_ms,water_p95_ms,process_p95_ms,stream_p95_ms,tiles_fisicos,tiles_visuais,pendentes,cache_geometria,agua_m3");benchmark_active_=true;benchmark_clock_=benchmark_elapsed_=0;benchmark_ticks_=0;message("Diagnóstico de até 60 min iniciado; pressione novamente para encerrar.");}
    void benchmark_tick(double dt){if(!benchmark_active_||!running_)return;benchmark_elapsed_+=dt;benchmark_clock_+=dt;if(benchmark_clock_<2)return;benchmark_clock_=0;auto fr=frame_times_.stats();String row=String::num(benchmark_elapsed_,2)+","+String::num_int64(benchmark_ticks_)+","+String::num_int64(model_->state().parts.size())+","+String::num_int64(model_->state().links.size())+","+String::num_int64(graphics_mode_)+","+String::num_int64(model_->workers())+","+String::num_int64(participants_peak_)+","+String::num(fr.median,4)+","+String::num(fr.p95,4)+","+String::num(fr.p99,4)+","+String::num(physics_times_.stats().p95,4)+","+String::num(solver_times_.stats().p95,4)+","+String::num(water_times_.stats().p95,4)+","+String::num(render_times_.stats().p95,4)+","+String::num(stream_times_.stats().p95,4)+","+String::num_int64(terrain_tiles_.size())+","+String::num_int64(distant_tiles_.size())+","+String::num_int64(stream_pending_)+","+String::num_int64(geometry_cache_.size())+","+String::num(msl::app::water_volume(model_->state().terrain),3);benchmark_file_->store_line(row);benchmark_file_->flush();if(benchmark_elapsed_>=3600)benchmark_stop();}

    void camera_update(){
        if(!camera_||explorer_)return;camera_part_=0;auto& state=model_->runtime();state.view_target=plain(focus_);state.view_yaw=std::remainder(yaw_,6.28318530718);yaw_=state.view_yaw;state.view_pitch=pitch_;state.view_distance=distance_;camera_->set_fov(state.view_fov);camera_->set_projection(state.view_ortho?Camera3D::PROJECTION_ORTHOGONAL:Camera3D::PROJECTION_PERSPECTIVE);if(state.view_ortho)camera_->set_size(std::max(2.,distance_));
        camera_->set_position(focus_+Vector3(std::sin(yaw_)*std::cos(pitch_),std::sin(pitch_),std::cos(yaw_)*std::cos(pitch_))*distance_);
        camera_->look_at(focus_);draw_gizmo();
    }
    void orbit(Vector2 d){
        if(explorer_){yaw_-=d.x*.007;explore_pitch_=std::clamp(explore_pitch_-d.y*.006,-1.45,1.45);return;}
        if(pan_){auto right=camera_->get_basis().get_column(0);auto forward=Vector3(std::sin(yaw_),0,std::cos(yaw_));
            focus_-=right*d.x*distance_*.0015;focus_+=forward*d.y*distance_*.0015;
        }else{yaw_-=d.x*.007;pitch_=std::clamp(pitch_+d.y*.006,.15,1.45);}
        camera_update();
    }
    Button* button(HBoxContainer* row,const String& label,int id){
        auto* b=memnew(Button);b->set_text(label);b->set_custom_minimum_size(Vector2(0,44));row->add_child(b);
        b->connect("pressed",Callable(this,"action").bind(id));return b;
    }
    HBoxContainer* scroll_row(VBoxContainer* parent){auto* scroll=memnew(ScrollContainer);scroll->set_custom_minimum_size(Vector2(0,50));scroll->set_vertical_scroll_mode(ScrollContainer::SCROLL_MODE_DISABLED);parent->add_child(scroll);auto* row=memnew(HBoxContainer);scroll->add_child(row);return row;}
    Ref<StyleBoxFlat> style(Color bg,int radius,int pad=10){Ref<StyleBoxFlat> s;s.instantiate();s->set_bg_color(bg);s->set_corner_radius_all(radius);for(auto side:{SIDE_LEFT,SIDE_TOP,SIDE_RIGHT,SIDE_BOTTOM})s->set_content_margin(side,pad);return s;}
    void make_theme(){ui_theme_.instantiate();ui_theme_->set_default_font_size(16);auto normal=style(Color(.15,.16,.20),15,10),hover=style(Color(.22,.22,.28),15,10),active=style(Color(.30,.25,.48),15,10);for(auto type:{"Button","OptionButton"}){ui_theme_->set_stylebox("normal",type,normal);ui_theme_->set_stylebox("hover",type,hover);ui_theme_->set_stylebox("pressed",type,active);ui_theme_->set_color("font_color",type,Color(.94,.94,.97));}ui_theme_->set_stylebox("normal","LineEdit",style(Color(.12,.13,.17),12,10));ui_theme_->set_stylebox("panel","PanelContainer",style(Color(.075,.082,.11,.96),22,8));ui_theme_->set_color("font_color","Label",Color(.88,.89,.94));ui_theme_->set_constant("separation","VBoxContainer",5);ui_theme_->set_constant("separation","HBoxContainer",6);}
    void update_touch_overlay(){if(!touch_overlay_)return;auto* state=explorer_?&explore_controls_:&model_->runtime();if(touch_overlay_->state!=state)touch_overlay_->release();touch_overlay_->state=state;touch_overlay_->editing=touch_edit_&&!explorer_;bool visible=explorer_?(OS::get_singleton()->has_feature("mobile")||model_->state().touch_enabled):model_->state().touch_enabled&&(running_||touch_edit_);if(!visible)touch_overlay_->release();touch_overlay_->set_visible(visible);touch_overlay_->set_offset(SIDE_BOTTOM,bottom_ui_&&bottom_ui_->is_visible()?(panel_index_==1?-230:-180):-12);touch_overlay_->queue_redraw();}
    void set_touch_channel(int i,double value){if(i<0||i>=8)return;auto& q=model_->runtime().panel[i];q.value=std::clamp(value,q.low,q.high);channels_[i]=q.value;if(i==active_channel_&&slider_)slider_->set_value_no_signal(q.value);recovery_dirty_=true;if(touch_overlay_)touch_overlay_->queue_redraw();}
    String life_text(std::string_view s){return String::utf8(std::string(s).c_str());}
    String inventory_text(){auto& l=model_->state().life;String line;for(int i=0;i<msl::app::item_count;++i)if(l.items[i]>0){if(!line.is_empty())line+=" • ";line+=life_text(msl::app::item_name(Item(i)))+": "+String::num_int64(l.items[i]);}return line.is_empty()?String("Inventário vazio."):line;}
    String cost_text(const msl::app::Inventory& c){String line;for(int i=0;i<msl::app::item_count;++i)if(c[i]){if(!line.is_empty())line+=" + ";line+=String::num_int64(c[i])+" "+life_text(msl::app::item_name(Item(i)));}return line;}
    void life_status(){if(!life_label_)return;auto& l=model_->state().life;life_label_->set_visible(l.enabled);if(hotbar_panel_)hotbar_panel_->set_visible(l.enabled);if(vitals_panel_)vitals_panel_->set_visible(l.enabled);if(!l.enabled)return;double values[]={l.health,l.food,l.stamina,l.oxygen};for(int i=0;i<4;++i)if(vitals_[i])vitals_[i]->set_value(values[i]);for(int i=0;i<8;++i)if(hotbar_buttons_[i]){int item=l.hotbar[i];if(item<0||item>=msl::app::item_count)continue;hotbar_buttons_[i]->set_text(String::num_int64(i+1)+" · "+life_text(msl::app::item_name(Item(item)))+" "+String::num_int64(l.items[item]));hotbar_buttons_[i]->set_pressed_no_signal(i==l.hotbar_selected);}life_label_->set_text((l.survival?String("Sobrevivência"):String("Criação"))+" • "+life_text(msl::app::biome_name(msl::app::biome_at(model_->state().terrain,l.px,l.pz)))+" • "+life_text(msl::app::technology_name(l.technology))+" • Seed "+String::num_int64(model_->state().terrain.seed)+" • XYZ "+String::num(l.px,0)+", "+String::num(l.py,0)+", "+String::num(l.pz,0)+" • Vida "+String::num(l.health,0)+"/20 | Fome "+String::num(l.food,0)+"/20 | Energia "+String::num(l.stamina,0)+"/20 | Ar "+String::num(l.oxygen,0)+"/20 | Moedas "+String::num_int64(l.items[int(Item::coin)]));}
    void life_result(const std::string& err,const String& success){message(err.empty()?success:gs(err));if(err.empty()){life_dirty_=true;recovery_dirty_=true;}life_status();}
    void new_seeded_world(const std::string& seed,bool survival,int extent){
        if(running_)toggle();String raw=package();DirAccess::make_dir_recursive_absolute("user://oficinas");String path="user://oficinas/mundo_anterior_"+raw.sha256_text()+".msl";
        if(!FileAccess::file_exists(path)&&!write_atomic(path,raw)){message("Não foi possível preservar o mundo atual.");return;}
        State next;auto& old=model_->state();next.performance=old.performance;next.cpu_profile=old.cpu_profile;next.adaptive_graphics=old.adaptive_graphics;next.touch_layout=old.touch_layout;next.touch_enabled=old.touch_enabled;next.touch_deadzone=old.touch_deadzone;next.touch_opacity=old.touch_opacity;next.touch_size=old.touch_size;
        next.terrain.seed=seed.empty()?msl::app::random_world_seed():msl::app::seed_from_text(seed);if(next.terrain.seed<0){message("Falha ao gerar semente; digite uma semente manual.");return;}
        next.terrain.generator=1;next.terrain.radius=extent;next.terrain.mode=4;next.terrain.wide=true;next.terrain.water.enabled=true;next.life.survival=survival;next.life.rules.tool_wear=survival;next.life.rules.death_cache=survival;next.life.rules.technology_progression=survival;next.life.rules.hostile_spawn=true;next.life.rules.villager_work=true;msl::app::initialize_life(next.life);next.day_cycle=true;next.destruction=survival;if(survival)msl::app::generate_mine_galleries(next.terrain);
        auto err=model_->replace(std::move(next));if(!err.empty()){message(gs(err));return;}
        undo_.clear();redo_.clear();has_before_=false;life_selected_=0;drill_progress_.clear();recovery_dirty_=life_dirty_=true;rebuild();show_panel(7);recovery_write();message("Novo mundo • semente "+String::num_int64(model_->state().terrain.seed));
    }
    void mode_world(bool survival){if(model_->state().life.initialized&&model_->state().life.survival!=survival){message("Use Novo mundo para mudar de modo sem misturar inventários.");return;}if(running_)toggle();leave_explorer();if(survival&&!model_->state().life.initialized){if(!write_atomic("user://criacao_antes_sobrevivencia.msl",package())){message("Não foi possível preservar a oficina atual.");return;}remove_visuals();model_->clear();}auto& s=model_->runtime();bool fresh=!s.life.initialized;msl::app::initialize_life(s.life);s.life.survival=survival;s.terrain.mode=4;s.terrain.wide=true;if(survival&&fresh)msl::app::generate_mine_galleries(s.terrain);s.day_cycle=true;s.terrain.water.enabled=true;if(survival){s.destruction=true;s.mining_drop=false;}camera_->set_far(600);life_selected_=0;selected_=origin_=0;placing_=linking_=false;terrain_tool_=0;hide_ghost();clear_part_batches();undo_.clear();redo_.clear();has_before_=false;recovery_dirty_=true;life_dirty_=true;rebuild_terrain();focus_=Vector3(s.life.px,s.life.py,s.life.pz);toggle_explorer();show_panel(7);life_status();message(survival?"Sobrevivência: colete madeira e pedra, fabrique ferramentas.":"Criação: recursos livres, sem dano.");}
    void open_rules(){auto& l=model_->state().life;Dictionary row;std::vector<std::pair<const char*,const char*>> fields;for(auto [name,member]:msl::app::rule_fields){row[name]=l.rules.*member;fields.push_back({name,name});}row["difficulty"]=l.rules.difficulty;fields.push_back({"difficulty","Dificuldade 0–3"});show_form("Gamerules • true / false",row,fields,5);}
    void life_interact(bool harvest){auto& l=model_->runtime().life;if(!l.enabled||!explorer_){message("Entre no mundo vivo.");return;}auto it=l.entities.find(life_selected_);if(it==l.entities.end()||it->second.removed||!msl::app::nearby(l,it->second)){double best=5;life_selected_=0;for(auto& [id,e]:l.entities)if(!e.removed){double dist=std::hypot(e.x-l.px,e.z-l.pz);if(dist<best){best=dist;life_selected_=id;}}}if(!life_selected_){message("Nenhuma entidade ao alcance.");return;}auto& e=l.entities.at(life_selected_);if(std::abs(l.py-msl::app::surface_height(model_->state().terrain,e.x,e.z)-1)>4){message("Entidade fora do alcance vertical.");return;}if(!harvest){if(e.kind==EntityKind::death_cache){message("Mochila perdida • use Coletar para recuperar.");return;}if(e.kind==EntityKind::market||e.kind==EntityKind::villager){int chosen=item_select_->get_selected();if(chosen<0||chosen>=msl::app::item_count){message("Escolha a mercadoria.");return;}Item item=Item(chosen);int price=msl::app::trade_price(l,e,item,true);int stock=e.merchant_initialized?e.stored[int(item)]:std::min(12,e.stock);message(life_text(msl::app::profession_name(e))+" • "+life_text(msl::app::item_name(item))+" • Estoque "+String::num_int64(stock)+" • Compra "+String::num_int64(price)+" moedas • Venda "+String::num_int64(msl::app::trade_price(l,e,item,false)));return;}if(e.kind==EntityKind::chest){String info="Baú: ";int total=0;for(int i=0;i<msl::app::item_count;++i)if(e.stored[i]){total+=e.stored[i];info+=life_text(msl::app::item_name(Item(i)))+" "+String::num_int64(e.stored[i])+" | ";}message(info+String::num_int64(total)+"/256");return;}if(e.kind==EntityKind::house){l.spawn_x=e.x;double extent=msl::app::world_radius(model_->state().terrain);l.spawn_z=std::clamp(e.z+2.4,1.-extent,extent-1.);explore_spawn_=Vector3(l.spawn_x,msl::app::surface_height(model_->state().terrain,l.spawn_x,l.spawn_z)+1.1,l.spawn_z);recovery_dirty_=true;message("Ponto de retorno definido junto à casa.");return;}message(life_text(msl::app::entity_name(e.kind))+" • "+(e.kind==EntityKind::crop?String::num(e.growth*100,0)+"%":e.kind==EntityKind::market||e.kind==EntityKind::villager?String("Use Comprar / Vender"):String("Use Coletar")));return;}life_result(msl::app::interact(l,life_selected_,true),"Coletado / ação aplicada.");}
    void life_pick(Vector2 point){auto& l=model_->runtime().life;auto from=camera_->project_ray_origin(point),dir=camera_->project_ray_normal(point);double best=1.5;int selected=0;for(auto& [id,e]:l.entities)if(!e.removed&&msl::app::nearby(l,e,6)){auto p=Vector3(e.x,msl::app::surface_height(model_->state().terrain,e.x,e.z)+.8,e.z);auto delta=p-from;double t=delta.dot(dir);if(t<0||t>8)continue;double distance=(delta-dir*t).length();if(distance<best){best=distance;selected=id;}}life_selected_=selected;if(selected)life_interact(false);else message("Aproxime-se de um recurso ou morador.");}
    void show_panel(int index){if(index<0||index>=int(panels_.size()))return;panel_index_=index;for(size_t i=0;i<panels_.size();++i){panels_[i]->set_visible(int(i)==index);tabs_[i]->set_pressed_no_signal(int(i)==index);}if(index!=4){terrain_tool_=0;pending_tap_=false;}update_touch_overlay();}
    void ui(){
        make_theme();auto* canvas=memnew(CanvasLayer);add_child(canvas);touch_overlay_=memnew(MSLTouchOverlay);canvas->add_child(touch_overlay_);touch_overlay_->set_theme(ui_theme_);touch_overlay_->set_anchors_and_offsets_preset(Control::PRESET_FULL_RECT);touch_overlay_->set_offset(SIDE_TOP,80);touch_overlay_->set_offset(SIDE_BOTTOM,-184);touch_overlay_->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);touch_overlay_->state=&model_->runtime();touch_overlay_->send=[this](int i,double v){if(explorer_){auto& q=explore_controls_.panel[i];q.value=std::clamp(v,q.low,q.high);if(i==4&&v>.5)jump_requested_=true;if(i==5)flash_on_=v>.5;if(i==6)explore_sprint_=v>.5;if(i==7&&v>.5&&!model_->state().life.survival){explorer_->set_position(explore_spawn_);explorer_->set_velocity(Vector3());}}else set_touch_channel(i,v);};touch_overlay_->changed=[this](){recovery_dirty_=true;};touch_overlay_->hide();
        auto* top_panel=memnew(PanelContainer);canvas->add_child(top_panel);top_panel->set_theme(ui_theme_);top_panel->set_anchors_and_offsets_preset(Control::PRESET_TOP_WIDE);top_panel->set_offset(SIDE_LEFT,12);top_panel->set_offset(SIDE_RIGHT,-12);top_panel->set_offset(SIDE_TOP,8);
        auto* top=memnew(VBoxContainer);top_panel->add_child(top);auto* header=scroll_row(top);
        auto* brand=memnew(Label);brand->set_text("MechanicalSandbox");brand->add_theme_font_size_override("font_size",19);header->add_child(brand);
        play_=button(header,"Simular",4);play_->add_theme_stylebox_override("normal",style(Color(.35,.27,.61),16));button(header,"Reset",5);button(header,"Desfazer",42);button(header,"Refazer",43);button(header,"Zoom +",14);button(header,"Zoom −",15);button(header,"Tela limpa",94);
        auto* bottom_panel=memnew(PanelContainer);canvas->add_child(bottom_panel);bottom_panel->set_theme(ui_theme_);bottom_panel->set_anchors_and_offsets_preset(Control::PRESET_BOTTOM_WIDE);bottom_panel->set_offset(SIDE_LEFT,12);bottom_panel->set_offset(SIDE_RIGHT,-12);bottom_panel->set_offset(SIDE_BOTTOM,-8);bottom_panel->set_v_grow_direction(Control::GROW_DIRECTION_BEGIN);
        auto* bottom=memnew(VBoxContainer);bottom_panel->add_child(bottom);bottom_ui_=bottom_panel;
        status_=memnew(Label);status_->set_text("Toque para selecionar ou use o catálogo.");status_->set_text_overrun_behavior(TextServer::OVERRUN_TRIM_ELLIPSIS);bottom->add_child(status_);
        inspection_=memnew(Label);inspection_->set_text_overrun_behavior(TextServer::OVERRUN_TRIM_ELLIPSIS);bottom->add_child(inspection_);life_label_=memnew(Label);life_label_->set_text_overrun_behavior(TextServer::OVERRUN_TRIM_ELLIPSIS);bottom->add_child(life_label_);life_label_->hide();vitals_panel_=memnew(HBoxContainer);bottom->add_child(vitals_panel_);const char* names[]={"Vida","Fome","Energia","Ar"};Color colors[]={Color(.72,.24,.27),Color(.79,.53,.20),Color(.34,.67,.40),Color(.25,.52,.80)};for(int i=0;i<4;++i){auto* label=memnew(Label);label->set_text(names[i]);vitals_panel_->add_child(label);auto* bar=memnew(ProgressBar);bar->set_max(20);bar->set_show_percentage(false);bar->set_custom_minimum_size(Vector2(32,12));bar->set_h_size_flags(Control::SIZE_EXPAND_FILL);bar->add_theme_stylebox_override("fill",style(colors[i],4,0));vitals_panel_->add_child(bar);vitals_[i]=bar;}vitals_panel_->hide();auto* hot=scroll_row(bottom);hotbar_panel_=Object::cast_to<Control>(hot->get_parent());for(int i=0;i<8;++i){hotbar_buttons_[i]=button(hot,String::num_int64(i+1),145+i);hotbar_buttons_[i]->set_toggle_mode(true);}hotbar_panel_->hide();diagnostics_label_=memnew(Label);diagnostics_label_->set_text_overrun_behavior(TextServer::OVERRUN_TRIM_ELLIPSIS);bottom->add_child(diagnostics_label_);diagnostics_label_->hide();
        auto* nav=scroll_row(bottom);const char* labels[]={"Peças","Editar","Conexões","Controles","Ambiente","Arquivos","Ajustes","Mundo"};
        for(int i=0;i<8;++i){auto* tab=button(nav,labels[i],i==7?113:100+i);tab->set_toggle_mode(true);tabs_.push_back(tab);auto* panel=memnew(VBoxContainer);bottom->add_child(panel);panels_.push_back(panel);}
        auto* r=scroll_row(panels_[0]);
        category_=memnew(OptionButton);for(auto* name:{"Todas","Estruturas","Mecânica","Fluidos","Eletricidade","Automação","Instrumentação"})category_->add_item(name);r->add_child(category_);category_->connect("item_selected",Callable(this,"filter_category"));
        search_=memnew(LineEdit);search_->set_placeholder("Buscar peça");search_->set_custom_minimum_size(Vector2(145,44));r->add_child(search_);search_->connect("text_changed",Callable(this,"filter_catalog"));
        catalog_=memnew(OptionButton);catalog_->set_custom_minimum_size(Vector2(180,44));r->add_child(catalog_);catalog_->connect("item_selected",Callable(this,"catalog_changed"));filter_catalog("");
        button(r,"Adicionar",1);button(r,"Confirmar",77);button(r,"Cancelar",78);button(r,"Selecionar",2);
        auto* edit=scroll_row(panels_[1]);button(edit,"Selecionar",2);button(edit,"Multisseleção",51);button(edit,"Grupo",44);button(edit,"Duplicar",45);button(edit,"Propriedades",46);button(edit,"Avançado",95);button(edit,"Fixar",11);button(edit,"Ligar",12);button(edit,"Bloquear",89);button(edit,"Excluir",13);
        auto* transform=scroll_row(panels_[1]);button(transform,"X",79);button(transform,"Y",80);button(transform,"Z",81);button(transform,"Mover",82);button(transform,"Girar",83);button(transform,"Escala",84);button(transform,"−",85);button(transform,"+",86);button(transform,"Numérico",87);button(transform,"Padrão",88);button(transform,"Alinhar",90);button(transform,"Encaixe",91);button(transform,"Superfícies",92);
        auto* conn=scroll_row(panels_[2]);links_=memnew(OptionButton);links_->set_custom_minimum_size(Vector2(155,44));conn->add_child(links_);for(auto* s:link_labels_)links_->add_item(s);button(conn,"Conectar",3);link_list_=memnew(OptionButton);link_list_->set_custom_minimum_size(Vector2(180,44));conn->add_child(link_list_);button(conn,"Propriedades",72);button(conn,"Remover",93);
        auto* controls=scroll_row(panels_[3]);channel_select_=memnew(OptionButton);controls->add_child(channel_select_);for(int i=0;i<8;++i)channel_select_->add_item(String("Canal ")+String::num_int64(i+1));channel_select_->connect("item_selected",Callable(this,"select_channel"));
        slider_=memnew(HSlider);slider_->set_min(-1);slider_->set_max(1);slider_->set_step(.01);slider_->set_custom_minimum_size(Vector2(170,44));controls->add_child(slider_);slider_->connect("value_changed",Callable(this,"channel"));slider_->connect("drag_ended",Callable(this,"channel_release"));button(controls,"Toque",96);button(controls,"Editar HUD",97);button(controls,"HUD −",98);button(controls,"HUD +",99);button(controls,"Configurar canal",75);button(controls,"Atribuir canal",22);button(controls,"RPM −",20);button(controls,"RPM +",21);button(controls,"Modo / fluido",23);button(controls,"Controle −",24);button(controls,"Controle +",25);
        program_=memnew(LineEdit);program_->set_placeholder("Programa RPN");program_->set_custom_minimum_size(Vector2(220,44));controls->add_child(program_);program_->connect("text_submitted",Callable(this,"set_program"));program_->hide();
        terrain_controls_=panels_[4];auto* terrain_row=scroll_row(terrain_controls_);terrain_select_=memnew(OptionButton);terrain_row->add_child(terrain_select_);for(auto* name:{"Oficina plana","Obstáculos","Rampa","Baixa aderência","Vale aberto"})terrain_select_->add_item(name);terrain_select_->connect("item_selected",Callable(this,"select_terrain"));button(terrain_row,"Escavar",27);button(terrain_row,"Elevar",28);button(terrain_row,"Minerar",29);button(terrain_row,"Orbitar / mover",30);button(terrain_row,"Vale amplo",55);button(terrain_row,"Clima",56);button(terrain_row,"Dia/noite",57);button(terrain_row,"Água",35);button(terrain_row,"Subsolo",36);button(terrain_row,"Chuva",37);button(terrain_row,"Captação",108);button(terrain_row,"Balanço hídrico",109);button(terrain_row,"Adicionar água",38);button(terrain_row,"Geologia",63);button(terrain_row,"Fragmentos",64);
        auto* files=scroll_row(panels_[5]);example_select_=memnew(OptionButton);for(auto name:msl::app::example_names())example_select_->add_item(life_text(name));files->add_child(example_select_);button(files,"Carregar exemplo",16);button(files,"Limpar",17);button(files,"Salvar",18);button(files,"Abrir",19);button(files,"Salvar como",39);button(files,"Biblioteca",40);button(files,"Salvar montagem",52);button(files,"Inserir montagem",53);button(files,"Recuperar",54);button(files,"Importar cópia",70);button(files,"Exportar cópia",71);
        auto* settings=scroll_row(panels_[6]);button(settings,"Estilo HUD",107);button(settings,"Grade",73);button(settings,"Fluxos",129);button(settings,"Conexões",74);button(settings,"Destruição",58);button(settings,"CPU",59);button(settings,"Gráficos",60);button(settings,"Adaptativo",61);button(settings,"Diagnóstico",62);button(settings,"Oclusão",126);button(settings,"Lotes gráficos",127);button(settings,"Recalcular luz",130);button(settings,"Gerar galerias da mina",137);button(settings,"Teste 60 min",110);button(settings,"Exportar CSV",111);button(settings,"Clima avançado",112);button(settings,"Fluido conservativo",76);button(settings,"Câmera",41);button(settings,"Explorar",65);button(settings,"Lanterna",66);button(settings,"Pular",67);button(settings,"Caminhar",68);button(settings,"Parar",69);
        auto* life_row=scroll_row(panels_[7]);button(life_row,"Criação",114);button(life_row,"Sobrevivência",115);button(life_row,"Inventário",116);button(life_row,"Coletar / atacar",117);button(life_row,"Interagir",118);button(life_row,"Plantar",119);button(life_row,"Gamerules",120);button(life_row,"Tutorial",125);button(life_row,"Explorar",65);
        auto* life_craft=scroll_row(panels_[7]);recipe_select_=memnew(OptionButton);for(auto& rec:msl::app::recipes())recipe_select_->add_item(life_text(rec.name));life_craft->add_child(recipe_select_);button(life_craft,"Fabricar",121);item_select_=memnew(OptionButton);for(int i=0;i<msl::app::item_count;++i)item_select_->add_item(life_text(msl::app::item_name(Item(i))));life_craft->add_child(item_select_);button(life_craft,"Comer",122);button(life_craft,"Comprar",123);button(life_craft,"Vender",124);button(life_craft,"Alimentar animal",128);auto* life_build=scroll_row(panels_[7]);button(life_build,"Construir casa",131);button(life_build,"Construir baú",132);button(life_build,"Depositar",133);button(life_build,"Retirar",134);button(life_build,"Domesticar lobo",135);button(life_build,"Abastecer tanque (carvão)",136);button(life_build,"Novo mundo / semente",138);button(life_build,"Estoque da máquina",139);button(life_build,"Transferir itens",140);button(life_build,"Configurar produção",141);button(life_build,"Coletar produto animal",142);button(life_build,"Equipar / desequipar",143);button(life_build,"Vincular item à hotbar",144);button(life_build,"Tecnologias",153);button(life_build,"Pesquisar próxima era",154);button(life_build,"Estatísticas",155);
        library_=memnew(FileDialog);canvas->add_child(library_);library_->set_access(FileDialog::ACCESS_USERDATA);library_->add_filter("*.msl","Oficinas MechanicalSandbox");library_->connect("file_selected",Callable(this,"library_selected"));
        preview_library_=memnew(ConfirmationDialog);canvas->add_child(preview_library_);preview_library_->set_title("Biblioteca de oficinas");auto* lib=memnew(VBoxContainer);lib->set_custom_minimum_size(Vector2(440,330));preview_library_->add_child(lib);library_search_=memnew(LineEdit);library_search_->set_placeholder("Buscar oficina ou montagem");lib->add_child(library_search_);library_list_=memnew(OptionButton);lib->add_child(library_list_);library_details_=memnew(Label);lib->add_child(library_details_);library_preview_=memnew(MSLLibraryPreview);library_preview_->set_custom_minimum_size(Vector2(400,210));library_preview_->set_v_size_flags(Control::SIZE_EXPAND_FILL);lib->add_child(library_preview_);library_search_->connect("text_changed",Callable(this,"filter_library"));library_list_->connect("item_selected",Callable(this,"preview_selected"));preview_library_->connect("confirmed",Callable(this,"open_preview_selected"));
        property_dialog_=memnew(ConfirmationDialog);canvas->add_child(property_dialog_);property_dialog_->set_title("Propriedades avançadas");property_text_=memnew(TextEdit);property_text_->set_custom_minimum_size(Vector2(440,300));property_dialog_->add_child(property_text_);property_dialog_->connect("confirmed",Callable(this,"apply_properties"));
        form_dialog_=memnew(ConfirmationDialog);canvas->add_child(form_dialog_);auto* scroll=memnew(ScrollContainer);scroll->set_custom_minimum_size(Vector2(410,260));scroll->set_horizontal_scroll_mode(ScrollContainer::SCROLL_MODE_DISABLED);form_dialog_->add_child(scroll);form_rows_=memnew(VBoxContainer);form_rows_->set_h_size_flags(Control::SIZE_EXPAND_FILL);scroll->add_child(form_rows_);form_dialog_->connect("confirmed",Callable(this,"apply_form"));show_panel(0);
    }
    void open_preview_library(){if(running_)return;DirAccess::make_dir_recursive_absolute("user://oficinas");library_search_->set_text("");filter_library("");preview_library_->popup_centered_ratio(.86);}
    void filter_library(const String& search){library_list_->clear();library_paths_.clear();library_path_=library_kind_=String();library_preview_->clear();library_details_->set_text("Nenhuma oficina encontrada.");auto dir=DirAccess::open("user://oficinas");if(dir.is_null())return;auto files=dir->get_files();for(int i=0;i<files.size()&&library_paths_.size()<200;++i){String name=files[i];if(!name.to_lower().ends_with(".msl")||(!search.is_empty()&&!name.to_lower().contains(search.to_lower())))continue;library_paths_.push_back("user://oficinas/"+name);library_list_->add_item(name);}if(!library_paths_.empty()){library_list_->select(0);preview_selected(0);}}
    void preview_selected(int index){library_path_=library_kind_=String();library_preview_->clear();if(index<0||index>=int(library_paths_.size()))return;String path=library_paths_[index];auto file=FileAccess::open(path,FileAccess::READ);if(file.is_null()||file->get_length()>67108864){library_details_->set_text("Arquivo inacessível ou acima de 64 MiB.");return;}String raw=file->get_as_text();Variant parsed=MSLSaveCodec::parse(raw);if(parsed.get_type()!=Variant::DICTIONARY){library_details_->set_text("Arquivo inválido.");return;}Dictionary env=parsed;String kind=env.get("kind","");if(kind!="world"&&kind!="assembly"){library_details_->set_text("Formato inválido.");return;}if(kind=="assembly")env["kind"]="world";State state;auto error=decode(JSON::stringify(env),state);if(!error.is_empty()){library_details_->set_text(error);return;}library_path_=path;library_kind_=kind;library_details_->set_text((kind=="assembly"?String("Montagem"):String("Oficina"))+" • "+String::num_int64(state.parts.size())+" peças • "+String::num_int64(state.links.size())+" conexões");library_preview_->set_state(std::move(state));}
    void open_preview_selected(){if(library_path_.is_empty()){message("Selecione um arquivo válido.");return;}if(library_kind_=="assembly")load_assembly(library_path_);else load(library_path_);}
    void filter_category(int){filter_catalog(search_?search_->get_text():String());}
    void catalog_changed(int){hide_ghost();}
    void filter_catalog(const String& query){
        if(!catalog_)return;hide_ghost();catalog_->clear();catalog_indices_.clear();auto& all=msl::app::catalog();auto needle=query.to_lower();int category=category_?category_->get_selected():0;
        for(size_t i=0;i<all.size();++i){auto name=String(all[i].name);static constexpr const char* categories[]={"","Estruturas","Mecânica","Fluidos","Eletricidade","Automação","Instrumentação"};if(category>0&&category<7&&msl::app::part_category(all[i].kind)!=categories[category])continue;if(!needle.is_empty()&&!name.to_lower().contains(needle)&&!String(all[i].kind).contains(needle))continue;catalog_indices_.push_back(int(i));catalog_->add_item(name);}
        if(!catalog_indices_.empty())catalog_->select(0);
    }
    void refresh_link_list(){if(!link_list_)return;link_list_->clear();link_indices_.clear();auto& links=model_->state().links;for(size_t i=0;i<links.size();++i){auto& l=links[i];if(l.a!=selected_&&l.b!=selected_)continue;int other=l.a==selected_?l.b:l.a;auto* p=model_->find(other);int index=0;while(index<int(sizeof(kinds_)/sizeof(kinds_[0]))&&l.kind!=kinds_[index])++index;String label=index<int(sizeof(kinds_)/sizeof(kinds_[0]))?String(link_labels_[index]):gs(l.kind);link_list_->add_item(label+" → "+(p?String(msl::app::spec(p->kind)->name):String("?"))+" #"+String::num_int64(other));link_indices_.push_back(int(i));}if(!link_indices_.empty())link_list_->select(0);}
    void show_form(const String& title,const Dictionary& data,const std::vector<std::pair<const char*,const char*>>& fields,int mode){form_data_=data.duplicate(true);form_mode_=mode;form_fields_.clear();while(form_rows_->get_child_count()){auto* child=form_rows_->get_child(0);form_rows_->remove_child(child);child->queue_free();}for(auto [key,name]:fields){if(!data.has(key))continue;auto* row=memnew(HBoxContainer);form_rows_->add_child(row);auto* label=memnew(Label);label->set_text(name);label->set_custom_minimum_size(Vector2(160,44));row->add_child(label);auto* input=memnew(LineEdit);input->set_custom_minimum_size(Vector2(190,44));input->set_h_size_flags(Control::SIZE_EXPAND_FILL);Variant value=data[key];input->set_text(value.get_type()==Variant::STRING?String(value):JSON::stringify(value));row->add_child(input);form_fields_.push_back({String(key),input});}form_dialog_->set_title(title);form_dialog_->popup_centered_ratio(.86);}
    void apply_form(){Dictionary row=form_data_.duplicate(true);for(auto& [key,input]:form_fields_){Variant previous=row[key];String text=input->get_text();if(previous.get_type()==Variant::STRING)row[key]=text;else{Variant parsed=MSLSaveCodec::parse(text);if(parsed.get_type()==Variant::NIL){message("Valor inválido: "+key);return;}row[key]=parsed;}}if(form_mode_==9){Variant slot=row["slot"],item=row["item"];if(!integer(slot)||!integer(item)||int(slot)<1||int(slot)>8||int(item)<0||int(item)>=msl::app::item_count){message("Atalho inválido.");return;}auto& l=model_->runtime().life;l.hotbar[int(slot)-1]=int(item);l.hotbar_selected=int(slot)-1;life_result({},"Atalho configurado.");return;}if(form_mode_==7||form_mode_==8){auto* p=model_->find(selected_);if(!p){message("Selecione uma máquina.");return;}if(form_mode_==7){Variant amount=row["amount"],item=row["item"],deposit=row["deposit"];if(!integer(amount)||!integer(item)||deposit.get_type()!=Variant::BOOL){message("Transferência inválida.");return;}life_result(model_->machine_transfer(selected_,Item(int(item)),int(amount),bool(deposit)),"Transferência concluída.");}else{Variant recipe=row["recipe"],filter=row["filter"];if(!integer(recipe)||!integer(filter)){message("Configuração inválida.");return;}life_result(model_->configure_machine(selected_,int(recipe),int(filter)),"Configuração aplicada.");}inspect();return;}if(form_mode_==6){Variant survival=row["survival"],confirmed=row["confirm"];if(survival.get_type()!=Variant::BOOL||confirmed.get_type()!=Variant::BOOL||!bool(confirmed)){message("Confirme a criação do novo mundo.");return;}Variant width=row["width"];if(!integer(width)||(int(width)!=384&&int(width)!=768&&int(width)!=1536)){message("Largura disponível: 384, 768 ou 1536 m.");return;}new_seeded_world(str(String(row["seed"])),bool(survival),int(width)/2);return;}if(form_mode_==5){auto rules=model_->state().life.rules;for(auto [name,member]:msl::app::rule_fields){Variant val=row[name];if(val.get_type()!=Variant::BOOL){message("Regra inválida.");return;}rules.*member=bool(val);}Variant diff=row["difficulty"];if(!integer(diff)||int(diff)<0||int(diff)>3){message("Dificuldade inválida.");return;}rules.difficulty=int(diff);model_->runtime().life.rules=rules;recovery_dirty_=true;message("Gamerules aplicadas.");return;}if(form_mode_==4){auto next=model_->state();if(!number(row["hour"])||!number(row["day_minutes"])||!number(row["rainfall"])||!vector(row["wind"],next.wind)){message("Clima inválido.");return;}next.hour=double(row["hour"]);next.day_minutes=double(row["day_minutes"]);next.terrain.water.rainfall_mm_min=double(row["rainfall"]);auto err=Model::validate(next);if(!err.empty()){message(gs(err));return;}checkpoint();model_->replace(std::move(next));message("Clima atualizado.");return;}if(form_mode_==3){auto next=model_->state();for(auto pair:std::initializer_list<std::pair<const char*,double*>>{{"touch_deadzone",&next.touch_deadzone},{"touch_opacity",&next.touch_opacity},{"touch_size",&next.touch_size}}){Variant value=row[pair.first];if(!number(value)){message("Valor inválido.");return;}*pair.second=double(value);}auto err=Model::validate(next);if(!err.empty()){message(gs(err));return;}checkpoint();model_->replace(std::move(next));update_touch_overlay();return;}property_text_->set_text(JSON::stringify(row));apply_properties();}
    std::vector<int> selection()const{return group_.empty()?(selected_?std::vector<int>{selected_}:std::vector<int>{}):group_;}
    bool locked_selection()const{for(int id:selection()){auto* p=model_->find(id);if(p&&p->edit_locked)return true;}return false;}
    size_t state_bytes(const State& s)const{size_t n=sizeof(State)+s.parts.size()*sizeof(Part)+s.links.size()*sizeof(msl::app::Link)+s.life.entities.size()*128+s.terrain.edits.size()*64+s.terrain.water.surface.size()*64+s.extra_json.size();for(auto& p:s.parts)n+=p.extra_json.size()+p.name.size()+p.program.size();for(auto& l:s.links)n+=l.extra_json.size();return n;}
    void trim_history(std::vector<State>& rows){size_t budget=OS::get_singleton()->has_feature("mobile")?24u*1024*1024:96u*1024*1024;size_t bytes=0;for(auto& s:rows)bytes+=state_bytes(s);while(rows.size()>1&&(rows.size()>30||bytes>budget)){bytes-=state_bytes(rows.front());rows.erase(rows.begin());}if(bytes>budget)rows.clear();}
    void remember(State previous){clear_part_batches();clear_joints();if(model_->state().life.survival){recovery_dirty_=true;simulation_dirty_=true;has_before_=false;return;}if(undo_.size()>=30)undo_.erase(undo_.begin());undo_.push_back(std::move(previous));trim_history(undo_);redo_.clear();recovery_dirty_=true;simulation_dirty_=true;has_before_=false;}
    void checkpoint(){clear_part_batches();if(running_)return;clear_joints();if(model_->state().life.survival){recovery_dirty_=true;simulation_dirty_=true;has_before_=false;return;}if(undo_.size()>=30)undo_.erase(undo_.begin());undo_.push_back(model_->state());trim_history(undo_);redo_.clear();recovery_dirty_=true;simulation_dirty_=true;has_before_=false;}
    void history(bool redo){
        if(running_)return;auto& from=redo?redo_:undo_;auto& to=redo?undo_:redo_;if(from.empty()){message("Sem histórico.");return;}
        to.push_back(model_->state());trim_history(to);auto next=std::move(from.back());from.pop_back();auto err=model_->replace(std::move(next));if(!err.empty()){message(gs(err));return;}has_before_=false;recovery_dirty_=true;group_.clear();rebuild();message(redo?"Ação refeita.":"Ação desfeita.");
    }
    void select_group(std::vector<int> ids){
        group_=std::move(ids);if(group_.empty()){select(0);return;}select(group_.front());
    }
    void open_properties(bool advanced=false){inventory_dialog_=false;property_text_->set_editable(true);
        editing_transform_=editing_pattern_=false;editing_channel_=false;editing_link_=false;property_dialog_->set_title("Propriedades avançadas (JSON)");if(!selected_)return;Array parts=encode_state()["parts"];for(int i=0;i<parts.size();++i){Dictionary row=parts[i];if(int(row["id"])==selected_){property_text_->set_text(JSON::stringify(row,"  "));if(advanced){property_dialog_->popup_centered_ratio(.85);return;}std::vector<std::pair<const char*,const char*>> fields={{"name","Nome"},{"p","Posição XYZ (m)"},{"r","Rotação (rad)"},{"scale","Escala"},{"dimensions","Dimensões XYZ"},{"mass","Massa (kg)"},{"finish_color","Cor (#RRGGBB)"},{"friction","Atrito"},{"bounce","Elasticidade"},{"roughness","Rugosidade"},{"metallic","Metálico"},{"anchored","Fixada (true/false)"},{"enabled","Ligada (true/false)"},{"channel","Canal"}};auto* p=model_->find(selected_);if(p->kind=="custom_block")fields.push_back({"bore","Abertura relativa (0–0,85)"});if(p->kind=="steering_controller")fields.insert(fields.end(),{{"wheelbase","Entre-eixos (m)"},{"track_width","Bitola (m)"},{"steer_angle","Ângulo máximo (°)"},{"steer_left","Lado esquerdo (true/false)"}});if(p->kind=="traction_tire")fields.push_back({"tire_grip","Aderência lateral"});if(p->kind=="fuel_tank")fields.insert(fields.end(),{{"fuel_energy","Energia de combustível (J)"},{"fuel_capacity","Capacidade de combustível (J)"}});if(p->kind=="combustion_engine")fields.push_back({"thermal_efficiency","Eficiência térmica"});if(p->kind=="variable_propeller")fields.push_back({"rotor_pitch","Passo relativo da hélice"});auto cat=msl::app::part_category(p->kind);if(cat=="Mecânica"){fields.insert(fields.end(),{{"rpm","RPM"},{"motor_torque","Torque"},{"gear_ratio","Relação"},{"efficiency","Eficiência"},{"teeth","Dentes"},{"tooth_pitch","Passo"},{"gear_thickness","Espessura"},{"tooth_depth","Profundidade do dente"},{"helix_angle","Ângulo helicoidal (°)"},{"stepper_steps","Passos por volta"},{"ratio_min","Relação mínima"},{"ratio_max","Relação máxima"}});}else if(cat=="Fluidos"){fields.insert(fields.end(),{{"pressure_limit","Pressão (kPa)"},{"flow_limit","Vazão"},{"fluid_volume","Volume"},{"fluid_capacity","Capacidade"},{"stroke","Curso"},{"piston_area","Área do pistão"}});}else if(cat=="Eletricidade"){fields.insert(fields.end(),{{"voltage","Tensão (V)"},{"resistance","Resistência"},{"capacity","Capacidade (J)"},{"charge","Carga (J)"},{"current_limit","Limite de corrente"},{"inductance","Indutância (H)"}});}else if(cat=="Automação"){fields.insert(fields.end(),{{"control_value","Valor"},{"threshold","Limiar"},{"gain","Ganho"},{"period","Período"},{"program","Programa"},{"pid_ki","PID Ki"},{"pid_kd","PID Kd"}});}show_form("Propriedades • "+String(msl::app::spec(p->kind)->name),row,fields,0);return;}}
    }
    void open_link_properties(){if(link_indices_.empty()||!link_list_)return;int index=link_list_->get_selected();if(index<0||index>=int(link_indices_.size()))return;Array links=encode_state()["links"];int i=link_indices_[index];if(i<0||i>=links.size())return;Dictionary row=links[i];editing_transform_=editing_pattern_=false;editing_channel_=false;editing_link_=true;property_link_index_=i;inventory_dialog_=false;property_text_->set_editable(true);property_dialog_->set_title("Propriedades da conexão");property_text_->set_text(JSON::stringify(row,"  "));show_form("Propriedades da conexão",row,{{"length","Comprimento"},{"joint","Configuração da junta (JSON)"},{"rope","Corda (JSON)"},{"cable","Cabo (JSON)"},{"segmented","Segmentado (true/false)"}},1);}
    String envelope(const Dictionary& data,const String& kind="world"){String payload=JSON::stringify(data,"",true,true);Dictionary e;e["format"]="MechanicalSandbox-Livre";e["schema"]=1;e["kind"]=kind;e["payload"]=payload;e["sha256"]=payload.sha256_text();return JSON::stringify(e);}
    void apply_properties(){if(inventory_dialog_){inventory_dialog_=false;property_text_->set_editable(true);return;}if(model_->state().life.survival&&!editing_channel_&&!editing_link_){message("Propriedades livres apenas em criação.");return;}
        if(running_||(!selected_&&!editing_channel_))return;Variant parsed=MSLSaveCodec::parse(property_text_->get_text());if(parsed.get_type()!=Variant::DICTIONARY){message("JSON inválido.");return;}
        Dictionary row=parsed;if(editing_transform_||editing_pattern_){apply_transform(row);return;}if(!editing_channel_&&locked_selection()){message("Desbloqueie a seleção antes de editar.");return;}if(editing_channel_){auto next=model_->state();if(!MSLSaveCodec::read_channel(row,next.panel[active_channel_])){message("Canal inválido.");return;}auto err=Model::validate(next);if(!err.empty()){message(gs(err));return;}checkpoint();model_->replace(std::move(next));sync_channels();message("Canal atualizado.");return;}if(editing_link_){Dictionary world=encode_state();Array links=world["links"];if(property_link_index_<0||property_link_index_>=links.size()){message("Conexão inválida.");return;}Dictionary old=links[property_link_index_];auto* pa=model_->find(int(old["a"]));auto* pb=model_->find(int(old["b"]));if((pa&&pa->edit_locked)||(pb&&pb->edit_locked)){message("Conexão bloqueada.");return;}if(!integer(row.get("a",Variant()))||!integer(row.get("b",Variant()))||int(row["a"])!=int(old["a"])||int(row["b"])!=int(old["b"])||String(row.get("kind",""))!=String(old["kind"])){message("Não altere origem, destino ou tipo da conexão.");return;}links[property_link_index_]=row;world["links"]=links;State next;auto err=decode(envelope(world),next);if(!err.is_empty()){message(err);return;}int selected=selected_;checkpoint();model_->replace(std::move(next));rebuild();select(selected);message("Conexão atualizada.");return;}Variant id=row.get("id",Variant());if(!integer(id)||int(id)!=selected_){message("Não altere o ID da peça.");return;}
        Dictionary world=encode_state();Array parts=world["parts"];for(int i=0;i<parts.size();++i){Dictionary old=parts[i];if(int(old["id"])==selected_){parts[i]=row;break;}}
        world["parts"]=parts;State next;auto err=decode(envelope(world),next);if(!err.is_empty()){message(err);return;}int id_selected=selected_;checkpoint();model_->replace(std::move(next));rebuild();select(id_selected);message("Propriedades atualizadas.");
    }
    void floor_scene(){
        auto* body=memnew(StaticBody3D);terrain_root_->add_child(body);body->set_collision_layer(2);body->set_position(Vector3(0,-.25,0));
        auto* col=memnew(CollisionShape3D);Ref<BoxShape3D> shape;shape.instantiate();shape->set_size(Vector3(100,.5,100));col->set_shape(shape);body->add_child(col);
        auto* mesh=memnew(MeshInstance3D);Ref<BoxMesh> box;box.instantiate();box->set_size(Vector3(100,.5,100));mesh->set_mesh(box);
        Ref<StandardMaterial3D> mat;mat.instantiate();mat->set_albedo(Color(.22,.27,.31));mesh->set_material_override(mat);body->add_child(mesh);
        auto* grid=memnew(MeshInstance3D);Ref<ImmediateMesh> im;im.instantiate();Ref<StandardMaterial3D> gm;gm.instantiate();gm->set_shading_mode(BaseMaterial3D::SHADING_MODE_UNSHADED);gm->set_albedo(Color(.35,.40,.45));
        im->surface_begin(Mesh::PRIMITIVE_LINES,gm);
        for(int i=-25;i<=25;++i){im->surface_add_vertex(Vector3(i,.005,-25));im->surface_add_vertex(Vector3(i,.005,25));im->surface_add_vertex(Vector3(-25,.005,i));im->surface_add_vertex(Vector3(25,.005,i));}im->surface_end();grid->set_mesh(im);grid->set_visible(model_->state().show_grid);terrain_root_->add_child(grid);
    }
    StaticBody3D* solid(Vector3 pos,Vector3 size,Color color,double rotation=0,double friction=.8){
        auto* body=memnew(StaticBody3D);terrain_root_->add_child(body);body->set_position(pos);body->set_rotation(Vector3(0,0,rotation));body->set_collision_layer(2);
        Ref<BoxShape3D> shape;shape.instantiate();shape->set_size(size);auto* col=memnew(CollisionShape3D);col->set_shape(shape);body->add_child(col);
        Ref<BoxMesh> mesh;mesh.instantiate();mesh->set_size(size);auto* visual=memnew(MeshInstance3D);visual->set_mesh(mesh);
        Ref<StandardMaterial3D> mat;mat.instantiate();mat->set_albedo(color);visual->set_material_override(mat);body->add_child(visual);
        Ref<PhysicsMaterial> pm;pm.instantiate();pm->set_friction(friction);body->set_physics_material_override(pm);return body;
    }
    Ref<ArrayMesh> make_mesh(const std::vector<msl_vertex>& vertices,const Ref<StandardMaterial3D>& mat){
        Ref<ArrayMesh> mesh;if(vertices.empty())return mesh;
        PackedVector3Array pos,norm;PackedColorArray cols;pos.resize(vertices.size());norm.resize(vertices.size());cols.resize(vertices.size());
        for(size_t i=0;i<vertices.size();++i){const auto& x=vertices[i];pos.set(i,Vector3(x.x,x.y,x.z));norm.set(i,Vector3(x.nx,x.ny,x.nz));cols.set(i,Color(x.r,x.g,x.b,x.a));}
        Array arrays;arrays.resize(Mesh::ARRAY_MAX);arrays[Mesh::ARRAY_VERTEX]=pos;arrays[Mesh::ARRAY_NORMAL]=norm;arrays[Mesh::ARRAY_COLOR]=cols;
        mesh.instantiate();mesh->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES,arrays);if(mat.is_valid())mesh->surface_set_material(0,mat);return mesh;
    }
    StaticBody3D* tile(const std::vector<msl_vertex>& verts,const Ref<StandardMaterial3D>& mat){
        auto* body=memnew(StaticBody3D);terrain_root_->add_child(body);body->set_collision_layer(2);
        auto mesh=make_mesh(verts,mat);if(mesh.is_null())return body;
        auto* visual=memnew(MeshInstance3D);visual->set_mesh(mesh);body->add_child(visual);
        auto shape=mesh->create_trimesh_shape();if(shape.is_valid()){shape->set_backface_collision_enabled(true);auto* col=memnew(CollisionShape3D);col->set_shape(shape);body->add_child(col);}
        return body;
    }
    void invalidate_terrain(){++terrain_revision_;prefetched_.clear();for(auto& [k,node]:distant_tiles_)distant_lod_[k]=0;distant_scenery_dirty_=true;}
    void rebuild_distant_scenery(){if(!terrain_root_||!distant_scenery_dirty_||model_->state().life.enabled)return;distant_scenery_dirty_=false;std::array<std::vector<Transform3D>,3> transforms;for(auto& [key,node]:distant_tiles_)for(auto& s:msl::app::sector_scenery(model_->state().terrain,key)){if(s.tree){transforms[0].push_back(Transform3D(Basis().scaled(Vector3(s.scale,s.scale,s.scale)),Vector3(s.x,s.y+1.5*s.scale,s.z)));transforms[1].push_back(Transform3D(Basis().scaled(Vector3(s.scale,s.scale,s.scale)),Vector3(s.x,s.y+3.3*s.scale,s.z)));}else transforms[2].push_back(Transform3D(Basis().scaled(Vector3(s.scale,s.scale,s.scale)),Vector3(s.x,s.y+.55*s.scale,s.z)));}for(int i=0;i<3;++i){if(!distant_scenery_[i]){auto* instance=memnew(MultiMeshInstance3D);terrain_root_->add_child(instance);distant_scenery_[i]=instance;Ref<MultiMesh> multi;multi.instantiate();multi->set_transform_format(MultiMesh::TRANSFORM_3D);Ref<Mesh> mesh;if(i==1){Ref<CylinderMesh> crown;crown.instantiate();crown->set_top_radius(.24);crown->set_bottom_radius(1.12);crown->set_height(2.4);crown->set_radial_segments(6);mesh=crown;}else{Ref<BoxMesh> box;box.instantiate();box->set_size(i==0?Vector3(.48,3,.48):Vector3(1.7,1.1,1.4));mesh=box;}multi->set_mesh(mesh);instance->set_multimesh(multi);Ref<StandardMaterial3D> mat;mat.instantiate();mat->set_albedo(i==0?Color(.48,.39,.28):i==1?Color(.33,.48,.29):Color(.55,.57,.53));instance->set_material_override(mat);}auto multi=distant_scenery_[i]->get_multimesh();multi->set_instance_count(transforms[i].size());for(size_t j=0;j<transforms[i].size();++j)multi->set_instance_transform(j,transforms[i][j]);}}
    void drop_distant(msl::app::SectorKey k){auto it=distant_tiles_.find(k);if(it!=distant_tiles_.end()){terrain_root_->remove_child(it->second);it->second->queue_free();distant_tiles_.erase(it);distant_lod_.erase(k);distant_scenery_dirty_=true;}}
    void install_distant(msl::app::SectorKey k,const std::vector<msl_vertex>& full,int stride){drop_distant(k);auto* node=memnew(MeshInstance3D);node->set_mesh(make_mesh(msl::app::terrain_lod(full,k,stride),terrain_material_));terrain_root_->add_child(node);distant_tiles_[k]=node;distant_lod_[k]=stride;distant_scenery_dirty_=true;}
    void install_tiles(const std::vector<msl::app::SectorKey>& keys){
        std::vector<msl::app::TerrainMesh> batches;std::vector<msl::app::SectorKey> missing;for(auto k:keys){auto it=prefetched_.find(k);if(it==prefetched_.end())missing.push_back(k);else{batches.push_back({k,std::move(it->second)});prefetched_.erase(it);}}auto generated=model_->terrain_batch(missing);for(auto& batch:generated)batches.push_back(std::move(batch));
        for(auto& batch:batches){
            if(auto old=terrain_tiles_.find(batch.key);old!=terrain_tiles_.end()){terrain_root_->remove_child(old->second);old->second->queue_free();}
            drop_distant(batch.key);terrain_tiles_[batch.key]=tile(batch.vertices,terrain_material_);sync_scenery(batch.key);
        }
    }
    void init_life_material(){
        if(life_material_.is_valid())return;life_cube_.instantiate();life_cube_->set_size(Vector3(1,1,1));
        auto img=Image::create_empty(64,64,false,Image::FORMAT_RGBA8);for(int y=0;y<64;++y)for(int x=0;x<64;++x){int tile=x/16+4*(y/16),u=std::clamp(x%16,2,13),v=std::clamp(y%16,2,13);unsigned hash=unsigned(u)*73856093u^unsigned(v)*19349663u^unsigned(tile)*83492791u;float shade=.87f+float(hash%13)*.01f;if(tile==1)shade*=u%5==0?.83f:1.f;else if(tile==2)shade*=v%5==0?.8f:1.f;else if(tile==3)shade*=((u+v)%7==0)?.78f:1.f;img->set_pixel(x,y,Color(shade,shade,shade,1));}img->generate_mipmaps();atlas_=ImageTexture::create_from_image(img);
        Ref<Shader> shader;shader.instantiate();shader->set_code(R"MSL(shader_type spatial;
render_mode diffuse_lambert, specular_disabled;
uniform sampler2D atlas : source_color, filter_nearest_mipmap, repeat_disable;
varying vec4 instance_data;
varying float baked_face;
void vertex(){instance_data=INSTANCE_CUSTOM; baked_face=0.74+0.26*max(0.0,NORMAL.y);}
void fragment(){float tile=floor(instance_data.r*15.0+0.5);vec2 origin=vec2(mod(tile,4.0),floor(tile/4.0))*0.25;vec2 uv=origin+vec2(2.5/64.0)+UV*(11.0/64.0);ALBEDO=COLOR.rgb*texture(atlas,uv).rgb*baked_face*instance_data.g;ROUGHNESS=1.0;}
)MSL");life_material_.instantiate();life_material_->set_shader(shader);life_material_->set_shader_parameter("atlas",atlas_);
    }
    void clear_part_batches(){for(auto& [key,node]:part_batches_){remove_child(node);node->queue_free();}part_batches_.clear();for(auto& [id,x]:visuals_)if(x.batched){if(x.mesh)x.mesh->show();x.batched=false;}batched_parts_=0;part_batch_dirty_=true;}
    void refresh_part_batches(){
        if(!part_batch_dirty_||gizmo_drag_)return;clear_part_batches();part_batch_dirty_=false;
        if(batch_material_.is_null()){batch_material_.instantiate();batch_material_->set_flag(BaseMaterial3D::FLAG_ALBEDO_FROM_VERTEX_COLOR,true);batch_material_->set_roughness(1);}
        struct Entry{int id;Transform3D transform;Color color;};struct Group{Ref<Mesh> mesh;std::vector<Entry> rows;};std::map<std::string,Group> groups;std::unordered_set<int> selected(group_.begin(),group_.end());selected.insert(selected_);
        for(auto& p:model_->state().parts){if(!p.anchored||p.roughness>=0||p.metallic>=0||selected.contains(p.id)||!visuals_.contains(p.id))continue;auto& x=visuals_.at(p.id);if(!x.mesh||x.belt.is_valid()||x.display||!x.animated.empty()||p.kind=="led"||p.kind=="lamp")continue;auto& g=geometry(p);if(g.geometry.groups.size()!=1||g.geometry.groups[0].motion!=msl::app::Motion::fixed)continue;auto pos=x.body->get_position();std::string key=msl::app::geometry_key(p)+":"+std::to_string(int(std::floor(pos.x/24)))+":"+std::to_string(int(std::floor(pos.z/24)));auto& group=groups[key];group.mesh=x.mesh->get_mesh();group.rows.push_back({p.id,x.body->get_transform(),x.material->get_albedo()});}
        for(auto& [key,g]:groups){if(g.rows.size()<3)continue;auto* node=memnew(MultiMeshInstance3D);Ref<MultiMesh> m;m.instantiate();m->set_transform_format(MultiMesh::TRANSFORM_3D);m->set_use_colors(true);m->set_mesh(g.mesh);m->set_instance_count(g.rows.size());for(size_t i=0;i<g.rows.size();++i){auto& row=g.rows[i];m->set_instance_transform(i,row.transform);m->set_instance_color(i,row.color);auto& x=visuals_.at(row.id);x.mesh->hide();x.batched=true;++batched_parts_;}node->set_multimesh(m);node->set_material_override(batch_material_);add_child(node);part_batches_[key]=node;}
    }
    void update_life_world(){
        if(!terrain_root_||model_->state().terrain.mode!=4||!model_->state().life.enabled)return;auto& s=model_->runtime();auto& l=s.life;
        std::set<msl::app::SectorKey> visible;for(auto& [key,node]:terrain_tiles_)visible.insert(key);for(auto& [key,node]:distant_tiles_)visible.insert(key);
        for(auto key:visible){auto n=l.generated.size();msl::app::generate_life_sector(l,s.terrain,key);if(n!=l.generated.size())recovery_dirty_=true;}
        init_life_material();
        struct Instance{Transform3D transform;Color color,custom;bool stationary;};std::map<msl::app::SectorKey,std::vector<Instance>> batches;std::map<msl::app::SectorKey,uint64_t> hashes;std::set<int> needed;
        for(auto& [id,e]:l.entities){
            if(e.removed)continue;msl::app::SectorKey key{int(std::floor(e.x/24))*24,int(std::floor(e.z/24))*24};if(!visible.contains(key))continue;
            auto& list=batches[key];double y=msl::app::surface_height(s.terrain,e.x,e.z);Vector3 center(e.x,y,e.z);
            int tile=e.kind==EntityKind::tree||e.kind==EntityKind::house?1:e.kind==EntityKind::rock||e.kind==EntityKind::ore||e.kind==EntityKind::well?3:e.kind==EntityKind::crop?2:0;auto box=[&](Vec offset,Vec size,Color color){double ambient=std::clamp(.76+offset.y*.08,.76,1.);list.push_back({Transform3D(Basis().scaled(v(size)),center+v(offset)),color,Color(tile/15.,ambient,0,1),!(e.kind>=EntityKind::cow&&e.kind<=EntityKind::villager)&&e.kind!=EntityKind::boar&&e.kind!=EntityKind::night_stalker});};
            bool near=terrain_tiles_.contains(key);
            switch(e.kind){
              case EntityKind::tree:box({0,1.3,0},{.48,2.6,.48},Color(.42,.29,.17));box({0,3,0},{2.2,1.6,2.2},Color(.30,.53,.23));if(near)box({0,4,0},{1.2,.7,1.2},Color(.40,.64,.29));break;
              case EntityKind::bush:box({0,.38,0},{1.1,.76,1.1},Color(.27,.51,.19));if(near)for(int n=0;n<3;++n)box({-.32+n*.32,.8,.18},{.15,.15,.15},Color(.78,.18,.28));break;
              case EntityKind::rock:case EntityKind::ore:box({0,.38,0},{1.15,.76,.94},Color(.42,.45,.48));if(e.kind==EntityKind::ore)for(int n=0;n<3;++n)box({-.35+n*.35,.77,0},{.22,.12,.22},Color(.81,.43,.22));break;
              case EntityKind::crop:{double h=.15+.75*e.growth;box({0,.04,0},{1,.08,1},Color(.34,.21,.12));for(int i=0;i<4;++i){box({i%2?.25:-.25,h*.5,i/2?.25:-.25},{.10,h,.10},e.growth>.85?Color(.84,.70,.23):Color(.26,.64,.20));}break;}
              case EntityKind::house:{auto wall=Color(.71,.59,.41);box({0,.08,0},{4,.16,3.5},Color(.52,.38,.24));box({0,1.45,-1.68},{4,2.8,.18},wall);for(int side:{-1,1}){box({side*1.92,1.45,0},{.18,2.8,3.5},wall);box({side*1.30,1.45,1.68},{1.4,2.8,.18},wall);}box({0,2.55,1.68},{1.2,.6,.18},wall);box({0,3.03,0},{4.4,.46,3.9},Color(.42,.23,.15));box({-1.25,.35,-1},{1.1,.45,.65},Color(.50,.34,.19));box({1.15,.6,-1},{.8,1,.7},Color(.55,.36,.18));break;}
              case EntityKind::market:box({0,.6,0},{2.4,1.2,1.4},Color(.49,.32,.18));for(int side:{-1,1})box({side*1.08,1.4,0},{.12,2.8,.12},Color(.42,.25,.13));box({0,2.8,0},{2.8,.2,1.9},Color(.84,.43,.20));break;
              case EntityKind::sand_deposit:box({0,.18,0},{1.4,.36,1.2},Color(.81,.72,.49));break;
              case EntityKind::clay_deposit:box({0,.24,0},{1.2,.48,1.1},Color(.66,.36,.28));break;
              case EntityKind::death_cache:box({0,.24,0},{.6,.48,.44},Color(.45,.31,.18));box({0,.47,0},{.64,.1,.46},Color(.6,.42,.21));break;
              case EntityKind::chest:box({0,.35,0},{1.1,.7,.75},Color(.48,.28,.13));box({0,.73,0},{1.13,.12,.78},Color(.62,.40,.20));box({0,.52,.39},{.16,.18,.06},Color(.72,.66,.29));break;
              case EntityKind::well:box({0,.45,0},{1.8,.9,1.8},Color(.53,.55,.57));box({0,.92,0},{1.3,.03,1.3},Color(.18,.40,.59));break;
              case EntityKind::ruin:box({0,.12,0},{3,.24,2.5},Color(.46,.43,.38));for(int a:{-1,1})box({a*1.25,.7,0},{.4,1.4,2.2},Color(.53,.49,.44));box({0,.4,-1},{2.4,.8,.4},Color(.45,.42,.38));break;
              case EntityKind::night_stalker:box({0,1.05,0},{.55,1.1,.4},Color(.19,.22,.30));box({0,1.75,0},{.48,.5,.45},Color(.26,.29,.35));for(int a:{-1,1}){box({a*.19,.4,0},{.22,.8,.24},Color(.14,.16,.20));box({a*.13,1.79,-.23},{.09,.06,.05},Color(.84,.35,.25));}break;
              case EntityKind::villager:box({0,1.12,0},{.57,.75,.36},Color(.40,.30,.63));box({0,1.72,0},{.46,.45,.42},Color(.77,.56,.39));for(int side:{-1,1}){box({side*.17,.38,0},{.20,.76,.23},Color(.22,.24,.34));box({side*.38,1.11,0},{.17,.70,.19},Color(.68,.48,.34));}break;
              default:{bool chicken=e.kind==EntityKind::chicken;double size=chicken?.42:e.kind==EntityKind::cow?1.:.75;Color col=e.kind==EntityKind::cow?Color(.36,.23,.16):e.kind==EntityKind::wolf?Color(.41,.43,.48):e.kind==EntityKind::boar?Color(.39,.26,.18):Color(.88,.86,.78);box({0,.65*size,0},{1.3*size,.65*size,.65*size},col);box({.76*size,.88*size,0},{.48*size,.45*size,.43*size},col.lightened(.1));for(int sx:{-1,1})for(int sz:{-1,1})box({sx*.42*size,.23*size,sz*.22*size},{.15*size,.46*size,.15*size},col.darkened(.2));if(chicken)box({1.02*size,.85*size,0},{.15,.10,.12},Color(.9,.60,.15));break;}
            }
            if(near&&(e.kind==EntityKind::house||e.kind==EntityKind::well||e.kind==EntityKind::market||e.kind==EntityKind::tree||e.kind==EntityKind::rock||e.kind==EntityKind::ore||e.kind==EntityKind::chest)){
                needed.insert(id);Vector3 size=e.kind==EntityKind::house?Vector3(4,2.8,3.5):e.kind==EntityKind::tree?Vector3(.48,2.6,.48):e.kind==EntityKind::market?Vector3(2.4,1.2,1.4):e.kind==EntityKind::well?Vector3(1.8,.9,1.8):e.kind==EntityKind::chest?Vector3(1.1,.8,.75):Vector3(1.15,.76,.94);auto pos=center+Vector3(0,size.y*.5,0);
                if(!life_colliders_.contains(id)){auto* body=memnew(StaticBody3D);terrain_root_->add_child(body);body->set_position(pos);body->set_collision_layer(2);body->set_meta("life_id",id);life_colliders_[id]=body;auto collider=[&](Vec offset,Vec dims,bool occlude){auto local=v(offset)-Vector3(0,size.y*.5,0);Ref<BoxShape3D> shape;shape.instantiate();shape->set_size(v(dims));auto* col=memnew(CollisionShape3D);col->set_shape(shape);col->set_position(local);body->add_child(col);if(occlude){auto* occ=memnew(OccluderInstance3D);Ref<BoxOccluder3D> box;box.instantiate();box->set_size(v(dims)*.94);occ->set_occluder(box);occ->set_position(local);body->add_child(occ);}};if(e.kind==EntityKind::house){collider({0,.08,0},{4,.16,3.5},false);collider({0,1.45,-1.68},{4,2.8,.18},true);for(int side:{-1,1}){collider({side*1.92,1.45,0},{.18,2.8,3.5},true);collider({side*1.30,1.45,1.68},{1.4,2.8,.18},true);}collider({0,2.55,1.68},{1.2,.6,.18},true);collider({0,3.03,0},{4.4,.46,3.9},true);collider({-1.25,.35,-1},{1.1,.45,.65},false);collider({1.15,.6,-1},{.8,1,.7},false);}else collider({0,size.y*.5,0},plain(size),e.kind==EntityKind::well);
                }else if(life_collider_positions_[id].distance_to(pos)>.01)life_colliders_[id]->set_position(pos);life_collider_positions_[id]=pos;
            }
        }
        for(auto it=life_colliders_.begin();it!=life_colliders_.end();){if(needed.contains(it->first)){++it;continue;}terrain_root_->remove_child(it->second);it->second->queue_free();life_collider_positions_.erase(it->first);it=life_colliders_.erase(it);}
        for(auto it=life_batches_.begin();it!=life_batches_.end();){if(batches.contains(it->first)){++it;continue;}terrain_root_->remove_child(it->second);it->second->queue_free();life_batch_hash_.erase(it->first);light_bake_.erase(it->first);it=life_batches_.erase(it);}
        // Spatial batches: frustum/occlusion culling per sector, not one giant instance buffer.
        for(auto& [key,rows]:batches){std::vector<msl::app::BakeBox> boxes;uint64_t bake_hash=1469598103934665603ull;for(auto& row:rows)if(row.stationary){auto pos=plain(row.transform.origin);Vec size{row.transform.basis.get_column(0).length(),row.transform.basis.get_column(1).length(),row.transform.basis.get_column(2).length()};boxes.push_back({pos,size});for(double v:{pos.x,pos.y,pos.z,size.x,size.y,size.z}){bake_hash^=uint64_t(int64_t(std::llround(v*1000)));bake_hash*=1099511628211ull;}}auto& cached=light_bake_[key];if(cached.hash!=bake_hash||cached.visibility.size()!=boxes.size()){cached.hash=bake_hash;cached.visibility=msl::app::bake_ambient(boxes);}size_t baked_index=0;for(auto& row:rows)if(row.stationary)row.custom.g*=cached.visibility[baked_index++];uint64_t hash=1469598103934665603ull;for(auto& row:rows){auto mix=[&](double v){hash^=uint64_t(int64_t(std::llround(v*1000)));hash*=1099511628211ull;};mix(row.transform.origin.x);mix(row.transform.origin.y);mix(row.transform.origin.z);for(int i=0;i<3;++i)mix(row.transform.basis.get_column(i).length());mix(row.color.r);mix(row.color.g);mix(row.color.b);mix(row.custom.r);mix(row.custom.g);}if(life_batches_.contains(key)&&life_batch_hash_[key]==hash)continue;
            if(!life_batches_.contains(key)){auto* node=memnew(MultiMeshInstance3D);terrain_root_->add_child(node);Ref<MultiMesh> mesh;mesh.instantiate();mesh->set_transform_format(MultiMesh::TRANSFORM_3D);mesh->set_use_colors(true);mesh->set_use_custom_data(true);mesh->set_mesh(life_cube_);node->set_multimesh(mesh);node->set_material_override(life_material_);life_batches_[key]=node;}auto mesh=life_batches_[key]->get_multimesh();if(mesh->get_instance_count()!=int(rows.size()))mesh->set_instance_count(rows.size());for(size_t i=0;i<rows.size();++i){mesh->set_instance_transform(i,rows[i].transform);mesh->set_instance_color(i,rows[i].color);mesh->set_instance_custom_data(i,rows[i].custom);}life_batch_hash_[key]=hash;
        }life_dirty_=false;
    }
    void sync_scenery(msl::app::SectorKey key){
        auto& old=scenery_[key];for(auto* body:old){terrain_root_->remove_child(body);body->queue_free();}old.clear();if(model_->state().life.enabled)return;
        for(auto& s:msl::app::sector_scenery(model_->state().terrain,key)){
            double size=s.scale;Vector3 bounds=s.tree?Vector3(.48,3,.48)*size:Vector3(1.7,1.1,1.4)*size;Color shade=(s.tree?Color(.48,.39,.28):Color(.55,.57,.53)).darkened(s.damage*.35);
            auto* body=solid(Vector3(s.x,s.y+bounds.y*.5,s.z),bounds,shade);body->set_meta("scenery_id",gs(s.id));old.push_back(body);
            if(s.tree){auto* crown=memnew(MeshInstance3D);Ref<CylinderMesh> mesh;mesh.instantiate();mesh->set_top_radius(.24*size);mesh->set_bottom_radius(1.12*size);mesh->set_height(2.4*size);mesh->set_radial_segments(8);crown->set_mesh(mesh);crown->set_position(Vector3(0,bounds.y*.60,0));Ref<StandardMaterial3D> mat;mat.instantiate();mat->set_albedo(Color(.33,.48,.29).darkened(s.damage*.4));crown->set_material_override(mat);crown->set_visibility_range_end(95);body->add_child(crown);}
        }
    }
    void stream_terrain(){
        auto& state=model_->state().terrain;if(state.mode!=4)return;msl::app::ScopeTiming timing{stream_times_};auto start=std::chrono::steady_clock::now();
        if(prefetch_.valid()&&prefetch_.wait_for(std::chrono::seconds(0))==std::future_status::ready){auto result=prefetch_.get();if(prefetch_revision_==terrain_revision_)for(auto& batch:result)if(prefetched_.size()<48&&!terrain_tiles_.contains(batch.key))prefetched_[batch.key]=std::move(batch.vertices);}
        std::vector<msl::app::StreamAnchor> anchors;anchors.reserve(model_->state().parts.size()+2);
        for(auto& p:model_->state().parts){Vector3 vel,pos=v(p.position);if(auto it=visuals_.find(p.id);it!=visuals_.end()){vel=it->second.body->get_linear_velocity();pos=it->second.body->get_position();}double radius=std::max({p.dimensions.x,p.dimensions.y,p.dimensions.z})*p.scale;if(p.kind=="gear"||p.kind=="sprocket"||p.kind=="bevel")radius=std::max(radius,p.teeth*p.tooth_pitch*p.scale);anchors.push_back({pos.x,pos.z,vel.x,vel.z,radius});}for(auto* b:rope_bodies_){auto pos=b->get_position(),vel=b->get_linear_velocity();anchors.push_back({pos.x,pos.z,vel.x,vel.z,.2});}if(explorer_){auto pos=explorer_->get_position(),vel=explorer_->get_velocity();anchors.push_back({pos.x,pos.z,vel.x,vel.z,.5});}
        if(camera_part_)anchors.push_back({camera_->get_position().x,camera_->get_position().z,0,0,0});
        auto plan=msl::app::plan_stream(msl::app::world_radius(state),focus_.x,focus_.z,graphics_mode_,anchors);
        // Physics takes precedence over budget: never defer a support sector below a machine.
        std::vector<msl::app::SectorKey> missing;for(auto k:plan.priority)if(plan.physical.contains(k)&&!terrain_tiles_.contains(k))missing.push_back(k);
        for(size_t i=0;i<missing.size();i+=32)install_tiles(std::vector<msl::app::SectorKey>(missing.begin()+i,missing.begin()+std::min(missing.size(),i+32)));
        for(auto it=terrain_tiles_.begin();it!=terrain_tiles_.end();){if(plan.physical.contains(it->first)){++it;continue;}auto k=it->first;if(plan.retain.contains(k)&&it->second->get_child_count()>0){auto* old=Object::cast_to<MeshInstance3D>(it->second->get_child(0));if(old){auto* visual=memnew(MeshInstance3D);visual->set_mesh(old->get_mesh());terrain_root_->add_child(visual);distant_tiles_[k]=visual;distant_lod_[k]=0;distant_scenery_dirty_=true;}}terrain_root_->remove_child(it->second);it->second->queue_free();it=terrain_tiles_.erase(it);for(auto* body:scenery_[k]){terrain_root_->remove_child(body);body->queue_free();}scenery_.erase(k);}
        for(auto it=distant_tiles_.begin();it!=distant_tiles_.end();){auto k=it->first;++it;if(!plan.retain.contains(k))drop_distant(k);}
        std::vector<msl::app::SectorKey> request;size_t installed=0;stream_pending_=0;int stride=graphics_mode_==0?2:graphics_mode_==1?3:4;
        for(auto k:plan.priority){if(plan.physical.contains(k))continue;if(distant_tiles_.contains(k)&&distant_lod_[k]==stride)continue;++stream_pending_;auto it=prefetched_.find(k);if(it!=prefetched_.end()&&installed<4){install_distant(k,it->second,stride);prefetched_.erase(it);++installed;--stream_pending_;}else if(it==prefetched_.end()&&request.size()<12)request.push_back(k);}
        for(auto it=prefetched_.begin();it!=prefetched_.end();)if(!plan.retain.contains(it->first))it=prefetched_.erase(it);else ++it;
        if(!prefetch_.valid()&&!request.empty()){auto snapshot=state;snapshot.water={};snapshot.scenery_damage.clear();prefetch_revision_=terrain_revision_;prefetch_=std::async(std::launch::async,[snapshot=std::move(snapshot),keys=std::move(request)](){std::unique_ptr<msl_context,decltype(&msl_destroy)> context(msl_create(1),msl_destroy);return msl::app::generate_terrain(context.get(),snapshot,keys);});}
        rebuild_distant_scenery();if(model_->state().life.enabled)update_life_world();stream_peak_ms_=std::max(stream_peak_ms_,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());
    }
    void install_mine(msl::app::VoxelKey key){
        if(auto old=mine_tiles_.find(key);old!=mine_tiles_.end()){terrain_root_->remove_child(old->second);old->second->queue_free();}
        mine_tiles_[key]=tile(msl::app::mine_mesh(model_->state().terrain,key),rock_material_);
    }
    void refresh_water_mesh(){
        if(!dynamic_water_)return;
        auto next=msl::app::dynamic_water_mesh(model_->state().terrain);
        bool changed=next.size()!=last_water_mesh_.size();
        if(!changed)for(size_t i=0;i<next.size();++i){auto& a=next[i];auto& b=last_water_mesh_[i];if(a.x!=b.x||a.z!=b.z||std::abs(a.y-b.y)>=.005){changed=true;break;}}
        if(changed){dynamic_water_->set_mesh(make_mesh(next,water_material_));last_water_mesh_=std::move(next);}
    }
    void rebuild_terrain(){
        invalidate_terrain();scenery_.clear();dynamic_water_=nullptr;last_water_mesh_.clear();water_clock_=0;
        if(terrain_root_){remove_child(terrain_root_);terrain_root_->queue_free();}
        terrain_root_=memnew(Node3D);add_child(terrain_root_);terrain_tiles_.clear();life_batches_.clear();life_colliders_.clear();life_collider_positions_.clear();life_batch_hash_.clear();light_bake_.clear();life_dirty_=true;distant_tiles_.clear();distant_lod_.clear();distant_scenery_.fill(nullptr);distant_scenery_dirty_=true;mine_tiles_.clear();
        int mode=model_->state().terrain.mode;
        if(terrain_select_)terrain_select_->select(mode);
        if(mode!=4){
            floor_scene();
            if(mode==1){for(int i=0;i<4;++i)solid(Vector3(4+i*2.2,.07+.045*i,0),Vector3(.55,.14+.09*i,5),Color(.47,.53,.58));solid(Vector3(1,.65,8),Vector3(5,.3,4),Color(.46,.51,.56),.20944);}
            if(mode==2){solid(Vector3(5.8,.79,0),Vector3(6,.28,5),Color(.41,.49,.55),.244346);solid(Vector3(10.2,1.38,0),Vector3(3,.3,5),Color(.41,.49,.55));solid(Vector3(14.6,.79,0),Vector3(6,.28,5),Color(.41,.49,.55),-.244346);}
            if(mode==3)solid(Vector3(5,.015,0),Vector3(8,.03,8),Color(.45,.59,.64),0,.035);
            return;
        }
        if(terrain_material_.is_null()){
            terrain_material_.instantiate();terrain_material_->set_flag(BaseMaterial3D::FLAG_ALBEDO_FROM_VERTEX_COLOR,true);terrain_material_->set_cull_mode(BaseMaterial3D::CULL_DISABLED);
            rock_material_.instantiate();rock_material_->set_flag(BaseMaterial3D::FLAG_ALBEDO_FROM_VERTEX_COLOR,true);rock_material_->set_cull_mode(BaseMaterial3D::CULL_DISABLED);
            water_material_.instantiate();water_material_->set_flag(BaseMaterial3D::FLAG_ALBEDO_FROM_VERTEX_COLOR,true);water_material_->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA);water_material_->set_cull_mode(BaseMaterial3D::CULL_DISABLED);
        }
        stream_terrain();for(auto k:msl::app::mine_chunks())install_mine(k);
        solid(Vector3(40,-.3,0),Vector3(44,.6,8),Color(.41,.42,.39));
        for(int side:{-1,1})solid(Vector3(40,1.8,4.2*side),Vector3(33,3.6,.8),Color(.46,.46,.43));
        solid(Vector3(40,3.9,0),Vector3(29,.6,8.8),Color(.46,.46,.43));
        auto water=make_mesh(msl::app::base_water_mesh(msl::app::world_radius(model_->state().terrain)),water_material_);if(water.is_valid()){auto* visual=memnew(MeshInstance3D);visual->set_mesh(water);terrain_root_->add_child(visual);}
        dynamic_water_=memnew(MeshInstance3D);terrain_root_->add_child(dynamic_water_);refresh_water_mesh();
    }
    void hide_ghost(){ghost_valid_=false;if(ghost_)ghost_->hide();}
    Part preview_part(){Part p;if(catalog_indices_.empty())return p;auto& s=msl::app::catalog()[size_t(catalog_indices_[size_t(std::max(0,catalog_->get_selected()))])];p.kind=s.kind;p.dimensions=s.size;p.mass=s.mass;return p;}
    void show_ghost(const Part& p,Vector3 position,bool overlap){auto key=msl::app::geometry_key(p);if(!ghost_||ghost_key_!=key){if(ghost_){remove_child(ghost_);ghost_->queue_free();}ghost_=memnew(Node3D);add_child(ghost_);ghost_key_=key;auto& g=geometry(p);for(auto& mesh:g.meshes){if(mesh.is_null())continue;auto* node=memnew(MeshInstance3D);node->set_mesh(mesh);node->set_material_override(ghost_material_);ghost_->add_child(node);}}ghost_->set_position(position);ghost_->show();ghost_position_=position;ghost_valid_=true;ghost_overlap_=overlap;ghost_material_->set_albedo(overlap?Color(1,.22,.26,.45):Color(.57,.78,1,.45));}
    void confirm_placement(){if(!ghost_valid_||!placing_){message("Toque numa superfície para posicionar a prévia.");return;}if(ghost_overlap_){message("Prévia sobreposta. Escolha outro local.");return;}auto p=preview_part();if(p.kind.empty()||msl::app::geometry_key(p)!=ghost_key_){hide_ghost();message("Posicione novamente a peça.");return;}auto& l=model_->runtime().life;auto permission=model_->build_permission(p.kind);if(!permission.empty()){message(gs(permission));return;}auto cost=msl::app::part_cost(p.kind);if(l.survival&&(!explorer_||ghost_position_.distance_to(Vector3(l.px,l.py,l.pz))>5)){message("Construa perto do jogador.");return;}if(!msl::app::can_pay(l,cost)){message("Necessário: "+cost_text(cost));return;}auto before=model_->state();int id=model_->add(p.kind,plain(ghost_position_));if(!id){message("Não foi possível criar a peça.");return;}msl::app::pay(l,cost);if(l.survival&&l.rules.technology_progression&&(p.kind=="battery"||p.kind=="regulated_supply"))model_->find(id)->charge=0;remember(std::move(before));build_part(*model_->find(id));hide_ghost();select(id);life_status();message("Peça adicionada.");}
    void terrain_tap(Vector2 point){
        auto o=camera_->project_ray_origin(point),dir=camera_->project_ray_normal(point);
        auto world=get_world_3d();if(world.is_null())return;
        auto query=PhysicsRayQueryParameters3D::create(o,o+dir*300,placing_&&model_->state().surface_place?3:2);
        Dictionary hit=world->get_direct_space_state()->intersect_ray(query);
        if(hit.is_empty()){hide_ghost();message("Nenhuma superfície encontrada.");return;}
        Vector3 p=hit["position"],normal=hit["normal"];if(model_->state().life.survival&&(!explorer_||p.distance_to(explorer_->get_position())>6)){message("Fora do alcance.");return;}
        auto& state=model_->runtime().terrain;
        if(terrain_tool_==4){checkpoint();double moved=msl::app::add_water(state,p.x+normal.x*.05,p.y+normal.y*.05,p.z+normal.z*.05,4);refresh_water_mesh();message(moved>0?"Água adicionada: "+String::num(moved,2)+" m³":"Local não aceita água.");return;}
        if(terrain_tool_==1||terrain_tool_==2){checkpoint();invalidate_terrain();auto keys=msl::app::sculpt(state,p.x,p.z,4,terrain_tool_==1?-1.:1.);install_tiles(keys);message(keys.empty()?"Área protegida ou sem alteração.":"Terreno atualizado.");return;}
        if(terrain_tool_==3){
            auto& l=model_->runtime().life;if(l.survival&&!l.items[int(Item::pickaxe)]){message("Fabrique uma picareta.");return;}checkpoint();auto c=p-normal*.08;msl::app::VoxelKey key={int(std::floor((c.x-24)/2)),int(std::floor((c.y+8)/2)),int(std::floor((c.z-24)/2))};
            if(msl::app::carve(state,key)){
                for(auto k:msl::app::affected_mine_chunks(key))install_mine(k);msl::app::grant_mine_loot(l,state,key);msl::app::use_tool(l,Item::pickaxe);life_status();message("Rocha removida.");
            }else message("Não é uma célula escavável.");return;
        }
        if(placing_){auto part=preview_part();if(part.kind.empty()){message("Nenhuma peça encontrada.");return;}auto& g=geometry(part).geometry;
            Vector3 half=(v(g.maximum)-v(g.minimum))*.5;Vector3 local_center=(v(g.maximum)+v(g.minimum))*.5;double snap=model_->state().snap_step;if(snap>0){p.x=std::round(p.x/snap)*snap;p.z=std::round(p.z/snap)*snap;}
            p+=normal*(std::abs(normal.x)*half.x+std::abs(normal.y)*half.y+std::abs(normal.z)*half.z+.012)-local_center;bool overlap=false;
            for(auto& [id,visual]:visuals_){auto* other=model_->find(id);auto& og=geometry(*other).geometry;auto oh=(v(og.maximum)-v(og.minimum))*.5;auto lc=(v(og.maximum)+v(og.minimum))*.5;auto basis=visual.body->get_basis();auto oc=visual.body->get_position()+basis.xform(lc);auto world_half=basis.get_column(0).abs()*oh.x+basis.get_column(1).abs()*oh.y+basis.get_column(2).abs()*oh.z;auto delta=(p+local_center-oc).abs();if(delta.x<half.x+world_half.x-.015&&delta.y<half.y+world_half.y-.015&&delta.z<half.z+world_half.z-.015){overlap=true;break;}}
            show_ghost(part,p,overlap);message(overlap?"Sobreposição detectada.":model_->state().life.survival?"Custo: "+cost_text(msl::app::part_cost(part.kind)):String("Prévia pronta. Use Confirmar peça."));}
    }

    GeometryCache& geometry(const Part& p){
        auto key=msl::app::geometry_key(p);auto it=geometry_cache_.find(key);if(it!=geometry_cache_.end())return it->second;
        if(geometry_cache_.size()>=192)geometry_cache_.clear();GeometryCache entry;entry.geometry=msl::app::part_geometry(p);
        for(auto& group:entry.geometry.groups){if(group.motion==msl::app::Motion::belt){entry.meshes.push_back(Ref<ArrayMesh>());entry.tread.instantiate();auto s=v(p.dimensions)*p.scale;double r=std::min(s.y*.34,s.z*.18),length=s.z*.68*2+6.28318530718*r;entry.tread->set_size(Vector3(s.x*.99,s.y*.12,length/24*.88));}else entry.meshes.push_back(make_mesh(group.vertices,Ref<StandardMaterial3D>()));std::vector<msl_vertex>().swap(group.vertices);}
        for(auto& c:entry.geometry.colliders){Ref<Shape3D> shape;if(c.shape==msl::app::Shape::box){Ref<BoxShape3D> x;x.instantiate();x->set_size(v(c.size));shape=x;}else if(c.shape==msl::app::Shape::cylinder){Ref<CylinderShape3D> x;x.instantiate();x->set_radius(c.size.x*.5);x->set_height(c.size.y);shape=x;}else{Ref<ConvexPolygonShape3D> x;x.instantiate();PackedVector3Array pts;for(auto p:c.points)pts.append(v(p));x->set_points(pts);shape=x;}entry.shapes.push_back(shape);}
        return geometry_cache_.emplace(key,std::move(entry)).first->second;
    }
    void build_part(const Part& p){
        auto* s=msl::app::spec(p.kind);if(!s)return;auto& g=geometry(p);
        Visual x;x.body=memnew(MSLImpactBody);x.body->set_contact_monitor(true);x.body->set_max_contacts_reported(8);x.body->set_name(String("Peca_")+String::num_int64(p.id));x.body->set_meta("part_id",p.id);x.body->set_collision_mask(3);x.body->set_mass(p.mass);x.body->set_gravity_scale(model_->state().gravity/9.8);x.body->set_freeze_enabled(true);add_child(x.body);x.body->set_position(v(p.position));x.body->set_rotation(v(p.rotation));
        Ref<PhysicsMaterial> pm;pm.instantiate();pm->set_friction(p.friction);pm->set_bounce(p.bounce);x.body->set_physics_material_override(pm);
        x.material.instantiate();x.material->set_flag(BaseMaterial3D::FLAG_ALBEDO_FROM_VERTEX_COLOR,true);x.material->set_albedo(p.finish_color.empty()?color(s->color):Color::from_string(gs(p.finish_color),color(s->color)));if(p.roughness>=0)x.material->set_roughness(p.roughness);if(p.metallic>=0)x.material->set_metallic(p.metallic);
        x.rotor=memnew(Node3D);x.body->add_child(x.rotor);
        for(size_t i=0;i<g.geometry.groups.size();++i){auto m=g.geometry.groups[i].motion;if(m==msl::app::Motion::belt){x.belt.instantiate();x.belt->set_transform_format(MultiMesh::TRANSFORM_3D);x.belt->set_mesh(g.tread);x.belt->set_instance_count(24);auto* belt=memnew(MultiMeshInstance3D);belt->set_multimesh(x.belt);belt->set_material_override(x.material);x.body->add_child(belt);continue;}auto* mesh=memnew(MeshInstance3D);mesh->set_mesh(g.meshes[i]);mesh->set_material_override(x.material);(m==msl::app::Motion::spin?x.rotor:static_cast<Node3D*>(x.body))->add_child(mesh);if(m!=msl::app::Motion::fixed&&m!=msl::app::Motion::spin)x.animated.push_back({m,mesh});if(!x.mesh)x.mesh=mesh;}
        for(size_t i=0;i<g.geometry.colliders.size();++i){auto& c=g.geometry.colliders[i];auto* col=memnew(CollisionShape3D);col->set_shape(g.shapes[i]);col->set_position(v(c.position));col->set_rotation(v(c.rotation));x.body->add_child(col);}
        if(p.kind=="display"||p.kind=="oscilloscope"||p.kind=="meter"||p.kind=="voltmeter"||p.kind=="torque_meter"||p.kind=="gauge"){x.display=memnew(Label3D);x.display->set_text("0");x.display->set_font_size(40);x.display->set_pixel_size(.004);x.display->set_position(Vector3(0,p.dimensions.y*p.scale*.6,0));x.display->set_billboard_mode(BaseMaterial3D::BILLBOARD_ENABLED);x.body->add_child(x.display);}
        update_belt(p,x,0);visuals_.emplace(p.id,x);part_batch_dirty_=true;
    }
    void update_belt(const Part& p,Visual& x,double dt){if(x.belt.is_null())return;double y=p.dimensions.y*p.scale,z=p.dimensions.z*p.scale,r=std::min(y*.34,z*.18),half=z*.34,line=2*half,arc=3.141592653589793*r,total=2*line+2*arc;x.belt_offset=std::fmod(x.belt_offset+p.rpm*.025*dt,total);for(int i=0;i<24;++i){double t=std::fmod(i*total/24+x.belt_offset+total,total),yy=0,zz=0,angle=0;if(t<line){yy=r;zz=-half+t;}else if((t-=line)<arc){double a=t/r;yy=r*std::cos(a);zz=half+r*std::sin(a);angle=a;}else if((t-=arc)<line){yy=-r;zz=half-t;angle=3.141592653589793;}else{t-=line;double a=t/r;yy=-r*std::cos(a);zz=-half-r*std::sin(a);angle=3.141592653589793+a;}x.belt->set_instance_transform(i,Transform3D(Basis(Vector3(1,0,0),angle),Vector3(0,yy,zz)));}}
    void animate_part(const Part& p,Visual& x,double dt){update_belt(p,x,dt);
        using M=msl::app::Motion;
        if(p.kind=="wheel"||p.kind=="traction_tire")x.rotor->set_rotation(Vector3(0,0,p.anchored?p.phase:0));else if(p.kind=="winch")x.rotor->set_rotation(Vector3(p.phase,0,0));else if(p.kind=="servo")x.rotor->set_rotation(Vector3(0,p.sensor_value,0));else if(p.kind=="stepper_motor"){double step=6.28318530718/p.stepper_steps;x.rotor->set_rotation(Vector3(0,std::round(p.phase/step)*step,0));}else x.rotor->set_rotation(Vector3(0,p.phase,0));
        for(auto [m,node]:x.animated){Vector3 pos;if(m==M::stroke){if(p.kind=="rack")pos.z=p.mechanism_position;else if(p.kind=="piston")pos.y=p.mechanism_position;else if(p.kind=="strut")pos.y=p.mechanism_position;else pos.y=p.extension;}else if(m==M::belt)pos.z=std::remainder(p.phase*.05,p.dimensions.z*p.scale/12);else if(m==M::jaw_left||m==M::jaw_right)pos.x=(m==M::jaw_left?1:-1)*p.dimensions.x*p.scale*.18*std::clamp(p.power*p.live_input,0.,1.);node->set_position(pos);}
    }
    void clear_joints(){ropes_.clear();cables_.clear();for(auto* j:rope_joints_){remove_child(j);j->queue_free();}rope_joints_.clear();for(auto* b:rope_bodies_){remove_child(b);b->queue_free();}rope_bodies_.clear();held_.clear();for(auto& j:joints_){remove_child(j.node);j.node->queue_free();}joints_.clear();}
    void remove_visuals(){
        clear_part_batches();simulation_dirty_=true;camera_part_=0;clear_joints();for(auto& pair:debris_){remove_child(pair.first);pair.first->queue_free();}debris_.clear();
        for(auto& [id,x]:visuals_){remove_child(x.body);x.body->queue_free();}visuals_.clear();
    }
    void rebuild(){leave_explorer();finish_gizmo(false);if(touch_overlay_)touch_overlay_->release();hide_ghost();group_.clear();sync_channels();update_touch_overlay();sync_performance();auto& view=model_->state();yaw_=view.view_yaw;pitch_=view.view_pitch;distance_=view.view_distance;focus_=v(view.view_target);camera_update();remove_visuals();rebuild_terrain();for(auto& p:model_->state().parts)build_part(p);selected_=origin_=terrain_tool_=0;placing_=linking_=false;pending_tap_=false;draw_links();refresh_link_list();draw_gizmo();inspect();life_status();if(model_->state().life.enabled&&model_->state().terrain.mode==4)toggle_explorer();}
    void select(int id){
        clear_part_batches();selected_=id;if(!multi_&&id&&(std::find(group_.begin(),group_.end(),id)==group_.end()))group_={id};if(!id)group_.clear();if(program_){auto* p=model_->find(id);program_->set_visible(p&&p->kind=="controller");if(p&&p->kind=="controller")program_->set_text(gs(p->program));}for(auto& [i,x]:visuals_){auto* p=model_->find(i);if(p)x.material->set_albedo((i==id||std::find(group_.begin(),group_.end(),i)!=group_.end())?Color(.75,.60,1):(p->finish_color.empty()?color(msl::app::spec(p->kind)->color):Color::from_string(gs(p->finish_color),color(msl::app::spec(p->kind)->color))));}refresh_link_list();draw_gizmo();inspect();
    }
    void inspect(){
        if(!inspection_)return;auto* p=model_->find(selected_);
        if(!p){if(program_)program_->hide();inspection_->set_text(String::num_int64(model_->state().parts.size())+" peças • "+String::num_int64(model_->state().links.size())+" conexões");return;}
        inspection_->set_text(String(msl::app::spec(p->kind)->name)+" #"+String::num_int64(p->id)+" | "+String::num(p->rpm,1)+" RPM | "+String::num(p->torque,1)+" Nm | "+String::num(p->measured_voltage,2)+" V | "+String::num(p->pressure,1)+" kPa | "+(p->anchored?"Fixa":"Livre")+(p->edit_locked?" | Bloqueada":"")+" | canal "+String::num_int64(p->channel)+" | sinal "+String::num(p->signal,2)+(p->program_error.empty()?String():String(" | ")+gs(p->program_error))+(p->kind=="fuel_tank"?String(" | Combustível ")+String::num(p->fuel_energy,0)+" / "+String::num(p->fuel_capacity,0)+" J":String()));
    }
    bool begin_gizmo(Vector2 point,int finger){if(running_||placing_||linking_||terrain_tool_||explorer_||!selected_||!visuals_.contains(selected_)||locked_selection())return false;auto center=visuals_.at(selected_).body->get_position();if(camera_->is_position_behind(center))return false;auto screen=camera_->unproject_position(center);double len=std::clamp(distance_*.12,.6,5.);double best=18;int axis=-1;Vector2 direction;for(int i=0;i<3;++i){Vector3 a;a[i]=len;auto end=camera_->unproject_position(center+a);auto line=end-screen;double pixels=line.length();if(pixels<24)continue;double t=std::clamp(double((point-screen).dot(line)/line.length_squared()),.45,1.);double d=point.distance_to(screen+line*t);if(d<best){best=d;axis=i;direction=line;}}if(axis<0)return false;edit_axis_=axis;gizmo_touch_=finger;gizmo_drag_=true;gizmo_start_=point;gizmo_screen_axis_=direction.normalized();gizmo_units_=len/direction.length();gizmo_delta_=0;gizmo_center_=Vector3();gizmo_original_.clear();for(int id:selection())if(visuals_.contains(id)){auto t=visuals_.at(id).body->get_transform();gizmo_original_.push_back({id,t});gizmo_center_+=t.origin;}if(gizmo_original_.empty()){gizmo_drag_=false;return false;}gizmo_center_/=double(gizmo_original_.size());draw_gizmo();return true;}
    void update_gizmo(Vector2 point){if(!gizmo_drag_)return;double pixels=(point-gizmo_start_).dot(gizmo_screen_axis_);double snap=model_->state().snap_step;gizmo_delta_=edit_mode_==0?pixels*gizmo_units_:edit_mode_==1?pixels*.012:pixels*.01;if(edit_mode_==0&&snap>0)gizmo_delta_=std::round(gizmo_delta_/snap)*snap;else if(edit_mode_==1)gizmo_delta_=std::round(gizmo_delta_/(edit_angle_*.01745329252))*edit_angle_*.01745329252;else if(edit_mode_==2)gizmo_delta_=std::clamp(gizmo_delta_,-1.6,1.6);Vector3 axis;axis[edit_axis_]=1;Basis rot(axis,gizmo_delta_);for(auto& [id,old]:gizmo_original_)if(visuals_.contains(id)){Transform3D t=old;if(edit_mode_==0)t.origin+=axis*gizmo_delta_;else if(edit_mode_==1){t.origin=gizmo_center_+rot.xform(old.origin-gizmo_center_);t.basis=rot*old.basis;}else t.origin=gizmo_center_+(old.origin-gizmo_center_)*std::exp(gizmo_delta_);visuals_.at(id).body->set_transform(t);}draw_gizmo();message(edit_mode_==0?"Mover "+String::num(gizmo_delta_,2)+" m":edit_mode_==1?"Girar "+String::num(gizmo_delta_*57.2957795,1)+"°":"Escala ×"+String::num(std::exp(gizmo_delta_),2));}
    void finish_gizmo(bool apply){if(!gizmo_drag_)return;for(auto& [id,t]:gizmo_original_)if(visuals_.contains(id))visuals_.at(id).body->set_transform(t);gizmo_original_.clear();gizmo_drag_=false;gizmo_touch_=-2;double delta=gizmo_delta_;gizmo_delta_=0;Vector3 axis;axis[edit_axis_]=1;if(apply&&std::abs(delta)>1e-5)edit_apply(edit_mode_==0?plain(axis*delta):Vec{},edit_mode_==1?plain(axis*delta):Vec{},edit_mode_==2?std::exp(delta):1.);else draw_gizmo();}
    void draw_gizmo(){if(!gizmo_mesh_.is_valid())return;gizmo_mesh_->clear_surfaces();if(!selected_||!visuals_.contains(selected_)||running_)return;auto center=visuals_.at(selected_).body->get_position();double length=std::clamp(distance_*.12,.6,5.);gizmo_mesh_->surface_begin(Mesh::PRIMITIVE_LINES,gizmo_material_);for(int i=0;i<3;++i){Vector3 axis;axis[i]=1;Color c=i==0?Color(1,.24,.25):i==1?Color(.32,.92,.45):Color(.3,.64,1);if(i==edit_axis_)c=c.lightened(.25);auto end=center+axis*length;auto line=[&](Vector3 a,Vector3 b){gizmo_mesh_->surface_set_color(c);gizmo_mesh_->surface_add_vertex(a);gizmo_mesh_->surface_set_color(c);gizmo_mesh_->surface_add_vertex(b);};line(center,end);Vector3 side;side[(i+1)%3]=length*.09;line(end,end-axis*length*.15+side);line(end,end-axis*length*.15-side);}gizmo_mesh_->surface_end();}
    void draw_links(){
        if(line_mesh_.is_null())return;line_mesh_->clear_surfaces();if(!model_->state().show_links)return;
        if(model_->state().links.empty())return;
        line_mesh_->surface_begin(Mesh::PRIMITIVE_LINES,line_material_);
        for(auto& l:model_->state().links){
            auto a=visuals_.find(l.a),b=visuals_.find(l.b);if(a==visuals_.end()||b==visuals_.end())continue;
            auto* pa=model_->find(l.a);auto* pb=model_->find(l.b);auto c=l.kind=="wire"||l.kind=="terminal_p"||l.kind=="terminal_n"?Color(.95,.76,.28):l.kind=="hose"?Color(.35,.72,1):l.kind=="signal"?Color(.38,.86,.55):Color(.80,.60,1);if(model_->state().show_flow&&running_&&pa&&pb){double value=l.kind=="wire"?std::clamp(pb->amps/5.,0.,1.):l.kind=="hose"?std::clamp(pb->pressure/std::max(1.,pb->pressure_limit),0.,1.):l.kind=="signal"?std::abs(pa->signal):std::clamp(std::abs(pb->torque)/60.,0.,1.);c=c.darkened(.60*(1-value));}
            auto segment=[&](Vector3 from,Vector3 to){line_mesh_->surface_set_color(c);line_mesh_->surface_add_vertex(from);line_mesh_->surface_set_color(c);line_mesh_->surface_add_vertex(to);};
            if(l.kind=="winch_cable"){Vector3 last=a->second.body->get_position();if(auto* row=cable(l.a,l.b)){for(auto* node:row->nodes){segment(last,node->get_position());last=node->get_position();}}else{auto guides=guide_specs(l.a);auto path=msl::app::routed_cable(plain(last),plain(b->second.body->get_position()),guides);auto points=msl::app::route_polyline(plain(last),plain(b->second.body->get_position()),guides,path);for(size_t i=1;i<points.size();++i)segment(v(points[i-1]),v(points[i]));continue;}segment(last,b->second.body->get_position());}else segment(a->second.body->get_position(),b->second.body->get_position());
        }line_mesh_->surface_end();
    }
    int pick(Vector2 point){auto o=camera_->project_ray_origin(point),dir=camera_->project_ray_normal(point);auto query=PhysicsRayQueryParameters3D::create(o,o+dir*300,3);auto hit=get_world_3d()->get_direct_space_state()->intersect_ray(query);if(hit.is_empty())return 0;Object* obj=hit.get("collider",Variant());auto* body=Object::cast_to<MSLImpactBody>(obj);return body&&body->has_meta("part_id")?int(body->get_meta("part_id")):0;}
    void tap(Vector2 point){pick_point_=point;pending_pick_=true;}
    void process_pick(Vector2 point){
        if(explorer_){if(placing_||terrain_tool_){if(!running_)terrain_tap(point);else message("Pause as máquinas para construir.");return;}if(panel_index_==7&&!linking_){int machine=pick(point);if(machine&&model_->find(machine)&&msl::app::storage_capacity(model_->find(machine)->kind)&&visuals_.at(machine).body->get_position().distance_to(explorer_->get_position())<=6){select(machine);return;}if(model_->state().life.enabled)life_pick(point);return;}if(model_->state().life.survival){int id=pick(point);auto& l=model_->state().life;if(!id||!visuals_.contains(id)||visuals_.at(id).body->get_position().distance_to(Vector3(l.px,l.py,l.pz))>6){message("Peça fora do alcance.");return;}}}
        if(running_){select(pick(point));return;}
        if(placing_||terrain_tool_){terrain_tap(point);return;}
        int id=pick(point);
        if(linking_&&id){if(model_->find(id)->edit_locked||(origin_&&model_->find(origin_)->edit_locked)){message("Conexão bloqueada.");return;}simulation_dirty_=true;if(!origin_){origin_=id;select(id);message("Escolha a peça de destino.");return;}auto* a=visuals_.at(origin_).body;auto* b=visuals_.at(id).body;auto kind=std::string(kinds_[std::max(0,links_->get_selected())]);auto delta=b->get_position()-a->get_position();double len=kind=="linear_drive"?delta.dot(a->get_basis().get_column(2).normalized()):kind=="suspension"?delta.dot(-a->get_basis().get_column(1).normalized()):delta.length();checkpoint();auto err=model_->connect(origin_,id,kind,len);message(err.empty()?String("Conexão criada."):gs(err));origin_=0;draw_links();refresh_link_list();}
        if(multi_&&id&&!linking_){auto it=std::find(group_.begin(),group_.end(),id);if(it==group_.end())group_.push_back(id);else group_.erase(it);select(group_.empty()?0:group_.back());}else select(id);
    }
    void demo(){
        model_->clear();int b=model_->add("battery",{-3,.25,0}),m=model_->add("motor",{-1.8,.25,0}),a=model_->add("gear",{-.5,.14,0}),g=model_->add("gear",{.75,.14,0});
        model_->find(g)->teeth=24;model_->connect(b,m,"wire");model_->connect(m,a,"shaft");model_->connect(a,g,"gear");rebuild();message("Exemplo: bateria, motor e engrenagens. Simule para observar RPM.");
    }
    Dictionary encode_state(){return MSLSaveCodec::encode(model_->state());}
    String package(){return envelope(encode_state());}
    String decode(const String& raw,State& output){return MSLSaveCodec::decode(raw,output);}

    bool write_atomic(const String& path,const String& raw){
        if(raw.to_utf8_buffer().size()>67108864)return false;
        String temp=path+String(".tmp"),backup=path+String(".bak");Ref<FileAccess> file=FileAccess::open(temp,FileAccess::WRITE);if(file.is_null())return false;file->store_string(raw);file->flush();bool ok=file->get_error()==OK;file->close();if(!ok)return false;auto verification=FileAccess::open(temp,FileAccess::READ);if(verification.is_null()||verification->get_length()>67108864||verification->get_as_text().sha256_text()!=raw.sha256_text())return false;verification->close();
        if(FileAccess::file_exists(path)){auto current=FileAccess::open(path,FileAccess::READ);bool valid=false;if(current.is_valid()&&current->get_length()<=67108864){State prev;String prior=current->get_as_text();valid=decode(prior,prev).is_empty();if(!valid){Variant parsed=MSLSaveCodec::parse(prior);if(parsed.get_type()==Variant::DICTIONARY){Dictionary envelope=parsed;Variant payload=envelope.get("payload",Variant());if(String(envelope.get("kind",""))=="assembly"&&payload.get_type()==Variant::STRING&&String(envelope.get("sha256",""))==String(payload).sha256_text()){envelope["kind"]="world";valid=decode(JSON::stringify(envelope),prev).is_empty();}}}current->close();}if(valid){if(FileAccess::file_exists(backup)&&DirAccess::remove_absolute(backup)!=OK)return false;if(DirAccess::rename_absolute(path,backup)!=OK)return false;}else{String damaged=path+String(".invalid");if(FileAccess::file_exists(damaged))DirAccess::remove_absolute(damaged);if(DirAccess::rename_absolute(path,damaged)!=OK)return false;}}
        if(DirAccess::rename_absolute(temp,path)!=OK){if(FileAccess::file_exists(backup)){auto saved=FileAccess::open(backup,FileAccess::READ);if(saved.is_valid()){String raw=saved->get_as_text();saved->close();auto restore=FileAccess::open(path,FileAccess::WRITE);if(restore.is_valid()){restore->store_string(raw);restore->close();}}}return false;}return true;
    }
    void save(String path="user://oficina_cpp.msl"){
        auto error=Model::validate(model_->state());if(!error.empty()){message(gs(error));return;}
        String raw=package();State checked;String decoded=decode(raw,checked);if(!decoded.is_empty()){message("Oficina inválida: "+decoded);return;}
        if(write_atomic(path,raw))message("Oficina salva em .msl; cópia anterior preservada.");else message("Falha ao gravar oficina.");
    }
    void load(String path="user://oficina_cpp.msl"){
        String error="Sem oficina compatível.";
        for(int attempt=0;attempt<2;++attempt){
            String candidate=attempt?path+".bak":path;
            Ref<FileAccess> file=FileAccess::open(candidate,FileAccess::READ);
            if(file.is_null()||file->get_length()>67108864)continue;
            State next;error=decode(file->get_as_text(),next);if(!error.is_empty())continue;
            error=gs(model_->replace(std::move(next)));if(!error.is_empty())continue;
            has_before_=false;rebuild();message(attempt?"Oficina recuperada do backup.":"Oficina restaurada.");return;
        }
        message(error);
    }
    void open_library(bool writing,int mode=0){
        library_mode_=mode;library_external_=mode==2;library_->set_use_native_dialog(library_external_);PackedStringArray filters;filters.append("*.msl;Oficinas MechanicalSandbox;application/octet-stream");if(library_external_)filters.append("*.*;Todos os arquivos;*/*");library_->set_filters(filters);library_->set_access(library_external_?FileDialog::ACCESS_FILESYSTEM:FileDialog::ACCESS_USERDATA);
        if(DirAccess::make_dir_recursive_absolute("user://oficinas")!=OK&&!DirAccess::dir_exists_absolute("user://oficinas")){message("Não foi possível abrir a biblioteca.");return;}
        library_save_=writing;library_->set_file_mode(writing?FileDialog::FILE_MODE_SAVE_FILE:FileDialog::FILE_MODE_OPEN_FILE);
        library_->set_title(mode==2?(writing?"Exportar cópia .msl":"Importar cópia .msl — original preservado"):mode==1?(writing?"Salvar montagem":"Inserir montagem"):(writing?"Salvar oficina como":"Biblioteca de oficinas"));library_->set_current_dir(library_external_?OS::get_singleton()->get_system_dir(OS::SYSTEM_DIR_DOCUMENTS):String("user://oficinas"));library_->set_current_file(writing?"Minha oficina.msl":"");library_->popup_centered_ratio(.85);
    }
    void library_selected(const String& selected){if(library_mode_==3){auto from=FileAccess::open("user://benchmark-fase3.csv",FileAccess::READ);if(from.is_null()||from->get_length()>67108864){message("Relatório indisponível.");return;}auto raw=from->get_as_text();from->close();auto to=FileAccess::open(selected,FileAccess::WRITE);if(to.is_null()){message("Não foi possível exportar.");return;}to->store_string(raw);to->flush();bool ok=to->get_error()==OK;to->close();message(ok?"Relatório exportado.":"Falha de exportação.");return;}
        if(running_)return;bool uri=library_external_&&selected.begins_with("content://");String path=uri?selected:selected.simplify_path();
        if(!library_external_&&!path.begins_with("user://oficinas/")){message("Escolha um arquivo dentro da biblioteca.");return;}
        if(!uri&&!path.to_lower().ends_with(".msl")){if(library_save_)path+=".msl";else{message("Escolha um arquivo .msl.");return;}}
        if(library_external_){if(library_save_){if(uri)export_uri(path);else save(path);}else import_copy(path);}else if(library_mode_==1){if(library_save_)save_assembly(path);else load_assembly(path);}else if(library_save_)save(path);else load(path);
    }
    void export_uri(const String& uri){String raw=package();State checked;auto err=decode(raw,checked);if(!err.is_empty()){message(err);return;}if(!write_atomic("user://exportacao_pendente.msl",raw)){message("Falha ao preparar cópia local.");return;}auto file=FileAccess::open(uri,FileAccess::WRITE);if(file.is_null()){message("Destino indisponível; cópia local preservada.");return;}file->store_string(raw);file->flush();bool ok=file->get_error()==OK;file->close();message(ok?"Cópia exportada pelo seletor do sistema.":"Falha de exportação; cópia local preservada.");}
    void import_copy(const String& path){Ref<FileAccess> file=FileAccess::open(path,FileAccess::READ);if(file.is_null()||file->get_length()>67108864){message("Arquivo inválido.");return;}String raw=file->get_as_text();State next;auto err=decode(raw,next);if(!err.is_empty()){message(err);return;}String backup="user://importado_original_"+raw.sha256_text()+".msl";if(!FileAccess::file_exists(backup)&&!write_atomic(backup,raw)){message("Não foi possível preservar o original.");return;}checkpoint();model_->replace(std::move(next));rebuild();message("Cópia importada; campos não implementados preservados, original intacto.");}
    void save_assembly(const String& path){
        auto ids=group_.empty()?model_->connected(selected_):group_;auto state=model_->assembly(ids);if(state.parts.empty()){message("Selecione uma montagem.");return;}
        Dictionary world=encode_state();Array ps=world["parts"],ls=world["links"],parts,links;
        for(int i=0;i<ps.size();++i){Dictionary row=ps[i];if(std::find(ids.begin(),ids.end(),int(row["id"]))!=ids.end())parts.append(row);}
        for(int i=0;i<ls.size();++i){Dictionary row=ls[i];if(std::find(ids.begin(),ids.end(),int(row["a"]))!=ids.end()&&std::find(ids.begin(),ids.end(),int(row["b"]))!=ids.end())links.append(row);}
        Dictionary data;data["version"]=1;data["cpp_preview"]=true;data["parts"]=parts;data["links"]=links;
        message(write_atomic(path,envelope(data,"assembly"))?"Montagem salva.":"Falha ao salvar montagem.");
    }
    void load_assembly(const String& path){
        Ref<FileAccess> file=FileAccess::open(path,FileAccess::READ);if(file.is_null()||file->get_length()>67108864){message("Montagem inválida.");return;}
        Variant parsed=MSLSaveCodec::parse(file->get_as_text());if(parsed.get_type()!=Variant::DICTIONARY){message("Montagem inválida.");return;}Dictionary e=parsed;
        if(String(e.get("kind",""))!="assembly"){message("Escolha uma montagem.");return;}e["kind"]="world";
        State assembly;auto err=decode(JSON::stringify(e),assembly);if(!err.is_empty()||assembly.parts.empty()){message(err.is_empty()?"Montagem vazia.":err);return;}
        checkpoint();std::vector<int> inserted;auto p=assembly.parts.front().position;auto error=model_->insert_assembly(assembly,{focus_.x-p.x+2,0,focus_.z-p.z+2},inserted);
        if(!error.empty()){message(gs(error));return;}rebuild();select_group(inserted);message("Montagem inserida.");
    }
    void recovery_write(){
        if(!model_||!recovery_dirty_)return;String path="user://recovery_cpp_"+String::num_int64(recovery_slot_)+".msl";auto raw=running_&&has_before_?envelope(MSLSaveCodec::encode(before_)):package();State checked;if(!decode(raw,checked).is_empty())return;
        if(write_atomic(path,raw)){recovery_slot_=1-recovery_slot_;recovery_dirty_=false;}
    }
    void recovery_load(){
        String a="user://recovery_cpp_0.msl",b="user://recovery_cpp_1.msl";if(FileAccess::get_modified_time(b)>FileAccess::get_modified_time(a))std::swap(a,b);
        for(auto path:{a,b}){auto file=FileAccess::open(path,FileAccess::READ);if(file.is_null()||file->get_length()>67108864)continue;State next;auto err=decode(file->get_as_text(),next);if(!err.is_empty())continue;checkpoint();model_->replace(std::move(next));rebuild();message("Edição recuperada.");return;}message("Sem recuperação válida.");
    }
    void build_ropes(){
        for(auto& l:model_->state().links){
            if(l.kind!="physical_rope")continue;auto* a=visuals_.at(l.a).body;auto* b=visuals_.at(l.b).body;
            Vector3 start=a->get_global_position(),end=b->get_global_position();double distance=start.distance_to(end);if(distance<.05)continue;RopeGroup group;group.a=l.a;group.b=l.b;
            int n=l.rope_segments?l.rope_segments:std::clamp(int(std::ceil(distance/.6)),3,12);double length=std::max(distance,l.length);if(length>13.44||rope_bodies_.size()+size_t(n)>msl::app::cable_body_budget(model_->state().performance,OS::get_singleton()->get_name()=="Android")){message("Orçamento de cordas físicas atingido; corda ideal ativa.");continue;}
            Vector3 axis=(end-start).normalized(),sag=Vector3(0,-1,0)-axis*Vector3(0,-1,0).dot(axis);if(sag.length()<.01)sag=Vector3(1,0,0);else sag=sag.normalized();
            auto point=[&](int i,double h){double t=double(i)/n;return start.lerp(end,t)+sag*(4*t*(1-t)*h);};double lo=0,hi=length;
            for(int k=0;k<14;++k){double mid=(lo+hi)*.5,path=0;for(int i=1;i<=n;++i)path+=point(i-1,mid).distance_to(point(i,mid));if(path>length)hi=mid;else lo=mid;}
            double height=(lo+hi)*.5;RigidBody3D* prev=a;
            for(int i=0;i<=n;++i){
                RigidBody3D* next=b;auto from=point(i,height);
                if(i<n){
                    auto to=point(i+1,height),y=(to-from).normalized();double span=from.distance_to(to),radius=std::min(l.rope_radius,span*.2);
                    auto helper=std::abs(y.dot(Vector3(1,0,0)))<.95?Vector3(1,0,0):Vector3(0,0,1);auto x=helper.cross(y).normalized();
                    next=memnew(RigidBody3D);next->set_mass(std::max(.025,span*l.rope_density));next->set_gravity_scale(model_->state().gravity/9.8);next->set_collision_layer(8);next->set_collision_mask(l.self_collision?11:3);next->set_linear_damp(.8);next->set_angular_damp(.8);add_child(next);
                    next->set_global_transform(Transform3D(Basis(x,y,x.cross(y).normalized()),(from+to)*.5));
                    auto* col=memnew(CollisionShape3D);Ref<CapsuleShape3D> cap;cap.instantiate();cap->set_radius(radius);cap->set_height(span);col->set_shape(cap);next->add_child(col);
                    auto* mesh=memnew(MeshInstance3D);Ref<CapsuleMesh> visual;visual.instantiate();visual->set_radius(radius);visual->set_height(span);visual->set_radial_segments(8);visual->set_rings(3);mesh->set_mesh(visual);Ref<StandardMaterial3D> mat;mat.instantiate();mat->set_albedo(Color(.70,.61,.48));mesh->set_material_override(mat);next->add_child(mesh);
                    next->add_collision_exception_with(a);next->add_collision_exception_with(b);rope_bodies_.push_back(next);group.bodies.push_back(next);
                }
                auto* joint=memnew(PinJoint3D);add_child(joint);joint->set_global_position(from);joint->set_node_a(joint->get_path_to(prev));joint->set_node_b(joint->get_path_to(next));joint->set_exclude_nodes_from_collision(true);rope_joints_.push_back(joint);group.joints.push_back(joint);prev=next;
            }
            ropes_.push_back(std::move(group));
        }
    }
    std::vector<msl::app::PulleyGuide> guide_specs(int winch,std::vector<RigidBody3D*>* bodies=nullptr){std::vector<msl::app::PulleyGuide> result;for(auto& l:model_->state().links)if(l.kind=="winch_guide"&&l.a==winch&&visuals_.contains(l.b)){auto* body=visuals_.at(l.b).body;auto* part=model_->find(l.b);result.push_back({plain(body->get_global_position()),plain(body->get_global_basis().get_column(1)),std::min(part->dimensions.x,part->dimensions.z)*part->scale*.5,part->pulley_friction});if(bodies)bodies->push_back(body);}return result;}
    CableRuntime* cable(int a,int b){for(auto& c:cables_)if(c.a==a&&c.b==b)return &c;return nullptr;}
    void build_cables(){
        for(auto& l:model_->runtime().links){
            if(l.kind!="winch_cable"||!l.segmented)continue;auto* a=visuals_.at(l.a).body;auto* b=visuals_.at(l.b).body;auto* p=model_->find(l.a);
            Vector3 start=a->get_global_position(),end=b->get_global_position();double distance=start.distance_to(end);
            if(distance<.05||distance>12||rope_bodies_.size()+size_t(l.cable_nodes)>msl::app::cable_body_budget(model_->state().performance,OS::get_singleton()->get_name()=="Android")){message("Cabo segmentado fora do alcance; usando cabo ideal.");continue;}
            if(l.route_pending){l.runtime_length=std::clamp(distance,p->cable_min,p->cable_max);l.route_pending=false;}
            if(l.runtime_length<=0)l.runtime_length=l.length;
            int count=l.cable_nodes;auto axis=(end-start).normalized();auto sag=Vector3(0,-1,0)-axis*Vector3(0,-1,0).dot(axis);
            if(sag.length()<.01)sag=Vector3(1,0,0)-axis*Vector3(1,0,0).dot(axis);sag=sag.normalized();
            auto point=[&](int i,double h){double t=double(i)/(count+1);return start.lerp(end,t)+sag*(4*t*(1-t)*h);};
            double lo=0,hi=std::min(3.,l.runtime_length*.5);
            for(int k=0;k<16;++k){double mid=(lo+hi)*.5,path=0;for(int i=1;i<=count+1;++i)path+=point(i-1,mid).distance_to(point(i,mid));if(path>l.runtime_length)hi=mid;else lo=mid;}
            CableRuntime row;row.a=l.a;row.b=l.b;double radius=std::min(l.cable_radius,distance/(count+1)*.4);
            for(int i=1;i<=count;++i){auto* node=memnew(RigidBody3D);node->set_mass(.30);node->set_gravity_scale(model_->state().gravity/9.8);node->set_collision_layer(8);node->set_collision_mask(3);node->set_linear_damp(1.8);node->set_use_continuous_collision_detection(true);add_child(node);node->set_global_position(point(i,(lo+hi)*.5));
                auto* col=memnew(CollisionShape3D);Ref<SphereShape3D> sphere;sphere.instantiate();sphere->set_radius(radius);col->set_shape(sphere);node->add_child(col);
                node->add_collision_exception_with(a);node->add_collision_exception_with(b);row.nodes.push_back(node);rope_bodies_.push_back(node);}
            cables_.push_back(std::move(row));
        }
    }
    void remove_constraints(int id){
        for(auto it=joints_.begin();it!=joints_.end();){if(it->a==id||it->b==id){remove_child(it->node);it->node->queue_free();it=joints_.erase(it);}else ++it;}
        for(auto it=ropes_.begin();it!=ropes_.end();){if(it->a==id||it->b==id){for(auto* j:it->joints){std::erase(rope_joints_,j);remove_child(j);j->queue_free();}for(auto* b:it->bodies){std::erase(rope_bodies_,b);remove_child(b);b->queue_free();}it=ropes_.erase(it);}else ++it;}
        for(auto it=cables_.begin();it!=cables_.end();){if(it->a==id||it->b==id){for(auto* b:it->nodes){std::erase(rope_bodies_,b);remove_child(b);b->queue_free();}it=cables_.erase(it);}else ++it;}
        std::erase_if(held_,[&](auto& x){return x.first==id||x.second==id;});
    }
    void build_joints(){
        clear_joints();
        for(auto& l:model_->state().links){
            if(!msl::app::physical_joint(l.kind))continue;
            auto* a=visuals_.at(l.a).body;auto* b=visuals_.at(l.b).body;
            auto& cfg=l.joint;Joint3D* j=nullptr;
            if(l.kind=="weld"||l.kind=="universal")j=memnew(Generic6DOFJoint3D);
            else if(l.kind=="hinge"||l.kind=="servo_joint")j=memnew(HingeJoint3D);
            else if(l.kind=="pin")j=memnew(PinJoint3D);
            else j=memnew(SliderJoint3D);
            add_child(j);Vector3 position=(a->get_global_position()+b->get_global_position())*.5;Basis basis;
            if(cfg.custom||l.kind=="suspension"){
                Vector3 direction=l.kind=="suspension"?-a->get_global_basis().get_column(1).normalized():a->get_global_basis().get_column(cfg.axis).normalized();
                Vector3 helper=std::abs(direction.dot(Vector3(0,1,0)))<.95?Vector3(0,1,0):Vector3(0,0,1);
                position=l.kind=="suspension"?b->get_global_position():a->to_global(v(cfg.pivot));
                if(l.kind=="slider"||l.kind=="suspension"){auto z=direction.cross(helper).normalized();basis=Basis(direction,z.cross(direction).normalized(),z);}
                else{auto x=helper.cross(direction).normalized();basis=Basis(x,direction.cross(x).normalized(),direction);}
            }
            if(l.kind=="servo_joint"){auto axis=a->get_global_basis().get_column(1).normalized();auto x=a->get_global_basis().get_column(0).normalized();basis=Basis(x,axis.cross(x).normalized(),axis);position=a->get_global_position()+axis*model_->find(l.a)->dimensions.y*.5;}
            j->set_global_transform(Transform3D(basis,position));j->set_node_a(j->get_path_to(a));j->set_node_b(j->get_path_to(b));j->set_exclude_nodes_from_collision(cfg.exclude_collision);
            if(auto* weld=Object::cast_to<Generic6DOFJoint3D>(j)){
                for(auto param:{Generic6DOFJoint3D::PARAM_LINEAR_LOWER_LIMIT,Generic6DOFJoint3D::PARAM_LINEAR_UPPER_LIMIT,Generic6DOFJoint3D::PARAM_ANGULAR_LOWER_LIMIT,Generic6DOFJoint3D::PARAM_ANGULAR_UPPER_LIMIT}){weld->set_param_x(param,0);weld->set_param_y(param,0);weld->set_param_z(param,0);}
                for(auto flag:{Generic6DOFJoint3D::FLAG_ENABLE_LINEAR_LIMIT,Generic6DOFJoint3D::FLAG_ENABLE_ANGULAR_LIMIT}){weld->set_flag_x(flag,true);weld->set_flag_y(flag,true);weld->set_flag_z(flag,true);}
                if(l.kind=="universal"){weld->set_flag_x(Generic6DOFJoint3D::FLAG_ENABLE_ANGULAR_LIMIT,false);weld->set_flag_y(Generic6DOFJoint3D::FLAG_ENABLE_ANGULAR_LIMIT,false);}
            }else if(auto* hinge=Object::cast_to<HingeJoint3D>(j)){
                hinge->set_flag(HingeJoint3D::FLAG_USE_LIMIT,cfg.limited);hinge->set_param(HingeJoint3D::PARAM_LIMIT_LOWER,cfg.lower*.017453292519943);hinge->set_param(HingeJoint3D::PARAM_LIMIT_UPPER,cfg.upper*.017453292519943);
            }else if(auto* slider=Object::cast_to<SliderJoint3D>(j)){
                if(l.kind=="suspension"){
                    auto* part=model_->find(l.a);double current=(b->get_global_position()-a->get_global_position()).dot(basis.get_column(0));
                    slider->set_param(SliderJoint3D::PARAM_LINEAR_LIMIT_LOWER,std::max(.12,l.length-part->suspension_travel)-current);
                    slider->set_param(SliderJoint3D::PARAM_LINEAR_LIMIT_UPPER,l.length+part->suspension_travel-current);
                    slider->set_param(SliderJoint3D::PARAM_ANGULAR_LIMIT_LOWER,0);slider->set_param(SliderJoint3D::PARAM_ANGULAR_LIMIT_UPPER,0);
                }else{
                    slider->set_param(SliderJoint3D::PARAM_LINEAR_LIMIT_LOWER,cfg.limited?cfg.lower:1);
                    slider->set_param(SliderJoint3D::PARAM_LINEAR_LIMIT_UPPER,cfg.limited?cfg.upper:-1);
                }
            }
            joints_.push_back({j,l.a,l.b,l.kind,a->to_local(position),b->to_local(position),(l.kind=="servo_joint"?b->get_global_basis().inverse().xform(basis.get_column(0)):a->get_global_basis().inverse().xform(basis.get_column(0))),0});
        }
        build_ropes();build_cables();
    }
    void check_joint_strain(){
        auto& links=model_->runtime().links;
        for(size_t i=joints_.size();i>0;--i){
            auto& j=joints_[i-1];auto it=std::find_if(links.begin(),links.end(),[&](const auto& l){return l.a==j.a&&l.b==j.b&&l.kind==j.kind;});
            if(it==links.end()||!it->joint.breakable)continue;
            auto* a=visuals_.at(j.a).body;auto* b=visuals_.at(j.b).body;
            Vector3 sep=b->to_global(j.anchor_b)-a->to_global(j.anchor_a);
            if(j.kind=="slider"||j.kind=="suspension"){auto axis=a->get_global_basis().xform(j.axis_a).normalized();sep-=axis*sep.dot(axis);}
            j.ticks=sep.length()>it->joint.break_distance?j.ticks+1:0;
            if(j.ticks>=3||a->impact>=it->joint.break_impulse||b->impact>=it->joint.break_impulse){remove_child(j.node);j.node->queue_free();links.erase(it);joints_.erase(joints_.begin()+i-1);message("Junta rompida por esforço ou impacto.");}
        }
    }
    void toggle(){
        clear_part_batches();finish_gizmo(false);if(touch_overlay_)touch_overlay_->release();touch_edit_=false;if(!running_){if(!has_before_&&!model_->state().life.survival){before_=model_->state();has_before_=true;}running_=true;placing_=linking_=false;hide_ghost();draw_gizmo();terrain_tool_=0;pending_tap_=false;if(simulation_dirty_){build_joints();simulation_dirty_=false;}for(auto* b:rope_bodies_)b->set_freeze_enabled(false);for(auto& p:model_->state().parts)visuals_.at(p.id).body->set_freeze_enabled(p.anchored);play_->set_text("Pausar");message("Simulação em C++; Reset retorna ao estado inicial.");}
        else{running_=false;for(auto* b:rope_bodies_)b->set_freeze_enabled(true);for(auto& [id,x]:visuals_)x.body->set_freeze_enabled(true);play_->set_text("Simular");message("Pausado.");}update_touch_overlay();
    }
    void force_link(msl::app::Link& l,double dt){
        if(l.kind=="servo_joint"){auto* p=model_->find(l.a);if(!p->enabled||p->power<=0)return;auto* a=visuals_.at(l.a).body;auto* b=visuals_.at(l.b).body;auto it=std::find_if(joints_.begin(),joints_.end(),[&](auto& j){return j.kind=="servo_joint"&&j.a==l.a&&j.b==l.b;});if(it==joints_.end())return;auto axis=a->get_global_basis().get_column(1).normalized(),ref=a->get_global_basis().get_column(0).normalized(),target=b->get_global_basis().xform(it->axis_a);target=(target-axis*target.dot(axis)).normalized();double angle=std::atan2(axis.dot(ref.cross(target)),ref.dot(target)),error=std::remainder(p->live_input*p->servo_range*.01745329252-angle,6.28318530718),rel=(b->get_angular_velocity()-a->get_angular_velocity()).dot(axis),limit=p->servo_torque*std::clamp(p->power,0.,1.);double torque=std::clamp(error*24-rel*3,-limit,limit);p->sensor_value=angle;if(!a->is_freeze_enabled())a->apply_torque(-axis*torque);if(!b->is_freeze_enabled())b->apply_torque(axis*torque);return;}
        if(l.kind=="physical_rope"&&std::any_of(ropes_.begin(),ropes_.end(),[&](auto& r){return r.a==l.a&&r.b==l.b;}))return;
        if(l.kind!="physical_rope"&&l.kind!="fluid_actuator"&&l.kind!="spring"&&l.kind!="rope"&&l.kind!="damper"&&l.kind!="suspension"&&l.kind!="actuator"&&l.kind!="linear_drive"&&l.kind!="winch_cable")return;
        auto& a=visuals_.at(l.a);auto& b=visuals_.at(l.b);auto* p=model_->find(l.a);auto d=b.body->get_position()-a.body->get_position();double len=d.length();if(len<.001)return;auto axis=d/len;
        if(l.kind=="suspension"){axis=-a.body->get_global_basis().get_column(1).normalized();len=d.dot(axis);}
        if(l.kind=="linear_drive"){axis=a.body->get_global_basis().get_column(2).normalized();len=d.dot(axis);}
        double relative=(b.body->get_linear_velocity()-a.body->get_linear_velocity()).dot(axis);
        double force=0;
        if(l.kind=="fluid_actuator"){double lim=p->enabled&&p->pressure>.01?std::min(p->thrust,p->pressure*1000*p->area):0.;force=std::clamp((l.length+p->extension-len)*((p->kind=="hydraulic"||p->kind=="double_cylinder")?350.:120.)-relative*8,-lim,lim);p->measured_force=std::abs(force);}
        else if(l.kind=="actuator"||l.kind=="linear_drive"){double limit=l.kind=="actuator"?p->thrust*std::clamp(p->power,0.,1.):std::min(500.,p->torque/std::max(.05,p->crank_radius));force=p->enabled?std::clamp((l.length+p->mechanism_position-len)*250-relative*8,-limit,limit):0;}
        else if(l.kind=="winch_cable"){
            if(l.cable_failed)return;
            std::vector<RigidBody3D*> route{a.body};auto* segmented=cable(l.a,l.b);
            if(segmented)route.insert(route.end(),segmented->nodes.begin(),segmented->nodes.end());
            std::vector<msl::app::PulleyGuide> guides;if(!segmented)guides=guide_specs(l.a,&route);route.push_back(b.body);
            auto geometry=msl::app::routed_cable(plain(a.body->get_global_position()),plain(b.body->get_global_position()),guides);p->guide_fallback=!geometry.tangent;
            auto start_at=[&](size_t i){return !segmented&&i>0?v(geometry.contacts[i-1].exit):route[i]->get_global_position();};auto end_at=[&](size_t i){return !segmented&&i+1<route.size()?v(geometry.contacts[i-1].entry):route[i]->get_global_position();};
            double actual=segmented?0:geometry.length,rate=0;for(size_t i=1;i<route.size();++i){auto delta=end_at(i)-start_at(i-1);if(segmented)actual+=delta.length();rate+=(route[i]->get_linear_velocity()-route[i-1]->get_linear_velocity()).dot(delta.normalized());}
            double drum=p->drum_radius*p->scale,motor_limit=std::min(p->cable_strength,p->torque/std::max(.03,drum));bool powered=p->enabled&&std::abs(p->rpm)>.1&&motor_limit>0;
            if(l.route_pending){l.runtime_length=std::clamp(actual,p->cable_min,p->cable_max);l.route_pending=false;}
            if(l.runtime_length<=0)l.runtime_length=l.length;
            l.runtime_length=msl::app::reel_length(l.runtime_length,actual,powered?p->rpm:0,powered?p->torque:0,drum,p->cable_strength,p->measured_force,p->cable_brake,p->cable_min,p->cable_max,dt);
            double limit=p->cable_brake?p->cable_strength:powered?motor_limit:0.,maximum=0;
            double demand=msl::app::cable_demand(actual,l.runtime_length,rate);if(l.cable_breakable&&demand>p->cable_strength){l.cable_failed=true;return;}
            double common=std::min(demand,limit);if(actual<=l.runtime_length)common=0;
            double span=l.runtime_length/(route.size()-1);
            auto tensions=msl::app::span_tensions(common,guides,geometry,p->rpm>=0);
            for(size_t i=1;i<route.size();++i){auto from=start_at(i-1),to=end_at(i),diff=to-from,dir=diff.normalized();double speed=(route[i]->get_linear_velocity()-route[i-1]->get_linear_velocity()).dot(dir);
                if(segmented&&l.cable_breakable&&msl::app::cable_demand(diff.length(),span,speed)>p->cable_strength){l.cable_failed=true;return;}
                double tension=segmented?msl::app::cable_tension(diff.length(),span,speed,limit):tensions[i-1];maximum=std::max(maximum,tension);
                if(!route[i-1]->is_freeze_enabled())route[i-1]->apply_force(dir*tension,from-route[i-1]->get_global_position());if(!route[i]->is_freeze_enabled())route[i]->apply_force(-dir*tension,to-route[i]->get_global_position());}
            if(segmented)segmented->tension=maximum;p->measured_force=maximum;p->measured_load=std::clamp(maximum*drum/std::max(.01,p->torque),0.,1.);return;
        }
        else if(l.kind=="suspension"){force=p->enabled?msl::app::spring_force(len,l.length,relative,p->spring_rate,p->damping,p->suspension_force):0;p->measured_force=std::abs(force);p->mechanism_position=std::clamp(len-l.length,-p->suspension_travel,p->suspension_travel);}
        else if(l.kind=="damper")force=std::clamp(-relative*p->damping,-250.,250.);
        else force=msl::app::spring_force(len,l.length,relative,l.kind=="spring"?p->spring_rate:100,l.kind=="spring"?p->damping:6,250,l.kind=="rope"||l.kind=="physical_rope"||p->kind=="tensioner");
        if(!a.body->is_freeze_enabled())a.body->apply_central_force(-axis*force);
        if(!b.body->is_freeze_enabled())b.body->apply_central_force(axis*force);
    }
    void spawn_debris(Vector3 pos,Vector3 velocity,Color color){
        for(int i=0;i<3&&debris_.size()<24;++i){auto* body=memnew(RigidBody3D);body->set_mass(.18);body->set_collision_layer(8);body->set_collision_mask(2);add_child(body);body->set_position(pos+Vector3(.1*i,.1,0));body->set_linear_velocity(velocity+Vector3(i-1,1.5,.3));
            auto* col=memnew(CollisionShape3D);Ref<BoxShape3D> shape;shape.instantiate();shape->set_size(Vector3(.16,.16,.16));col->set_shape(shape);body->add_child(col);
            auto* mesh=memnew(MeshInstance3D);Ref<BoxMesh> box;box.instantiate();box->set_size(Vector3(.16,.16,.16));mesh->set_mesh(box);Ref<StandardMaterial3D> material;material.instantiate();material->set_albedo(color);mesh->set_material_override(material);body->add_child(mesh);debris_.push_back({body,6});}
    }
    void consume_impacts(double dt){
        auto& state=model_->runtime();std::vector<int> dead;std::map<std::string,double> damage;
        for(auto& p:state.parts){auto* body=visuals_.at(p.id).body;double impulse=body->impact;body->impact=0;if(state.destruction&&(!state.life.enabled||state.life.rules.machine_damage)&&impulse>0){p.health=std::max(0.,p.health-std::max(0.,impulse-std::max(8.,p.mass*2.5))*.65);if(p.health<=0)dead.push_back(p.id);if(!body->scenery_id.is_empty())damage[str(body->scenery_id)]=std::max(damage[str(body->scenery_id)],impulse/90.);}body->scenery_id=String();}
        if(!dead.empty()){clear_part_batches();for(int id:dead){remove_constraints(id);auto* body=visuals_.at(id).body;spawn_debris(body->get_position(),body->get_linear_velocity(),visuals_.at(id).material->get_albedo());remove_child(body);body->queue_free();visuals_.erase(id);model_->erase(id);if(selected_==id)selected_=0;if(origin_==id)origin_=0;if(camera_part_==id)camera_part_=0;std::erase(group_,id);}message("Peça rompida por impacto.");}
        for(auto& [key,amount]:damage){auto& current=state.terrain.scenery_damage[key];current=std::min(1.,current+amount);}
        if(!damage.empty()){distant_scenery_dirty_=true;for(auto& [key,bodies]:scenery_)for(auto it=bodies.begin();it!=bodies.end();){auto* body=*it;auto id=str(String(body->get_meta("scenery_id")));auto damage=state.terrain.scenery_damage.find(id);if(damage==state.terrain.scenery_damage.end()||damage->second<1){++it;continue;}spawn_debris(body->get_position(),Vector3(),Color(.5,.48,.42));terrain_root_->remove_child(body);body->queue_free();it=bodies.erase(it);}}
        for(auto it=debris_.begin();it!=debris_.end();){it->second-=dt;if(it->second>0){++it;continue;}remove_child(it->first);it->first->queue_free();it=debris_.erase(it);}
    }
    void release_rock(msl::app::VoxelKey key){
        auto& state=model_->runtime();Vector3 position(25+2*key[0],-7+2*key[1],25+2*key[2]);for(auto chunk:msl::app::affected_mine_chunks(key))install_mine(chunk);
        if(state.mining_drop&&state.parts.size()<Model::max_parts){int id=model_->add("rubble",plain(position));if(id){auto* p=model_->find(id);p->scale=2.5;p->anchored=false;build_part(*p);visuals_.at(id).body->set_freeze_enabled(!running_);return;}}
        spawn_debris(position,Vector3(),Color(.46,.45,.42));
    }
    void geology_tick(double dt){
        auto& state=model_->runtime();if(state.terrain.mode!=4||!state.geological_stability)return;geology_clock_+=dt;if(geology_clock_<.5)return;geology_clock_=0;auto fallen=msl::app::collapse(state.terrain,3);for(auto key:fallen)release_rock(key);
    }
    void specialized_tick(double dt){
        auto& state=model_->runtime();auto& parts=state.parts;
        auto attached=[&](int id){return std::any_of(state.links.begin(),state.links.end(),[&](auto& l){return (l.a==id||l.b==id)&&(msl::app::physical_joint(l.kind)||l.kind=="physical_rope"||l.kind=="winch_cable");});};
        for(auto& p:parts){auto* body=visuals_.at(p.id).body;
            if(p.kind=="gripper"){
                if(!p.enabled||p.power<=0||p.live_input<.5){held_.erase(p.id);continue;}
                Vector3 target=body->get_position()-body->get_basis().get_column(1).normalized()*p.grip_reach*.6;int id=held_[p.id];if(!id){
                    double distance=p.grip_reach;for(auto& other:parts){if(other.id==p.id||other.anchored||other.mass>p.cargo_limit||attached(other.id)||std::any_of(held_.begin(),held_.end(),[&](auto& row){return row.first!=p.id&&row.second==other.id;}))continue;double d=visuals_.at(other.id).body->get_position().distance_to(target);if(d<distance){distance=d;id=other.id;}}held_[p.id]=id;
                }
                if(id&&visuals_.contains(id)){auto* other=visuals_.at(id).body;auto delta=target-other->get_position();if(delta.length()>p.grip_reach*2){held_.erase(p.id);continue;}auto force=(delta*120-(other->get_linear_velocity()-body->get_linear_velocity())*8).limit_length(p.grip_force*std::clamp(p.power,0.,1.));other->apply_central_force(force);if(!p.anchored)body->apply_central_force(-force);}
            }else if(p.kind=="conveyor"&&p.enabled&&p.torque>0){
                auto axis=body->get_basis().get_column(2).normalized();std::vector<RigidBody3D*> cargo;
                for(auto& q:parts)if(q.id!=p.id&&!q.anchored){auto* other=visuals_.at(q.id).body;auto pos=body->to_local(other->get_position());if(std::abs(pos.x)<p.dimensions.x*p.scale*.5&&std::abs(pos.z)<p.dimensions.z*p.scale*.5&&pos.y>0&&pos.y<p.dimensions.y*p.scale*.5+q.dimensions.y*q.scale*.65+.2)cargo.push_back(other);}
                double limit=p.torque/std::max(.1,double(cargo.size())*.2),used=0;for(auto* other:cargo){auto force=axis*std::clamp((p.rpm*.025-(other->get_linear_velocity()-body->get_linear_velocity()).dot(axis))*20,-limit,limit);other->apply_central_force(force);used+=force.length()*.2;if(!p.anchored)body->apply_central_force(-force);}p.measured_load=std::clamp(used/std::max(.001,p.torque),0.,1.);
            }else if(p.kind=="water_pump"&&p.enabled&&p.rpm>.1&&p.torque>0&&state.terrain.mode==4){
                int intake=0,outlet=0;for(auto& l:state.links)if(l.a==p.id){if(l.kind=="water_intake")intake=l.b;if(l.kind=="water_outlet")outlet=l.b;}if(!intake||!outlet)continue;
                auto a=visuals_.at(intake).body->get_position(),b=visuals_.at(outlet).body->get_position();if(a.distance_to(body->get_position())>50||b.distance_to(body->get_position())>50)continue;
                auto water=msl::app::sample_water(state.terrain,a.x,a.y,a.z);if(!water.present||a.y>water.height)continue;double head=std::max(.5,b.y-water.height+.5);if(head>p.pump_head)continue;
                double rate=std::min(p.pump_rate*std::clamp(p.rpm/120.,0.,2.),p.torque*p.rpm*.104719755*.65/(1000*std::max(.1,state.gravity)*head));
                p.measured_force=msl::app::transfer_water(state.terrain,a.x,a.y,a.z,b.x,b.y,b.z,rate*dt)/std::max(dt,.001);p.measured_load=std::clamp(p.measured_force*1000*std::max(.1,state.gravity)*head/std::max(.001,p.torque*p.rpm*.104719755*.65),0.,1.);
            }
        }
        drill_clock_+=dt;if(drill_clock_<.25||state.terrain.mode!=4)return;double elapsed=drill_clock_;drill_clock_=0;int processed=0;
        for(auto& p:parts){if(p.kind!="drill"||!p.enabled||std::abs(p.rpm)<5||p.torque<.5||processed++>=2)continue;auto* body=visuals_.at(p.id).body;auto axis=-body->get_basis().get_column(1).normalized(),from=body->get_position()+axis*.4*p.scale;
            auto query=PhysicsRayQueryParameters3D::create(from,from+axis*1.2*p.scale,2);Dictionary hit=get_world_3d()->get_direct_space_state()->intersect_ray(query);if(hit.is_empty())continue;
            Vector3 pos=hit["position"],normal=hit["normal"],cell=pos-normal*.08;double amount=p.drill_rate*elapsed*std::clamp(std::abs(p.rpm)/120.,.1,2.)*std::clamp(p.torque/20.,.1,1.);
            msl::app::VoxelKey key{int(std::floor((cell.x-24)/2)),int(std::floor((cell.y+8)/2)),int(std::floor((cell.z-24)/2))};
            if(msl::app::occupied(state.terrain,key)&&key[1]>0){auto& progress=drill_progress_[key];progress+=amount;if(progress>=1&&model_->mine_into_machine(p.id,key)){drill_progress_.erase(key);release_rock(key);recovery_dirty_=true;break;}else progress=std::min(1.,progress);}
            else{invalidate_terrain();auto keys=msl::app::sculpt(state.terrain,pos.x,pos.z,p.drill_radius,-amount);if(!keys.empty())install_tiles(keys);}
        }
    }
    void test_check(const char* title,bool pass){UtilityFunctions::print(String("NATIVE APP ")+title+": "+(pass?"PASS":"FAIL"));test_ok_=test_ok_&&pass;}
    void start_physics_test(){
        model_->clear();auto create=[&](const char* kind,Vec position,bool fixed=true){int id=model_->add(kind,position);model_->find(id)->anchored=fixed;return id;};
        int battery=create("battery",{-9,5,0});test_motor_=create("motor",{-7,5,0});test_winch_=create("winch",{-5,5,0});test_hook_=create("hook",{-3,5,0},false);
        auto join=[&](int a,int b,const char* kind,double length=1){return model_->connect(a,b,kind,length).empty();};
        bool ok=join(battery,test_motor_,"wire")&&join(test_motor_,test_winch_,"shaft")&&join(test_winch_,test_hook_,"winch_cable",3);model_->find(test_motor_)->target_rpm=30;auto& cable=model_->runtime().links.back();cable.segmented=true;cable.cable_nodes=5;
        int frame=create("block",{0,5,0});test_wheel_=create("wheel",{0,5,1},false);int wheel_motor=create("motor",{0,5,-2});ok=join(battery,wheel_motor,"wire")&&join(wheel_motor,test_wheel_,"shaft")&&join(frame,test_wheel_,"hinge")&&ok;
        test_servo_=create("servo",{5,5,0});int arm=create("beam",{5,5.4,1},false);ok=join(battery,test_servo_,"wire")&&join(test_servo_,arm,"servo_joint")&&ok;
        int res=create("reservoir",{9,5,-2}),pump=create("pump",{11,5,-2}),valve=create("valve",{13,5,-2});test_cylinder_=create("hydraulic",{11,5,0});int cargo=create("block",{11,5,1.5},false);
        ok=join(battery,pump,"wire")&&join(res,pump,"hose")&&join(pump,valve,"hose")&&join(valve,test_cylinder_,"hose")&&join(test_cylinder_,cargo,"fluid_actuator",1.5)&&ok;
        test_check("PHYSICS SETUP",ok);if(!ok){finish_test(false);return;}rebuild();toggle();physics_test_=true;test_ticks_=0;
        test_cable_node_=cables_.empty()||cables_[0].nodes.empty()?nullptr:cables_[0].nodes[0];test_other_joint_=nullptr;for(auto& j:joints_)if(j.kind=="hinge")test_other_joint_=j.node;
    }
    void finish_test(bool ok){physics_test_=false;UtilityFunctions::print(ok?"NATIVE APP RESULT: PASS":"NATIVE APP RESULT: FAIL");get_tree()->quit(ok?0:1);}
    void physics_test_tick(){
        if(!physics_test_)return;++test_ticks_;
        if(test_ticks_==60){auto& state=model_->runtime();auto it=std::find_if(state.links.begin(),state.links.end(),[&](auto& l){return l.kind=="winch_cable"&&l.a==test_winch_;});test_check("REEL TICKS",it!=state.links.end()&&it->runtime_length<2.99&&it->runtime_length>=model_->find(test_winch_)->cable_min);test_check("CABLE FORCE LIMIT",model_->find(test_winch_)->measured_force<=model_->find(test_winch_)->cable_strength+1e-6);toggle();bool paused=!running_&&test_cable_node_&&test_cable_node_->is_freeze_enabled();toggle();test_check("PAUSE RESUME",paused&&running_&&cables_.size()==1&&cables_[0].nodes[0]==test_cable_node_&&!test_cable_node_->is_freeze_enabled());}
        if(test_ticks_==120){auto* wheel=model_->find(test_wheel_);auto* servo=model_->find(test_servo_);auto* cylinder=model_->find(test_cylinder_);test_check("WHEEL PHYSICS",wheel&&std::isfinite(wheel->actual_rpm)&&std::abs(wheel->actual_rpm)>1);test_check("SERVO PHYSICS",servo&&std::isfinite(servo->sensor_value)&&std::abs(servo->sensor_value)>.01);test_check("HYDRAULIC PHYSICS",cylinder&&cylinder->pressure>0&&cylinder->extension>0);toggle();remove_constraints(test_hook_);auto* body=visuals_.at(test_hook_).body;remove_child(body);body->queue_free();visuals_.erase(test_hook_);model_->erase(test_hook_);test_check("SELECTIVE CLEANUP",cables_.empty()&&rope_bodies_.empty()&&test_other_joint_&&std::any_of(joints_.begin(),joints_.end(),[&](auto& j){return j.node==test_other_joint_;}));finish_test(test_ok_);}
    }
    void self_test(){
        bool ok=true;
        auto check=[&](const char* title,bool pass){UtilityFunctions::print(String("NATIVE APP ")+title+": "+(pass?"PASS":"FAIL"));ok=ok&&pass;};
        demo();std::array<double,8> ch{};bool stepped=model_->step(1./60,ch);
        UtilityFunctions::print("NATIVE APP RPM: ",model_->find(4)->rpm);
        check("TRANSMISSION",stepped&&std::abs(model_->find(4)->rpm+60)<.001);
        State next;String raw=package();String err=decode(raw,next);UtilityFunctions::print("NATIVE APP SAVE DETAIL: ",err);
        check("SAVE",err.is_empty()&&next.parts.size()==4&&next.links.size()==3);
        check("CORRUPTION",!decode(raw.replace("MechanicalSandbox-Livre","Invalido"),next).is_empty()&&next.parts.size()==4);
        check("SCENE",visuals_.size()==4&&camera_&&catalog_&&inspection_);
        model_->runtime().terrain.mode=4;auto edited=msl::app::sculpt(model_->runtime().terrain,0,0,4,-1);bool carved=msl::app::carve(model_->runtime().terrain,{3,3,5});rebuild_terrain();
        State terrain;err=decode(package(),terrain);UtilityFunctions::print("NATIVE APP TERRAIN DETAIL: ",err);
        check("TERRAIN",!terrain_tiles_.empty()&&terrain_tiles_.size()<=64&&mine_tiles_.size()==18&&!edited.empty()&&carved&&err.is_empty()&&terrain.terrain.edits.size()>0&&terrain.terrain.removed.size()==1);
        int frame=model_->add("block",{0,4,0}),wheel=model_->add("wheel",{1,4,0});build_part(*model_->find(frame));build_part(*model_->find(wheel));auto joint_err=model_->connect(frame,wheel,"hinge");build_joints();
        State joints;err=decode(package(),joints);UtilityFunctions::print("NATIVE APP JOINT DETAIL: ",err);
        check("JOINT",joint_err.empty()&&joints_.size()==1&&err.is_empty()&&joints.links.back().kind=="hinge");clear_joints();
        auto& water=model_->runtime().terrain;water.water.enabled=true;water.water.underground=true;
        double added=msl::app::add_water(water,1,0,1,4);bool water_ok=model_->water_step(.1);refresh_water_mesh();State wet;err=decode(package(),wet);UtilityFunctions::print("NATIVE APP WATER DETAIL: ",err);
        check("WATER",added==4&&water_ok&&err.is_empty()&&std::abs(msl::app::water_volume(wet.terrain)-4)<1e-7&&dynamic_water_&&!last_water_mesh_.empty());
        model_->clear();rebuild();for(auto& spec:msl::app::catalog()){int id=model_->add(spec.kind,{double(model_->state().parts.size()%10)*2,2,0});build_part(*model_->find(id));}
        check("CATALOG",visuals_.size()==msl::app::catalog().size()&&std::all_of(visuals_.begin(),visuals_.end(),[](auto& row){return row.second.mesh&&row.second.body->get_child_count()>=2;}));State complete;err=decode(package(),complete);check("CATALOG SAVE",err.is_empty()&&complete.parts.size()==msl::app::catalog().size());bool belt_ok=false;for(auto& [id,visual]:visuals_)if(model_->find(id)->kind=="track")belt_ok=visual.belt.is_valid()&&visual.belt->get_instance_count()==24;check("BELT INSTANCING",belt_ok);check("PHASE II CATALOG",catalog_indices_.size()==msl::app::catalog().size()&&panels_.size()==8&&form_dialog_);category_->select(2);filter_category(2);check("CATEGORY FILTER",!catalog_indices_.empty()&&catalog_indices_.size()<msl::app::catalog().size());category_->select(0);filter_category(0);filter_catalog("battery");check("SEARCH FILTER",catalog_indices_.size()==1);filter_catalog("");check("CLEAR SEARCH",catalog_indices_.size()==msl::app::catalog().size());{DirAccess::make_dir_recursive_absolute("user://oficinas");String name="__msl_phase2_fixture__.msl",path="user://oficinas/"+name;auto file=FileAccess::open(path,FileAccess::WRITE);bool ok=file.is_valid();if(ok){file->store_string(package());file->close();filter_library("__msl_phase2_fixture__");ok=library_paths_.size()==1&&library_preview_->valid&&library_preview_->data.parts.size()==msl::app::catalog().size()&&library_path_==path;DirAccess::remove_absolute(path);}check("LIBRARY PREVIEW",ok);filter_library("");}show_panel(1);check("PANEL NAVIGATION",panels_[1]->is_visible()&&!panels_[0]->is_visible());show_panel(0);model_->runtime().touch_enabled=true;touch_edit_=true;update_touch_overlay();touch_overlay_->set_size(Vector2(900,320));touch_overlay_->editing=false;auto left=touch_overlay_->center(0),right=touch_overlay_->center(1);bool touch_ok=touch_overlay_->begin(10,left)&&touch_overlay_->begin(11,right);touch_overlay_->move(10,left+Vector2(touch_overlay_->radius(0),0));touch_overlay_->move(11,right-Vector2(0,touch_overlay_->radius(1)));check("MULTITOUCH",touch_ok&&channels_[0]>.99&&channels_[3]>.99);touch_overlay_->end(10);check("INDEPENDENT RELEASE",std::abs(channels_[0])<.01&&channels_[3]>.99);touch_overlay_->release();touch_edit_=false;model_->runtime().touch_enabled=false;update_touch_overlay();
        model_->clear();auto& wide=model_->runtime().terrain;wide.mode=4;wide.wide=true;rebuild();State larger;err=decode(package(),larger);check("WIDE",err.is_empty()&&larger.terrain.wide&&terrain_tiles_.size()>0&&terrain_tiles_.size()<256);{auto& env=model_->runtime().terrain;auto changed=msl::app::sculpt(env,145,145,4,-2);int remote=model_->add("block",{145,msl::app::surface_height(env,145,145)+2,145});build_part(*model_->find(remote));stream_terrain();bool supported=terrain_tiles_.contains({144,144});remove_child(visuals_.at(remote).body);visuals_.at(remote).body->queue_free();visuals_.erase(remote);model_->erase(remote);stream_terrain();double height=msl::app::surface_height(env,145,145);State persisted;auto error=decode(package(),persisted);check("REMOTE SUPPORT",supported&&!terrain_tiles_.contains({144,144}));check("UNLOADED EDIT",!changed.empty()&&error.is_empty()&&std::abs(msl::app::surface_height(persisted.terrain,145,145)-height)<1e-8);}
        check("ASSEMBLY",model_->insert_assembly(complete,{0,0,1},group_).empty()&&group_.size()==msl::app::catalog().size());
        model_->clear();int edit_id=model_->add("block",{0,2,0});rebuild();select(edit_id);edit_apply({1,0,0},{},1);check("EDITOR TRANSFORM",model_->find(edit_id)&&model_->find(edit_id)->position.x==1&&visuals_.at(edit_id).body->get_position().x==1);action(89);edit_apply({1,0,0},{},1);check("EDITOR LOCK",model_->find(edit_id)->edit_locked&&model_->find(edit_id)->position.x==1);action(89);history(false);check("EDITOR UNDO",model_->find(edit_id)->edit_locked);
        model_->clear();int winch=model_->add("winch",{0,3,0}),hook=model_->add("hook",{2,3,0});model_->connect(winch,hook,"winch_cable",3);auto& line=model_->runtime().links[0];line.segmented=true;line.cable_nodes=5;rebuild();build_joints();check("VARIABLE CABLE",cables_.size()==1&&rope_bodies_.size()==5);force_link(line,.016);clear_joints();check("CABLE CLEANUP",cables_.empty()&&rope_bodies_.empty());
        {String path="user://msl_phase1_test.msl";for(auto suffix:{String(),String(".tmp"),String(".bak"),String(".invalid")})DirAccess::remove_absolute(path+suffix);String first=package();bool saved=write_atomic(path,first);model_->runtime().gravity=5;String second=package();saved=write_atomic(path,second)&&saved;auto backup=FileAccess::open(path+String(".bak"),FileAccess::READ);bool good=backup.is_valid()&&backup->get_as_text()==first;if(backup.is_valid())backup->close();auto corrupt=FileAccess::open(path,FileAccess::WRITE);if(corrupt.is_valid()){corrupt->store_string("corrompido");corrupt->close();}saved=write_atomic(path,second)&&saved;backup=FileAccess::open(path+String(".bak"),FileAccess::READ);good=good&&backup.is_valid()&&backup->get_as_text()==first;if(backup.is_valid())backup->close();check("BACKUP PRESERVATION",saved&&good);for(auto suffix:{String(),String(".tmp"),String(".bak"),String(".invalid")})DirAccess::remove_absolute(path+suffix);}
        auto args=OS::get_singleton()->get_cmdline_user_args();for(int i=0;i<args.size();++i)if(String(args[i]).begins_with("--legacy-fixture=")){String path=String(args[i]).substr(17);auto file=FileAccess::open(path,FileAccess::READ);State migrated;String err=file.is_valid()?decode(file->get_as_text(),migrated):String("Fixture ausente.");UtilityFunctions::print("NATIVE APP LEGACY DETAIL: ",err);check("LEGACY IMPORT",err.is_empty()&&migrated.parts.size()==85&&migrated.terrain.seed==20261214&&migrated.snap_step==0&&migrated.panel[0].name=="Tração"&&migrated.panel[0].value==migrated.panel[0].rest);if(err.is_empty()){State roundtrip;auto data=MSLSaveCodec::encode(migrated);check("LEGACY PRESERVE",data.has("fixture_extra")&&Dictionary(Array(data["parts"])[0]).has("fixture_part_extra")&&decode(envelope(data),roundtrip).is_empty());}}
        {model_->clear();auto& s=model_->runtime();s.terrain.mode=4;s.terrain.wide=true;msl::app::initialize_life(s.life);s.life.survival=true;s.life.rules.keep_inventory=true;msl::app::grant(s.life,Item::wood,9);rebuild();update_life_world();check("WORLD ENTITIES",s.life.entities.size()>10&&!life_batches_.empty()&&!life_colliders_.empty()&&atlas_.is_valid());State live;auto error=decode(package(),live);check("WORLD SAVE",error.is_empty()&&live.life.survival&&live.life.rules.keep_inventory&&live.life.items[int(Item::wood)]==9&&live.life.entities.size()==s.life.entities.size());auto id=s.life.entities.begin()->first;s.life.entities[id].removed=true;update_life_world();State saved;check("ENTITY PERSISTENCE",decode(package(),saved).is_empty()&&saved.life.entities.at(id).removed);leave_explorer();model_->clear();for(int i=0;i<600;++i)model_->add("block",{double(i%20),2,double(i/20)});rebuild();refresh_part_batches();check("STATIC BATCH",batched_parts_==600&&part_batches_.size()<20);State large;check("LARGE SAVE",decode(package(),large).is_empty()&&large.parts.size()==600);select(1);refresh_part_batches();check("BATCH SELECTION",!visuals_.at(1).batched&&batched_parts_==599);model_->clear();rebuild();}
        {State seeded;seeded.terrain.mode=4;seeded.terrain.wide=true;seeded.terrain.generator=1;seeded.terrain.radius=768;seeded.terrain.seed=msl::app::seed_from_text("MechanicalSandbox");seeded.life.enabled=seeded.life.survival=seeded.life.initialized=true;seeded.life.rules.death_cache=true;seeded.life.tool_health[0]=51;seeded.life.px=720;seeded.life.pz=720;msl::app::generate_life_sector(seeded.life,seeded.terrain,{720,720});msl::app::sculpt(seeded.terrain,721,721,4,-1);msl::app::Part p;p.id=1;p.kind="item_buffer";p.position={720,2,720};p.cargo[int(Item::ore)]=12;seeded.parts.push_back(p);State saved;auto error=decode(envelope(MSLSaveCodec::encode(seeded)),saved);bool same_edits=saved.terrain.edits.size()==seeded.terrain.edits.size();for(auto [k,v]:seeded.terrain.edits){auto it=saved.terrain.edits.find(k);if(it==saved.terrain.edits.end()||std::abs(it->second-v)>1e-12)same_edits=false;}UtilityFunctions::print("NATIVE APP SEEDED SAVE DETAIL: ",error," radius=",saved.terrain.radius," seed=",saved.terrain.seed," edits=",same_edits," sectors=",int64_t(saved.life.generated.size())," cargo parts=",int64_t(saved.parts.size()));check("SEEDED WORLD SAVE",error.is_empty()&&saved.terrain.radius==768&&saved.terrain.seed==seeded.terrain.seed&&same_edits&&saved.life.generated==seeded.life.generated&&saved.life.tool_health[0]==51&&saved.parts.size()==1&&saved.parts[0].cargo[int(Item::ore)]==12);}
        test_ok_=ok;if(!ok){finish_test(false);return;}call_deferred("start_physics_test");
    }
protected:
    static void _bind_methods(){ClassDB::bind_method(D_METHOD("filter_library","search"),&MSLWorkshop::filter_library);ClassDB::bind_method(D_METHOD("preview_selected","index"),&MSLWorkshop::preview_selected);ClassDB::bind_method(D_METHOD("open_preview_selected"),&MSLWorkshop::open_preview_selected);ClassDB::bind_method(D_METHOD("filter_category","index"),&MSLWorkshop::filter_category);ClassDB::bind_method(D_METHOD("catalog_changed","index"),&MSLWorkshop::catalog_changed);ClassDB::bind_method(D_METHOD("apply_form"),&MSLWorkshop::apply_form);ClassDB::bind_method(D_METHOD("filter_catalog","query"),&MSLWorkshop::filter_catalog);ClassDB::bind_method(D_METHOD("apply_properties"),&MSLWorkshop::apply_properties);ClassDB::bind_method(D_METHOD("library_selected","path"),&MSLWorkshop::library_selected);ClassDB::bind_method(D_METHOD("self_test"),&MSLWorkshop::self_test);ClassDB::bind_method(D_METHOD("start_physics_test"),&MSLWorkshop::start_physics_test);ClassDB::bind_method(D_METHOD("action","id"),&MSLWorkshop::action);ClassDB::bind_method(D_METHOD("channel","value"),&MSLWorkshop::channel);ClassDB::bind_method(D_METHOD("channel_release","changed"),&MSLWorkshop::channel_release);ClassDB::bind_method(D_METHOD("select_channel","index"),&MSLWorkshop::select_channel);ClassDB::bind_method(D_METHOD("set_program","program"),&MSLWorkshop::set_program);ClassDB::bind_method(D_METHOD("select_terrain","mode"),&MSLWorkshop::select_terrain);}
public:
    void _ready() override{
        if(Engine::get_singleton()->is_editor_hint())return;
        auto* os=OS::get_singleton();bool mobile=os->has_feature("mobile");model_=std::make_unique<Model>(msl_recommended_workers(os->get_processor_count(),mobile,0));Engine::get_singleton()->set_max_fps(60);
        camera_=memnew(Camera3D);add_child(camera_);get_viewport()->set_use_occlusion_culling(occlusion_);camera_->set_current(true);camera_update();
        sun_=memnew(DirectionalLight3D);add_child(sun_);sun_->set_rotation_degrees(Vector3(-55,-30,0));sun_->set_shadow(false);
        auto* env=memnew(WorldEnvironment);Ref<Environment> e;e.instantiate();e->set_background(Environment::BG_COLOR);e->set_bg_color(Color(.10,.13,.18));e->set_ambient_source(Environment::AMBIENT_SOURCE_COLOR);e->set_ambient_light_color(Color(.72,.77,.88));e->set_ambient_light_energy(.8);env->set_environment(e);environment_=e;add_child(env);
        lines_=memnew(MeshInstance3D);line_mesh_.instantiate();line_material_.instantiate();line_material_->set_shading_mode(BaseMaterial3D::SHADING_MODE_UNSHADED);line_material_->set_flag(BaseMaterial3D::FLAG_ALBEDO_FROM_VERTEX_COLOR,true);lines_->set_mesh(line_mesh_);add_child(lines_);gizmo_=memnew(MeshInstance3D);gizmo_mesh_.instantiate();gizmo_material_.instantiate();gizmo_material_->set_shading_mode(BaseMaterial3D::SHADING_MODE_UNSHADED);gizmo_material_->set_flag(BaseMaterial3D::FLAG_ALBEDO_FROM_VERTEX_COLOR,true);gizmo_material_->set_flag(BaseMaterial3D::FLAG_DISABLE_DEPTH_TEST,true);gizmo_->set_mesh(gizmo_mesh_);add_child(gizmo_);ghost_material_.instantiate();ghost_material_->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA);ghost_material_->set_shading_mode(BaseMaterial3D::SHADING_MODE_UNSHADED);
        rain_=memnew(CPUParticles3D);add_child(rain_);rain_->set_amount(100);rain_->set_lifetime(1.2);rain_->set_emitting(false);rain_->set_use_local_coordinates(false);rain_->set_emission_shape(CPUParticles3D::EMISSION_SHAPE_BOX);rain_->set_emission_box_extents(Vector3(8,.1,8));rain_->set_direction(Vector3(0,-1,0));rain_->set_spread(5);rain_->set_gravity(Vector3(0,-8,0));rain_->set_param_min(CPUParticles3D::PARAM_INITIAL_LINEAR_VELOCITY,10);rain_->set_param_max(CPUParticles3D::PARAM_INITIAL_LINEAR_VELOCITY,13);Ref<BoxMesh> drop;drop.instantiate();drop->set_size(Vector3(.02,.34,.02));rain_->set_mesh(drop);
        flashlight_=memnew(OmniLight3D);add_child(flashlight_);flashlight_->set_param(Light3D::PARAM_RANGE,13);flashlight_->set_visible(false);ui();demo();if(os->get_cmdline_user_args().has("--self-test"))call_deferred("self_test");
    }
    void channel(double value){if(model_)set_touch_channel(active_channel_,value);}
    void channel_release(bool){if(!model_)return;auto& q=model_->runtime().panel[active_channel_];if(q.mode==1||q.mode==3){channel(q.rest);if(slider_)slider_->set_value_no_signal(q.rest);}}
    void sync_channels(){if(!model_||!channel_select_||!slider_)return;channel_select_->clear();for(int i=0;i<8;++i){auto& q=model_->runtime().panel[i];if(q.mode==1||q.mode==3)q.value=q.rest;channels_[i]=q.value;channel_select_->add_item(q.name.empty()?String("Canal ")+String::num_int64(i+1):gs(q.name));}channel_select_->select(active_channel_);select_channel(active_channel_);}
    void neutral_channels(){if(!model_)return;for(int i=0;i<8;++i){auto& q=model_->runtime().panel[i];if(q.mode==1||q.mode==3){q.value=q.rest;channels_[i]=q.rest;}}if(slider_)slider_->set_value_no_signal(channels_[active_channel_]);}
    void select_terrain(int mode){if(model_->state().life.survival&&mode!=4){terrain_select_->select(4);message("Sobrevivência usa o vale.");return;}if(running_){terrain_select_->select(model_->state().terrain.mode);message("Pause antes de alterar o terreno.");return;}checkpoint();leave_explorer();model_->runtime().terrain.mode=std::clamp(mode,0,4);terrain_tool_=0;pending_tap_=false;rebuild_terrain();camera_->set_far(mode==4?300:120);message("Terreno aplicado.");}
    void select_channel(int index){active_channel_=std::clamp(index,0,7);auto& q=model_->state().panel[active_channel_];slider_->set_block_signals(true);slider_->set_min(q.low);slider_->set_max(q.high);slider_->set_value_no_signal(channels_[active_channel_]);slider_->set_block_signals(false);}
    void set_program(const String& text){if(running_)return;auto* p=model_->find(selected_);if(p&&p->kind=="controller"){auto program=str(text);if(program.size()>4096){message("Programa muito longo.");return;}checkpoint();p->program=program;auto r=msl::app::evaluate(program,{},0);p->program_error=r.error;inspect();}}
    void edit_apply(Vec offset,Vec rotation,double scale,int align=-1){if(model_->state().life.survival&&(scale!=1||align>=0)){message("Escala e alinhamento livres apenas em criação.");return;}auto ids=selection();auto before=model_->state();auto err=model_->transform_group(ids,offset,rotation,scale,align);if(!err.empty()){message(gs(err));draw_gizmo();return;}remember(std::move(before));hide_ghost();for(int id:ids){auto* p=model_->find(id);if(!p||!visuals_.contains(id))continue;if(std::abs(scale-1)>1e-9){auto* body=visuals_.at(id).body;remove_child(body);body->queue_free();visuals_.erase(id);build_part(*p);}else{auto* body=visuals_.at(id).body;body->set_position(v(p->position));body->set_rotation(v(p->rotation));}}select_group(ids);draw_links();message("Transformação aplicada.");}
    void open_transform(bool pattern){if(model_->state().life.survival){message("Transformação avançada apenas em criação.");return;}if(selection().empty())return;editing_transform_=!pattern;editing_pattern_=pattern;editing_channel_=editing_link_=false;Dictionary row;if(pattern){row["offset"]=arr({1,0,0});row["copies"]=1;row["mirror_axis"]=-1;}else{row["offset"]=arr({0,0,0});row["rotation_deg"]=arr({0,0,0});row["scale"]=1.;row["align_axis"]=-1;}if(pattern)show_form("Padrão / espelho • eixo -1 desativa",row,{{"offset","Deslocamento XYZ"},{"copies","Cópias (1–8)"},{"mirror_axis","Espelho -1 / 0 / 1 / 2"}},2);else show_form("Transformação numérica",row,{{"offset","Deslocamento XYZ (m)"},{"rotation_deg","Rotação XYZ (graus)"},{"scale","Fator de escala"},{"align_axis","Alinhar -1 / 0 / 1 / 2"}},2);}
    void apply_transform(const Dictionary& row){Vec offset{};if(!vector(row.get("offset",Variant()),offset)){message("Deslocamento inválido.");return;}if(editing_pattern_){Variant copies=row.get("copies",1),axis=row.get("mirror_axis",-1);if(!integer(copies)||!integer(axis)){message("Padrão inválido.");return;}auto before=model_->state();std::vector<int> ids;auto err=model_->pattern(selection(),offset,int(copies),int(axis),ids);if(!err.empty()){message(gs(err));return;}remember(std::move(before));hide_ghost();for(int id:ids)if(auto* p=model_->find(id))build_part(*p);select_group(ids);draw_links();return;}Vec rot{};Variant scale=row.get("scale",1.),align=row.get("align_axis",-1);if(!vector(row.get("rotation_deg",Variant()),rot)||!number(scale)||!integer(align)){message("Transformação inválida.");return;}edit_apply(offset,{rot.x*.017453292519943,rot.y*.017453292519943,rot.z*.017453292519943},double(scale),int(align));}
    void action(int id){
        if(!model_)return;
        if(id==153||id==155){auto& l=model_->state().life;String info;if(id==153){for(int tier=0;tier<5;++tier)info+=life_text(msl::app::technology_name(tier))+(tier<=l.technology?" • disponível":" • bloqueada")+"\n";if(l.technology<4)info+="Próxima pesquisa: "+cost_text(msl::app::technology_cost(l.technology+1));}else info="Recursos coletados: "+String::num_int64(l.gathered)+"\nItens fabricados: "+String::num_int64(l.crafted)+"\nSetores explorados: "+String::num_int64(l.explored)+"\nCriaturas derrotadas: "+String::num_int64(l.defeated)+"\nMortes: "+String::num_int64(l.deaths);inventory_dialog_=true;property_text_->set_editable(false);property_dialog_->set_title(id==153?"Progressão tecnológica":"Estatísticas do mundo");property_text_->set_text(info);property_dialog_->popup_centered_ratio(.85);return;}if(id==154){auto& l=model_->runtime().life;life_result(msl::app::research(l),"Era desbloqueada.");return;}if(id>=145&&id<=152){auto& l=model_->runtime().life;if(!l.enabled)return;l.hotbar_selected=id-145;item_select_->select(l.hotbar[l.hotbar_selected]);life_status();recovery_dirty_=true;return;}if(id==144){auto& l=model_->state().life;if(!l.enabled)return;Dictionary row;row["slot"]=l.hotbar_selected+1;row["item"]=std::max(0,item_select_->get_selected());show_form("Hotbar • item selecionado",row,{{"slot","Posição (1–8)"}},9);return;}if(id==142||id==143){auto& l=model_->runtime().life;if(!l.enabled||!explorer_)return;if(id==142){auto it=l.entities.find(life_selected_);if(it==l.entities.end()||std::abs(l.py-msl::app::surface_height(model_->state().terrain,it->second.x,it->second.z)-1)>4){message("Aproxime-se de um animal.");return;}life_result(msl::app::collect_animal_product(l,life_selected_),"Produto coletado.");}else life_result(msl::app::equip(l,Item(item_select_->get_selected())),l.sword_equipped||l.armor_equipped?"Equipamento atualizado.":"Equipamento atualizado.");return;}if(id>=139&&id<=141){auto* p=model_->find(selected_);if(!p||!msl::app::storage_capacity(p->kind)){message("Selecione uma broca, esteira, armazém ou processador.");return;}if(id==139){String info="Entrada / saída:\n";for(int i=0;i<msl::app::item_count;++i)if(p->cargo[i]||p->products[i])info+=life_text(msl::app::item_name(Item(i)))+": "+String::num_int64(p->cargo[i])+" / "+String::num_int64(p->products[i])+"\n";inventory_dialog_=true;property_text_->set_editable(false);property_dialog_->set_title("Estoque industrial");property_text_->set_text(info);property_dialog_->popup_centered_ratio(.85);return;}Dictionary row;if(id==140){row["amount"]=1;row["item"]=std::max(0,item_select_->get_selected());row["deposit"]=true;show_form("Transferir item selecionado",row,{{"amount","Quantidade"},{"deposit","Depositar (true/false)"}},7);}else{row["recipe"]=std::max(0,recipe_select_->get_selected());row["filter"]=-1;show_form("Produção • receita do seletor",row,{{"filter","Filtro (-1 = qualquer; ID do item)"}},8);}return;}if(id==138){Dictionary row;row["seed"]="";row["width"]=1536;row["survival"]=true;row["confirm"]=false;show_form("Novo mundo • vazio = aleatório",row,{{"seed","Semente numérica ou texto"},{"width","Largura (384 / 768 / 1536 m)"},{"survival","Sobrevivência (true/false)"},{"confirm","Criar e preservar anterior (true)"}},6);return;}if(id==137){auto& s=model_->runtime();if(running_||s.life.survival||s.terrain.mode!=4){message("Disponível no vale em criação, com máquinas pausadas.");return;}checkpoint();auto added=msl::app::generate_mine_galleries(s.terrain);std::set<msl::app::VoxelKey> affected;for(auto key:added)for(auto chunk:msl::app::affected_mine_chunks(key))affected.insert(chunk);for(auto chunk:affected)install_mine(chunk);recovery_dirty_=true;message(String::num_int64(added.size())+" células de galeria abertas.");return;}if(id==136){auto err=model_->refuel(selected_);life_result(err,"Reservatório abastecido.");inspect();return;}if(id>=131&&id<=135){auto& s=model_->runtime();auto& l=s.life;if(!explorer_||!l.enabled){message("Entre no mundo vivo.");return;}if(id==131||id==132){auto dir=-camera_->get_global_basis().get_column(2);double length=std::hypot(dir.x,dir.z);if(length<.01){message("Olhe para frente.");return;}double reach=id==131?4.:2.;life_result(msl::app::build_structure(l,s.terrain,id==131?EntityKind::house:EntityKind::chest,l.px+dir.x/length*reach,l.pz+dir.z/length*reach),"Estrutura construída.");}else if(id==135)life_result(msl::app::tame_wolf(l,life_selected_),"Lobo domesticado.");else life_result(msl::app::chest_transfer(l,life_selected_,Item(item_select_->get_selected()),1,id==133),id==133?"Item depositado.":"Item retirado.");return;}if(id==130){light_bake_.clear();life_dirty_=true;update_life_world();message("Iluminação ambiente recalculada nos setores ativos.");return;}if(id==129){model_->runtime().show_flow=!model_->state().show_flow;draw_links();recovery_dirty_=true;message(model_->state().show_flow?"Visualização de fluxos ligada.":"Visualização de fluxos desligada.");return;}if(id==128){auto& l=model_->runtime().life;life_result(msl::app::feed_animal(l,life_selected_),"Animal alimentado.");return;}if(id==127){part_batch_dirty_=true;refresh_part_batches();message("Instâncias estáticas: "+String::num_int64(batched_parts_)+" peças em "+String::num_int64(part_batches_.size())+" lotes.");return;}if(id==126){occlusion_=!occlusion_;get_viewport()->set_use_occlusion_culling(occlusion_);message(occlusion_?"Occlusion culling ligado.":"Occlusion culling desligado.");return;}if(id==113){show_panel(7);return;}if(id==114||id==115){mode_world(id==115);return;}if(id==116){message(inventory_text());property_dialog_->set_title("Inventário");property_text_->set_text(inventory_text());property_text_->set_editable(false);inventory_dialog_=true;property_dialog_->popup_centered_ratio(.85);return;}if(id==117||id==118){life_interact(id==117);return;}if(id==119){auto& s=model_->runtime();if(!explorer_){message("Explore para plantar.");return;}auto dir=-camera_->get_global_basis().get_column(2);life_result(msl::app::plant(s.life,s.terrain,s.life.px+dir.x*2,s.life.pz+dir.z*2),"Semente plantada.");return;}if(id==120){open_rules();return;}if(id>=121&&id<=124){auto& l=model_->runtime().life;if(!l.enabled){message("Ative o mundo vivo.");return;}if(id==121){int n=recipe_select_->get_selected();if(n<0)return;auto err=model_->craft_at(size_t(n));life_result(err.empty()?err:err+" "+str(cost_text(msl::app::recipes()[n].cost)),"Receita fabricada.");}else if(id==122)life_result(msl::app::eat(l,Item(item_select_->get_selected())),"Alimento consumido.");else life_result(msl::app::trade(l,life_selected_,Item(item_select_->get_selected()),1,id==123),id==123?"Compra concluída.":"Venda concluída.");return;}if(id==125){inventory_dialog_=true;property_text_->set_editable(false);property_dialog_->set_title("Tutorial • sobrevivência");property_text_->set_text("1. Ande com WASD ou joystick. Toque no recurso e use Coletar.\n2. Madeira + pedra: fabrique picareta, machado e enxada.\n3. Com picareta, colete minério, cobre e carvão. Funda ferro no menu Fabricar.\n4. Abra Peças, escolha uma peça e posicione a prévia. Confirme perto do jogador; o custo é debitado.\n5. Plante com enxada e sementes. Colha quando atingir 100%. Fabrique pão e use Comer.\n6. Aproxime-se de um morador ou mercado, selecione-o e escolha mercadoria para Comprar/Vender.\n7. À noite cuidado com lobos. Fome, queda e afogamento causam dano conforme gamerules.\n8. Pause as máquinas para editar, o jogador continua ativo. Salve o mundo em Arquivos.");property_dialog_->popup_centered_ratio(.85);return;}
        if(model_->state().life.survival&&(id==5||id==16||id==17||id==42||id==43||id==45||id==46||id==84||id==87||id==88||id==95||id==53||id==55||id==58||id==27||id==28||id==38||id==64)){message("Ferramenta livre disponível no modo criação.");return;}
        if(id>=100&&id<=106){finish_gizmo(false);show_panel(id-100);return;}if(id==94){if(bottom_ui_)bottom_ui_->set_visible(!bottom_ui_->is_visible());update_touch_overlay();return;}if(id==96){if(touch_overlay_)touch_overlay_->release();model_->runtime().touch_enabled=!model_->state().touch_enabled;touch_edit_=false;recovery_dirty_=true;update_touch_overlay();message(model_->state().touch_enabled?"Controles por toque ativados.":"Controles por toque desativados.");return;}if(id==97){if(running_){message("Pause para editar o HUD.");return;}if(touch_overlay_)touch_overlay_->release();touch_edit_=!touch_edit_;if(touch_edit_)model_->runtime().touch_enabled=true;update_touch_overlay();message(touch_edit_?"Arraste os controles para posicionar.":"Layout salvo.");return;}if(id==98||id==99){if(touch_edit_&&touch_overlay_)touch_overlay_->resize_selected(id==98?-.025:.025);return;}if(id==107){if(running_)return;editing_transform_=editing_pattern_=editing_link_=editing_channel_=false;Dictionary row;auto& s=model_->state();row["touch_deadzone"]=s.touch_deadzone;row["touch_opacity"]=s.touch_opacity;row["touch_size"]=s.touch_size;show_form("Estilo dos controles",row,{{"touch_deadzone","Zona morta (0–0.4)"},{"touch_opacity","Opacidade (0.35–1)"},{"touch_size","Tamanho (0.75–1.35)"}},3);return;}if(id==4){toggle();return;}if(id==5){if(model_->state().life.survival)return;if(running_)toggle();if(has_before_){model_->replace(before_);has_before_=false;rebuild();}message("Estado inicial restaurado.");return;}
        if(id==109){auto& s=model_->state().terrain;message("Água dinâmica "+String::num(msl::app::water_volume(s),2)+" m³ | chuva "+String::num(s.water.rain_input,2)+" | entrada "+String::num(s.water.source_input,2)+" | saída "+String::num(s.water.source_output,2));return;}if(id==26){show_panel(4);return;}if(id==30){pan_=!pan_;message(pan_?"Arraste para mover a câmera.":"Arraste para orbitar.");return;}
        if(id==14||id==15){distance_=std::clamp(distance_*(id==14?.82:1.22),3.,70.);camera_update();return;}
        if(id==65){toggle_explorer();return;}if(id==66){flash_on_=!flash_on_;return;}if(id==67){jump_requested_=true;return;}if(id==68){explore_move_.z=-1;return;}if(id==69){explore_move_=Vector3();return;}
        if(id==41){auto* part=model_->find(selected_);camera_part_=camera_part_?0:part&&part->kind=="camera"?selected_:0;if(!camera_part_)camera_update();return;}
        if(id==62){diagnostics_=!diagnostics_;if(diagnostics_label_)diagnostics_label_->set_visible(diagnostics_);message(performance_line());return;}
        if(id==110){benchmark_start();return;}if(id==111){if(benchmark_active_){message("Encerre o teste antes de exportar.");return;}if(!FileAccess::file_exists("user://benchmark-fase3.csv")){message("Nenhum relatório disponível.");return;}library_external_=true;library_save_=true;library_mode_=3;library_->set_access(FileDialog::ACCESS_FILESYSTEM);library_->set_file_mode(FileDialog::FILE_MODE_SAVE_FILE);library_->set_use_native_dialog(true);PackedStringArray filters;filters.append("*.csv;Relatório CSV;text/csv");library_->set_filters(filters);library_->set_current_file("benchmark-fase3.csv");library_->popup_centered_ratio(.85);return;}
        if(id==59){worker_mode_=(worker_mode_+1)%4;model_->runtime().cpu_profile=worker_mode_;auto* os=OS::get_singleton();model_->set_workers(msl_recommended_workers(os->get_processor_count(),os->has_feature("mobile"),worker_mode_));recovery_dirty_=true;message("Perfil CPU: "+String::num_int64(worker_mode_)+" / "+String::num_int64(model_->workers())+" workers");return;}
        if(id==60){auto& s=model_->runtime();s.performance=(graphics_mode_+1)%3;apply_quality(s.performance);quality_controller_={};recovery_dirty_=true;message("Perfil gráfico: "+String::num_int64(graphics_mode_));return;}if(id==61){adaptive_=!adaptive_;model_->runtime().adaptive_graphics=adaptive_;quality_controller_={};recovery_dirty_=true;message(adaptive_?"Adaptativo ligado.":"Adaptativo desligado.");return;}
        if(running_){message("Pause para editar.");return;}
        if(id==93){if(link_indices_.empty()||locked_selection())return;int pos=link_list_->get_selected();if(pos<0||pos>=int(link_indices_.size()))return;int i=link_indices_[pos];auto& links=model_->runtime().links;if(i<0||i>=int(links.size()))return;auto* a=model_->find(links[i].a);auto* b=model_->find(links[i].b);if((a&&a->edit_locked)||(b&&b->edit_locked)){message("Conexão bloqueada.");return;}checkpoint();int winch=links[i].kind=="winch_guide"?links[i].a:0;links.erase(links.begin()+i);if(winch)for(auto& l:links)if(l.a==winch&&l.kind=="winch_cable")l.route_pending=true;draw_links();refresh_link_list();message("Conexão removida.");return;}if(id==95){open_properties(true);return;}if(id==112){editing_transform_=editing_pattern_=editing_channel_=editing_link_=false;Dictionary row;auto& s=model_->state();row["hour"]=s.hour;row["day_minutes"]=s.day_minutes;row["wind"]=arr(s.wind);row["rainfall"]=s.terrain.water.rainfall_mm_min;show_form("Ambiente • clima e vento",row,{{"hour","Hora (0–24)"},{"day_minutes","Duração do dia (min)"},{"wind","Vento XYZ (m/s)"},{"rainfall","Chuva (mm/min)"}},4);return;}if(id==108){checkpoint();auto& water=model_->runtime().terrain.water;water.catchment_rain=!water.catchment_rain;message(water.catchment_rain?"Captação distribuída de chuva ligada.":"Chuva limitada a áreas ativas.");return;}if(id==77){confirm_placement();return;}if(id==78){hide_ghost();placing_=false;message("Prévia cancelada.");return;}if(id>=79&&id<=81){edit_axis_=id-79;draw_gizmo();message(edit_axis_==0?"Eixo X":edit_axis_==1?"Eixo Y":"Eixo Z");return;}if(id>=82&&id<=84){edit_mode_=id-82;message(edit_mode_==0?"Mover":edit_mode_==1?"Girar":"Escalar");return;}if(id==85||id==86){Vector3 direction;direction[edit_axis_]=id==85?-1:1;edit_apply(edit_mode_==0?plain(direction*edit_step_):Vec{},edit_mode_==1?plain(direction*edit_angle_*.017453292519943):Vec{},edit_mode_==2?(id==85?1/edit_scale_:edit_scale_):1);return;}if(id==87||id==88){open_transform(id==88);return;}if(id==89){auto ids=selection();bool lock=!locked_selection();auto before=model_->state();auto err=model_->lock_group(ids,lock);if(!err.empty()){message(gs(err));return;}remember(std::move(before));select_group(ids);message(lock?"Seleção bloqueada.":"Seleção desbloqueada.");return;}if(id==90){edit_apply({},{},1,edit_axis_);return;}if(id==91){checkpoint();auto& step=model_->runtime().snap_step;step=step==0?.1:step<.2?.25:step<.4?.5:step<.8?1:0;edit_step_=step>0?step:.1;message("Encaixe: "+String::num(step,2)+" m");return;}if(id==92){checkpoint();model_->runtime().surface_place=!model_->state().surface_place;message(model_->state().surface_place?"Encaixe em superfícies.":"Apenas terreno.");return;}
        if(id==63||id==64){checkpoint();auto& state=model_->runtime();if(id==63)state.geological_stability=!state.geological_stability;else state.mining_drop=!state.mining_drop;message("Configuração aplicada.");return;}
        if(id>=55&&id<=58){checkpoint();auto& state=model_->runtime();if(id==55){if(state.terrain.radius){message("A extensão do mundo procedural é definida na criação.");return;}if(state.terrain.wide&&std::any_of(state.terrain.edits.begin(),state.terrain.edits.end(),[](auto& e){return std::abs(e.first[0])>96||std::abs(e.first[1])>96;})){message("Vale contém edições externas; não é possível reduzir.");return;}auto next=state;next.terrain.wide=!next.terrain.wide;auto err=Model::validate(next);if(!err.empty()){message(gs(err));return;}state.terrain.wide=next.terrain.wide;rebuild_terrain();camera_->set_far(state.terrain.wide?600:300);message(state.terrain.wide?"Vale 384 m com streaming.":"Vale 192 m.");}else if(id==56){state.weather=(state.weather+1)%3;message(state.weather==0?"Limpo":state.weather==1?"Nublado":"Chuva");}else if(id==57){state.day_cycle=!state.day_cycle;message(state.day_cycle?"Ciclo dia/noite ligado.":"Ciclo dia/noite desligado.");}else{state.destruction=!state.destruction;message(state.destruction?"Destruição ligada.":"Destruição desligada.");}return;}
        if(id==42||id==43){history(id==43);return;}if(id==44){select_group(model_->connected(selected_));message("Montagem selecionada.");return;}if(id==46){open_properties();return;}if(id==51){multi_=!multi_;if(!multi_){group_.clear();if(selected_)group_.push_back(selected_);select(selected_);}message(multi_?"Seleção múltipla ativada.":"Seleção única.");return;}
        if(id==76){checkpoint();model_->runtime().conserve_fluid=!model_->state().conserve_fluid;message(model_->state().conserve_fluid?"Contabilidade conservativa de fluido ligada.":"Modelo legado de fluido ativo.");return;}if(id==75){editing_transform_=editing_pattern_=false;editing_channel_=true;editing_link_=false;inventory_dialog_=false;property_text_->set_editable(true);property_dialog_->set_title("Configuração do canal (JSON)");property_text_->set_text(JSON::stringify(MSLSaveCodec::channel_record(model_->state().panel[active_channel_]),"  "));property_dialog_->popup_centered_ratio(.85);return;}if(id==70||id==71){open_library(id==71,2);return;}if(id==72){open_link_properties();return;}if(id==73||id==74){checkpoint();if(id==73){model_->runtime().show_grid=!model_->state().show_grid;rebuild_terrain();}else{model_->runtime().show_links=!model_->state().show_links;draw_links();}return;}if(id==52||id==53){open_library(id==52,1);return;}if(id==54){recovery_load();return;}
        if(id==45){auto ids=group_.empty()?std::vector<int>{selected_}:group_;auto assembly=model_->assembly(ids);if(assembly.parts.empty())return;checkpoint();std::vector<int> inserted;auto error=model_->insert_assembly(assembly,{1,0,1},inserted);if(!error.empty()){message(gs(error));return;}rebuild();select_group(inserted);return;}
        if((group_.size()>1&&(id>=6&&id<=10))||id>=47&&id<=50){if(locked_selection()){message("Seleção bloqueada.");return;}auto ids=group_.empty()?std::vector<int>{selected_}:group_;if(!selected_)return;checkpoint();if(id==10||id==47||id==48)model_->rotate_group(ids,id==47?0:id==48?2:1,1.57079632679);else model_->translate(ids,{id==6?-.25:id==7?.25:0,id==8?.25:id==9?-.25:0,id==49?-.25:id==50?.25:0});rebuild();select_group(ids);return;}
        if(id>=27&&id<=29){if(model_->state().terrain.mode!=4){message("Selecione o vale aberto.");return;}terrain_tool_=id-26;placing_=linking_=false;pending_tap_=false;message(id==29?"Toque na rocha da mina.":"Toque no terreno para editar.");return;}
        if(id==1||id==2||id==3){hide_ghost();terrain_tool_=0;pending_tap_=false;placing_=id==1;linking_=id==3;origin_=linking_?selected_:0;message(placing_?"Toque no chão para criar.":linking_?"Escolha origem e destino.":"Toque em uma peça.");return;}
        if(id==16){State example;int n=example_select_->get_selected();auto error=msl::app::make_example(n,example);if(!error.empty()){message(gs(error));return;}checkpoint();model_->replace(std::move(example));rebuild();message(life_text(msl::app::example_tips()[n]));return;}if(id==17){checkpoint();model_->clear();before_=State{};rebuild();message("Oficina limpa.");return;}if(id==18){save();return;}if(id==19){load();return;}if(id==39){open_library(true);return;}if(id==40){open_preview_library();return;}
        if(id>=35&&id<=38){checkpoint();auto& s=model_->runtime().terrain;if(s.mode!=4){message("Selecione o vale aberto.");return;}
            if(id==35){s.water.enabled=!s.water.enabled;terrain_tool_=0;refresh_water_mesh();message(s.water.enabled?"Água dinâmica ativada.":"Água dinâmica desativada (volumes preservados).");}
            else if(id==36){s.water.underground=!s.water.underground;refresh_water_mesh();message(s.water.underground?"Água subterrânea ativada.":"Água subterrânea desativada.");}
            else if(id==37){s.water.rain=!s.water.rain;message(s.water.rain?"Acúmulo de chuva ativado (15 mm/min por padrão).":"Acúmulo de chuva desativado.");}
            else {s.water.enabled=true;terrain_tool_=4;placing_=linking_=false;message("Toque no terreno, caverna ou mina para adicionar 4 m³.");}return;}
        if(id>=31&&id<=34){if(locked_selection()){message("Seleção bloqueada.");return;}checkpoint();auto& links=model_->runtime().links;auto it=std::find_if(links.rbegin(),links.rend(),[&](auto& l){return (l.a==selected_||l.b==selected_)&&(id==34||msl::app::physical_joint(l.kind));});if(it==links.rend()){message("Selecione uma peça conectada.");return;}if(id==34){int winch=it->kind=="winch_guide"?it->a:0;links.erase(std::next(it).base());if(winch)for(auto& link:links)if(link.kind=="winch_cable"&&link.a==winch)link.route_pending=true;draw_links();message("Última conexão da peça removida.");}else if(id==31){it->joint.custom=true;it->joint.axis=(it->joint.axis+1)%3;message("Eixo local: "+String::num_int64(it->joint.axis));}else if(id==32){it->joint.limited=!it->joint.limited;message(it->joint.limited?"Limite ativado.":"Limite desativado.");}else{it->joint.breakable=!it->joint.breakable;message(it->joint.breakable?"Ruptura por separação ativada.":"Ruptura desativada.");}return;}
        auto* p=model_->find(selected_);if(!p)return;if(model_->state().life.survival&&(!explorer_||visuals_.at(selected_).body->get_position().distance_to(explorer_->get_position())>6)){message("Peça fora do alcance.");return;}if(p->edit_locked){message("Peça bloqueada.");return;}auto& x=visuals_.at(selected_);
        checkpoint();switch(id){
            case 6:p->position.x-=.25;break;case 7:p->position.x+=.25;break;case 8:p->position.y+=.25;break;case 9:p->position.y=std::max(.05,p->position.y-.25);break;
            case 10:p->rotation.y+=1.57079632679;break;case 11:p->anchored=!p->anchored;break;case 12:p->enabled=!p->enabled;break;
            case 13:{if(model_->state().life.survival&&(msl::app::inventory_total(p->cargo)||msl::app::inventory_total(p->products))){message("Esvazie o estoque da máquina antes de remover.");return;}if(model_->state().life.survival&&model_->state().life.rules.do_drops){auto cost=msl::app::part_cost(p->kind);for(int i=0;i<msl::app::item_count;++i)msl::app::grant(model_->runtime().life,Item(i),cost[i]/2);}int old=selected_;if(origin_==old)origin_=0;remove_child(x.body);x.body->queue_free();visuals_.erase(old);model_->erase(old);select(0);draw_links();return;}
            case 20:p->target_rpm=std::max(-600.,p->target_rpm-30);break;case 21:p->target_rpm=std::min(600.,p->target_rpm+30);break;case 22:p->channel=p->channel==active_channel_+1?0:active_channel_+1;break;
            case 23:if(p->kind=="logic")p->logic_mode=(p->logic_mode+1)%4;else if(p->kind=="valve"||p->kind=="gauge"){if(std::any_of(model_->state().links.begin(),model_->state().links.end(),[&](auto& l){return l.kind=="hose"&&(l.a==p->id||l.b==p->id);})){message("Remova as mangueiras antes de alterar o fluido.");return;}p->air=!p->air;}break;
            case 24:p->control=std::max(p->control_min,p->control-.1);break;case 25:p->control=std::min(p->control_max,p->control+.1);break;default:return;
        }
        x.body->set_position(v(p->position));x.body->set_rotation(v(p->rotation));draw_links();inspect();
    }
    void _physics_process(double dt) override{
        if(!model_)return;msl::app::ScopeTiming timing{physics_times_};
        if(model_->state().terrain.mode==4&&(running_||explorer_)){physics_stream_clock_+=dt;if(physics_stream_clock_>=.12){physics_stream_clock_=0;stream_terrain();}}explore_tick(dt);
        if(pending_pick_){pending_pick_=false;process_pick(pick_point_);}if(!running_&&pending_tap_){pending_tap_=false;terrain_tap(pending_point_);}
        if(!running_){if(explorer_&&model_->state().life.enabled&&model_->state().terrain.water.enabled){water_clock_+=dt;if(water_clock_>=.2){model_->water_step(std::min(water_clock_,1.));water_clock_=0;refresh_water_mesh();}}return;}if(benchmark_active_)++benchmark_ticks_;visual_clock_+=dt;bool visual_refresh=visual_clock_>=(graphics_mode_==2?.066:graphics_mode_==1?.033:.016);double visual_dt=visual_clock_;if(visual_refresh)visual_clock_=0;
        for(auto& p:model_->runtime().parts){auto& x=visuals_.at(p.id);p.position=plain(x.body->get_position());p.rotation=plain(x.body->get_rotation());
            auto vel=x.body->get_linear_velocity();p.measured_load=0;auto axis=x.body->get_basis().get_column((p.kind=="wheel"||p.kind=="traction_tire")?2:1).normalized();p.actual_rpm=x.body->get_angular_velocity().dot(axis)*60/6.28318530718;
            if(p.kind=="speed_sensor")p.sensor_value=vel.length();
            else if(p.kind=="tilt_sensor")p.sensor_value=x.body->get_basis().get_column(1).normalized().dot(Vector3(0,1,0));
            else if(p.kind=="accel_sensor")p.sensor_value=(vel-x.previous_velocity).length()/std::max(dt,.0001);
            else if(p.kind=="gyro_sensor")p.sensor_value=x.body->get_angular_velocity().length()*57.295779513;
            else if(p.kind=="altitude_sensor")p.sensor_value=p.position.y;
            else if(p.kind=="water_sensor"){auto sample=msl::app::sample_water(model_->state().terrain,p.position.x,p.position.y,p.position.z);p.sensor_value=sample.present?std::max(0.,sample.height-p.position.y):0;}
            else if(p.kind=="sensor"){auto axis=x.body->get_basis().get_column(2).normalized();auto query=PhysicsRayQueryParameters3D::create(x.body->get_position()+axis*p.dimensions.z*.6,x.body->get_position()+axis*std::max(.1,p.gain),3);Array exclude;exclude.append(x.body->get_rid());query->set_exclude(exclude);Dictionary hit=get_world_3d()->get_direct_space_state()->intersect_ray(query);p.sensor_value=hit.is_empty()?p.gain:x.body->get_position().distance_to(Vector3(hit["position"]));}
            x.previous_velocity=vel;
        }
        bool solver_ok;{msl::app::ScopeTiming solver{solver_times_};solver_ok=model_->step(dt,channels_);}participants_peak_=std::max(participants_peak_,model_->step_participants());if(!solver_ok){toggle();message("Solver rejeitou o estado. Simulação pausada.");if(physics_test_)finish_test(false);return;}
        for(auto& p:model_->runtime().parts){auto& x=visuals_.at(p.id);if(visual_refresh){double distance=x.body->get_position().distance_to(camera_->get_position());if(distance<35||camera_->is_position_in_frustum(x.body->get_position())||p.id==selected_)animate_part(p,x,visual_dt);else if(x.belt.is_valid()){auto s=v(p.dimensions)*p.scale;double r=std::min(s.y*.34,s.z*.18),total=s.z*.68*2+6.28318530718*r;x.belt_offset=std::fmod(x.belt_offset+p.rpm*.025*visual_dt,total);}}
            if(!p.anchored&&(p.kind=="wheel"||p.kind=="traction_tire")){auto axis=x.body->get_basis().get_column(2).normalized();double target=p.rpm*6.28318530718/60.;double torque=std::clamp((target-x.body->get_angular_velocity().dot(axis))*6.,-p.torque,p.torque);x.body->apply_torque(axis*torque);p.measured_load=p.torque>.001?std::clamp(std::abs(torque)/p.torque,0.,1.):0;}
            if(!p.anchored&&p.kind=="traction_tire"){auto* body=x.body;auto center=body->get_global_position();double radius=std::min(p.dimensions.x,p.dimensions.y)*p.scale*.5;auto ray=PhysicsRayQueryParameters3D::create(center,center-Vector3(0,radius+.10,0),3);Array excluded;excluded.append(body->get_rid());ray->set_exclude(excluded);auto hit=get_world_3d()->get_direct_space_state()->intersect_ray(ray);if(!hit.is_empty()){auto axle=body->get_global_basis().get_column(2).normalized();auto normal=Vector3(hit["normal"]);auto lateral=(axle-normal*axle.dot(normal)).normalized();double slip=body->get_linear_velocity().dot(lateral);double cap=p.tire_grip*p.mass*model_->state().gravity;body->apply_central_force(lateral*std::clamp(-slip*p.mass*8,-cap,cap));p.sensor_value=std::abs(slip);}}
            if(p.kind=="generator"&&p.torque>.001&&std::abs(p.rpm)>.1){p.measured_load=std::clamp(p.amps*p.voltage/(p.torque*std::abs(p.rpm)*.104719755),0.,1.);}
            if(!p.anchored&&(p.kind=="motor"||p.kind=="stepper_motor"||p.kind=="brushless_motor"||p.kind=="combustion_engine")&&(p.load_feedback||p.motor_dynamics)&&std::abs(p.rpm)>.1)x.body->apply_torque(-x.body->get_basis().get_column(1).normalized()*(p.rpm>0?1:-1)*p.torque*p.load_fraction);
            if(!p.anchored&&(p.kind=="rudder"||p.kind=="marine_propeller")){
                auto* body=x.body;auto basis=body->get_global_basis();auto point=body->get_global_position();auto water=msl::app::sample_water(model_->state().terrain,point.x,point.y,point.z);bool wet=model_->state().terrain.mode==4&&water.present&&point.y<water.height;
                if(p.kind=="marine_propeller"&&wet&&p.enabled){auto axis=basis.get_column(1).normalized();double speed=std::abs(body->get_linear_velocity().dot(axis));double watts=p.torque*std::abs(p.rpm)*.104719755;double force=std::min({std::abs(p.rpm/120.)*p.thrust*2,watts/std::max(1.,speed),500.});body->apply_central_force(axis*(p.rpm<0?-force:force));p.measured_load=p.torque>0?std::clamp(force*std::max(1.,speed)/std::max(watts,.001),0.,1.):0;}
                if(p.kind=="rudder"){auto normal=basis.get_column(0).normalized();auto relative=body->get_linear_velocity();if(!wet)relative-=v(model_->state().wind);double cross_speed=relative.dot(normal),area=p.dimensions.y*p.dimensions.z*p.scale*p.scale;double force=std::clamp(-(wet?18.:.6)*area*cross_speed*std::abs(cross_speed),-500.,500.);body->apply_central_force(normal*force);}
            }
            if(!p.anchored&&p.kind=="variable_propeller"&&p.enabled){auto axis=x.body->get_global_basis().get_column(1).normalized();double pitch=p.rotor_pitch*p.live_input;double watts=p.torque*std::abs(p.rpm)*.104719755;double speed=std::abs((x.body->get_linear_velocity()-v(model_->state().wind)).dot(axis));double force=std::min(std::abs(p.rpm/120.*pitch)*p.thrust,watts/std::max(1.,speed));x.body->apply_central_force(axis*(p.rpm*pitch<0?-force:force));p.measured_load=std::clamp(force*std::max(1.,speed)/std::max(.001,watts),0.,1.);}
            if(!p.anchored&&(p.kind=="propeller"||p.kind=="rotor"))x.body->apply_central_force(x.body->get_basis().get_column(1).normalized()*std::clamp(p.rpm/120.,-5.,5.)*p.thrust);
            if(!p.anchored&&model_->state().terrain.mode==4){auto& terrain=model_->state().terrain;auto body=x.body;auto basis=body->get_global_basis();auto size=v(p.dimensions)*p.scale;double volume=size.x*size.y*size.z,extent=std::max(.01,double(std::abs(basis.get_column(0).y)*size.x+std::abs(basis.get_column(1).y)*size.y+std::abs(basis.get_column(2).y)*size.z));auto vel=body->get_linear_velocity(),angular=body->get_angular_velocity();auto center=body->get_global_position();for(int sx:{-1,1})for(int sz:{-1,1}){auto offset=basis.xform(Vector3(sx*size.x*.28,0,sz*size.z*.28));auto point=center+offset;auto water=msl::app::sample_water(terrain,point.x,point.y,point.z);auto speed=vel+angular.cross(offset);auto force=msl::app::hydro_force(water,point.y,extent,volume*.25,p.mass*.25,model_->state().gravity,p.kind=="float"?45:8,speed.x,speed.y,speed.z);if(force.submersion>0)body->apply_force(Vector3(force.drag_x,force.lift+force.drag_y,force.drag_z),offset);}}
            if(!p.anchored){auto wind=v(model_->state().wind);x.body->apply_central_force((wind-x.body->get_linear_velocity())*std::min(.1,p.mass*.02));}
            if(!p.anchored&&(p.kind=="wing"||p.kind=="control_surface")){auto vel=x.body->get_linear_velocity()-v(model_->state().wind),up=x.body->get_basis().get_column(1).normalized();double speed=vel.length();if(speed>.01){auto dir=vel/speed;double angle=std::asin(std::clamp(double(-dir.dot(up)),-1.,1.));auto lift_dir=(up-dir*up.dot(dir)).normalized();double coefficient=std::clamp(2.5*angle,-1.2,1.2)*std::clamp((1.5-std::abs(angle))/.8,0.,1.);double area=p.dimensions.x*p.dimensions.z*p.scale*p.scale;double pressure=.6*speed*speed*area;x.body->apply_central_force(lift_dir*std::clamp(pressure*coefficient,-1000.,1000.)-dir*std::min(1000.,pressure*(.04+.35*coefficient*coefficient)));}}
            if(!p.anchored&&p.kind=="track"&&p.torque>0){auto axis=x.body->get_basis().get_column(2).normalized();auto query=PhysicsRayQueryParameters3D::create(x.body->get_position(),x.body->get_position()-Vector3(0,p.dimensions.y*.8,0),2);if(!get_world_3d()->get_direct_space_state()->intersect_ray(query).is_empty())x.body->apply_central_force(axis*std::clamp((p.rpm*.025-x.body->get_linear_velocity().dot(axis))*35,-p.torque*5,p.torque*5));}
            if(!p.anchored&&p.kind=="thruster")x.body->apply_central_force(x.body->get_basis().get_column(1).normalized()*p.power*p.thrust*p.live_input);
            if(visual_refresh&&x.display&&camera_->is_position_in_frustum(x.body->get_position())){if(p.kind=="oscilloscope"){String graph;const char* bars[]={"▁","▂","▃","▄","▅","▆","▇","█"};size_t n=p.scope_samples.size(),start=n==120?p.scope_cursor:0;for(size_t i=n>32?n-32:0;i<n;++i){double sample=p.scope_samples[(start+i)%n];graph+=String::utf8(bars[std::clamp(int((sample+1)*3.5),0,7)]);}x.display->set_text(graph+"\n"+String::num(p.sensor_value,2));}else x.display->set_text(String::num(p.kind=="gauge"?p.pressure:p.sensor_value,2));}
            if(visual_refresh&&(p.kind=="lamp"||p.kind=="led")){x.material->set_feature(BaseMaterial3D::FEATURE_EMISSION,p.power>.01);x.material->set_emission(Color(1,.83,.35));}
        }
        for(auto& l:model_->runtime().links)force_link(l,dt);
        auto& cable_links=model_->runtime().links;
        for(auto it=cable_links.begin();it!=cable_links.end();){if(!it->cable_failed){++it;continue;}int a=it->a,b=it->b;for(auto row=cables_.begin();row!=cables_.end();){if(row->a==a&&row->b==b){for(auto* body:row->nodes){std::erase(rope_bodies_,body);remove_child(body);body->queue_free();}row=cables_.erase(row);}else ++row;}it=cable_links.erase(it);message("Cabo rompido por sobrecarga.");recovery_dirty_=true;}
        check_joint_strain();
        consume_impacts(dt);
        specialized_tick(dt);model_->report_loads();geology_tick(dt);
        if(model_->state().terrain.mode==4&&model_->state().terrain.water.enabled){water_clock_+=dt;if(water_clock_>=.1){double elapsed=std::min(water_clock_,1.);water_clock_=0;bool water_ok;{msl::app::ScopeTiming water_timer{water_times_};water_ok=model_->water_step(elapsed);}if(!water_ok){toggle();message("Falha no passo de água; simulação pausada.");return;}refresh_water_mesh();}}
        physics_test_tick();
    }
    void leave_explorer(){if(!explorer_)return;if(touch_overlay_)touch_overlay_->release();remove_child(explorer_);explorer_->queue_free();explorer_=nullptr;explore_move_=Vector3();explore_sprint_=false;update_touch_overlay();camera_update();}
    void toggle_explorer(){
        if(explorer_){if(model_->state().life.survival){message("Sobrevivência usa primeira pessoa.");return;}leave_explorer();return;}
        if(model_->state().terrain.mode!=4){message("Explore no vale.");return;}if(touch_overlay_)touch_overlay_->release();touch_edit_=false;explore_controls_=State{};explore_controls_.touch_layout=model_->state().touch_layout;explore_controls_.touch_deadzone=model_->state().touch_deadzone;explore_controls_.touch_opacity=model_->state().touch_opacity;explore_controls_.touch_size=model_->state().touch_size;const char* names[]={"Esq/dir","Frente","Olhar X","Olhar Y","Pular","Lanterna","Correr","Retornar"};for(int i=0;i<8;++i){auto& q=explore_controls_.panel[i];q.name=names[i];if(i>=4){q.low=0;q.mode=i==5?4:3;}}explore_controls_.panel[5].value=flash_on_?1:0;camera_part_=0;explorer_=memnew(CharacterBody3D);add_child(explorer_);explorer_->set_collision_layer(4);explorer_->set_collision_mask(3);
        auto* col=memnew(CollisionShape3D);Ref<CapsuleShape3D> shape;shape.instantiate();shape->set_radius(.35);shape->set_height(1.7);col->set_shape(shape);explorer_->add_child(col);
        auto& l=model_->state().life;explore_spawn_=Vector3(l.enabled?l.spawn_x:focus_.x,msl::app::surface_height(model_->state().terrain,l.enabled?l.spawn_x:focus_.x,l.enabled?l.spawn_z:focus_.z)+1.1,l.enabled?l.spawn_z:focus_.z);explorer_->set_position(l.enabled?Vector3(l.px,std::max(l.py,msl::app::surface_height(model_->state().terrain,l.px,l.pz)+1.1),l.pz):explore_spawn_);explore_pitch_=0;update_touch_overlay();stream_terrain();
    }
    void explore_tick(double dt){
        if(!explorer_)return;auto* input=Input::get_singleton();Vector3 move=explore_move_+Vector3(explore_controls_.panel[0].value,0,-explore_controls_.panel[1].value);yaw_-=explore_controls_.panel[2].value*dt*2;explore_pitch_=std::clamp(explore_pitch_+explore_controls_.panel[3].value*dt*1.6,-1.45,1.45);move.x+=double(input->is_physical_key_pressed(KEY_D))-double(input->is_physical_key_pressed(KEY_A));move.z+=double(input->is_physical_key_pressed(KEY_S))-double(input->is_physical_key_pressed(KEY_W));
        auto world=Basis(Vector3(0,1,0),yaw_).xform(move).limit_length();auto velocity=explorer_->get_velocity();double speed=(explore_sprint_||input->is_physical_key_pressed(KEY_SHIFT))&&(!model_->state().life.survival||model_->state().life.stamina>1)?7:4;velocity.x=world.x*speed;velocity.z=world.z*speed;
        auto p=explorer_->get_position();auto water=msl::app::sample_water(model_->state().terrain,p.x,p.y,p.z);bool swimming=water.present&&p.y<water.height;velocity.y-=model_->state().gravity*dt*(swimming?.15:1);if(swimming){velocity.y*=std::exp(-2*dt);velocity.x=velocity.x*.6+water.vx*.5;velocity.z=velocity.z*.6+water.vz*.5;}
        if((jump_requested_||input->is_physical_key_pressed(KEY_SPACE))&&(explorer_->is_on_floor()||swimming))velocity.y=swimming?2:5;jump_requested_=false;fall_peak_=std::max(fall_peak_,-double(velocity.y));explorer_->set_velocity(velocity);explorer_->move_and_slide();p=explorer_->get_position();auto& l=model_->runtime().life;if(l.enabled){l.px=p.x;l.py=p.y;l.pz=p.z;double impact=explorer_->is_on_floor()?fall_peak_:0;if(explorer_->is_on_floor()||swimming)fall_peak_=0;int deaths=l.deaths;msl::app::life_tick(l,model_->state().terrain,dt,model_->state().hour,world.length()>.1,swimming&&p.y+.55<water.height,swimming?0:impact);if(l.deaths!=deaths){explorer_->set_position(explore_spawn_);explorer_->set_velocity(Vector3());fall_peak_=0;message("Você morreu e retornou ao ponto inicial.");}recovery_dirty_=true;}
        int extent=msl::app::world_radius(model_->state().terrain);if(p.y<-35||std::abs(p.x)>extent||std::abs(p.z)>extent){if(l.enabled&&l.survival)msl::app::respawn(l,extent);explorer_->set_position(explore_spawn_);explorer_->set_velocity(Vector3());}
        p=explorer_->get_position()+Vector3(0,.55,0);auto dir=Vector3(-std::sin(yaw_)*std::cos(explore_pitch_),std::sin(explore_pitch_),-std::cos(yaw_)*std::cos(explore_pitch_));camera_->set_position(p);camera_->look_at(p+dir);focus_=explorer_->get_position();
    }
    void environment_tick(double dt){
        if(!model_)return;batch_clock_+=dt;if(batch_clock_>=.12){batch_clock_=0;refresh_part_batches();}auto& state=model_->runtime();life_clock_+=dt;if(life_clock_>=.25){life_clock_=0;life_status();}life_render_clock_+=dt;if(state.life.enabled&&(life_dirty_||life_render_clock_>=.35)){life_render_clock_=0;update_life_world();}stream_clock_+=dt;if(stream_clock_>=.2){stream_clock_=0;if(!running_&&!explorer_)stream_terrain();}
        if(rain_){rain_->set_position(camera_->get_position()+Vector3(0,9,0));rain_->set_direction((Vector3(0,-12,0)+v(state.wind)).normalized());rain_->set_emitting(state.terrain.mode==4&&state.weather==2&&graphics_mode_<2);}if(flashlight_){flashlight_->set_position(camera_->get_position());flashlight_->set_visible(flash_on_&&explorer_);}
        if(state.life.enabled&&state.life.rules.weather_cycle&&explorer_){int cycle=int(std::fmod(state.life.age/240,4.));state.weather=cycle==0||cycle==3?0:cycle==1?1:2;state.terrain.water.rain=state.weather==2;}if((running_||explorer_)&&state.day_cycle&&(!state.life.enabled||state.life.rules.daylight_cycle))state.hour=std::fmod(state.hour+dt*24/(state.day_minutes*60),24.);weather_clock_+=dt;if(weather_clock_>=.15&&environment_.is_valid()&&sun_){weather_clock_=0;double daylight=state.terrain.mode==4?std::clamp(std::sin((state.hour-6)*.261799388)*1.25,0.,1.):1;double cloud=state.weather==0?1:state.weather==1?.68:.48;environment_->set_bg_color(Color(.08,.12,.20).lerp(Color(.53,.70,.81),daylight).lerp(Color(.38,.43,.50),(1-cloud)*daylight));environment_->set_ambient_light_energy(.25+daylight*.6*cloud);sun_->set_param(Light3D::PARAM_ENERGY,daylight*cloud*1.1);sun_->set_rotation_degrees(Vector3(-std::max(6.,daylight*65),state.hour*15,0));}
        if(dt>0){frame_times_.add(dt*1000);profile_clock_+=dt;if(profile_clock_>=2){profile_clock_=0;if(running_&&adaptive_&&frame_times_.size()>30){int next=quality_controller_.update(graphics_mode_,frame_times_.stats().p95,physics_times_.stats().p95);if(next!=graphics_mode_)apply_quality(next);}}}diagnostics_clock_+=dt;if(diagnostics_&&diagnostics_clock_>=.5){diagnostics_clock_=0;diagnostics_label_->set_text(performance_line());}benchmark_tick(dt);
    }
    void _process(double dt) override{msl::app::ScopeTiming timing{render_times_};environment_tick(dt);if(camera_part_&&visuals_.contains(camera_part_)){auto* p=model_->find(camera_part_);auto* b=visuals_.at(camera_part_).body;auto axis=-b->get_global_basis().get_column(2).normalized();camera_->set_projection(Camera3D::PROJECTION_PERSPECTIVE);camera_->set_fov(p->camera_fov);auto point=b->get_global_position()+axis*p->dimensions.z*.6;camera_->set_global_position(point);camera_->look_at(point+axis.rotated(b->get_global_basis().get_column(0).normalized(),p->camera_tilt*.01745329252),b->get_global_basis().get_column(1).normalized());}if(!running_||model_->state().life.survival){recovery_clock_+=dt;if(recovery_clock_>=25){recovery_clock_=0;recovery_write();}}if(running_){refresh_+=dt;if(refresh_>=(graphics_mode_==2?.25:graphics_mode_==1?.15:.1)){refresh_=0;draw_links();inspect();}}}
    void _notification(int what){if(what==NOTIFICATION_APPLICATION_FOCUS_OUT||what==NOTIFICATION_APPLICATION_PAUSED){if(benchmark_file_.is_valid())benchmark_file_->flush();finish_gizmo(false);if(touch_overlay_)touch_overlay_->release();touch_=second_touch_=-1;drag_=false;pending_tap_=false;explore_move_=Vector3();explore_sprint_=false;neutral_channels();recovery_write();}}
    void _input(const Ref<InputEvent>& event) override{if(touch_overlay_&&touch_overlay_->is_visible()&&!(library_&&library_->is_visible())&&!(preview_library_&&preview_library_->is_visible())&&!(property_dialog_&&property_dialog_->is_visible())&&!(form_dialog_&&form_dialog_->is_visible())){Ref<InputEventScreenTouch> st=event;if(st.is_valid()){auto pos=touch_overlay_->get_global_transform_with_canvas().affine_inverse().xform(st->get_position());if(st->is_pressed()&&touch_overlay_->begin(st->get_index(),pos)){get_viewport()->set_input_as_handled();return;}if(!st->is_pressed()&&touch_overlay_->owns(st->get_index())){touch_overlay_->end(st->get_index());get_viewport()->set_input_as_handled();return;}}Ref<InputEventScreenDrag> sd=event;if(sd.is_valid()&&touch_overlay_->owns(sd->get_index())){touch_overlay_->move(sd->get_index(),touch_overlay_->get_global_transform_with_canvas().affine_inverse().xform(sd->get_position()));get_viewport()->set_input_as_handled();return;}}if(!gizmo_drag_)return;Ref<InputEventScreenTouch> touch=event;if(touch.is_valid()&&touch->get_index()==gizmo_touch_&&!touch->is_pressed()){finish_gizmo(true);get_viewport()->set_input_as_handled();return;}Ref<InputEventScreenDrag> td=event;if(td.is_valid()&&td->get_index()==gizmo_touch_){update_gizmo(td->get_position());get_viewport()->set_input_as_handled();return;}if(gizmo_touch_==-1){Ref<InputEventMouseButton> mb=event;if(mb.is_valid()&&mb->get_button_index()==MOUSE_BUTTON_LEFT&&!mb->is_pressed()){finish_gizmo(true);get_viewport()->set_input_as_handled();return;}Ref<InputEventMouseMotion> mm=event;if(mm.is_valid()){update_gizmo(mm->get_position());get_viewport()->set_input_as_handled();}}}
    void _unhandled_input(const Ref<InputEvent>& event) override{
        if(!model_||(library_&&library_->is_visible())||(preview_library_&&preview_library_->is_visible())||(property_dialog_&&property_dialog_->is_visible())||(form_dialog_&&form_dialog_->is_visible())){touch_=second_touch_=-1;drag_=false;return;}
        Ref<InputEventScreenTouch> t=event;if(t.is_valid()){
            if(t->is_pressed()&&touch_<0&&!gizmo_drag_&&begin_gizmo(t->get_position(),t->get_index())){get_viewport()->set_input_as_handled();return;}
            if(t->is_pressed()&&touch_<0){touch_=t->get_index();pointer_=t->get_position();moved_=false;}
            else if(t->is_pressed()&&second_touch_<0&&t->get_index()!=touch_){second_touch_=t->get_index();second_pointer_=t->get_position();pinch_distance_=pointer_.distance_to(second_pointer_);moved_=true;}
            else if(!t->is_pressed()&&t->get_index()==second_touch_){second_touch_=-1;moved_=true;}
            else if(!t->is_pressed()&&touch_==t->get_index()){if(!moved_)tap(t->get_position());touch_=-1;if(second_touch_>=0){touch_=second_touch_;second_touch_=-1;pointer_=second_pointer_;moved_=true;}}return;
        }
        Ref<InputEventScreenDrag> sd=event;if(sd.is_valid()){if(second_touch_>=0&&(sd->get_index()==touch_||sd->get_index()==second_touch_)){if(sd->get_index()==touch_)pointer_=sd->get_position();else second_pointer_=sd->get_position();double next=pointer_.distance_to(second_pointer_);if(next>10&&pinch_distance_>10){distance_=std::clamp(distance_*pinch_distance_/next,2.,100.);camera_update();}pinch_distance_=next;return;}if(sd->get_index()==touch_){if(sd->get_position().distance_to(pointer_)>8)moved_=true;if(moved_)orbit(sd->get_relative());}return;}
        if(OS::get_singleton()->has_feature("mobile"))return; // no duplicate emulated mouse clicks
        Ref<InputEventKey> key=event;if(key.is_valid()&&key->is_pressed()&&!key->is_echo()&&explorer_&&model_->state().life.enabled){int code=int(key->get_physical_keycode());if(code>=int(KEY_1)&&code<=int(KEY_8)){action(145+code-int(KEY_1));get_viewport()->set_input_as_handled();return;}}
        Ref<InputEventMouseButton> mb=event;if(mb.is_valid()){
            if(mb->is_pressed()&&mb->get_button_index()==MOUSE_BUTTON_WHEEL_UP){action(14);return;}if(mb->is_pressed()&&mb->get_button_index()==MOUSE_BUTTON_WHEEL_DOWN){action(15);return;}
            if(mb->get_button_index()==MOUSE_BUTTON_LEFT||mb->get_button_index()==MOUSE_BUTTON_RIGHT){
                if(mb->is_pressed()){if(mb->get_button_index()==MOUSE_BUTTON_LEFT&&begin_gizmo(mb->get_position(),-1)){get_viewport()->set_input_as_handled();return;}drag_=true;pointer_=mb->get_position();moved_=mb->get_button_index()==MOUSE_BUTTON_RIGHT;}
                else if(drag_){if(!moved_)tap(mb->get_position());drag_=false;}
            }return;
        }
        Ref<InputEventMouseMotion> mm=event;if(mm.is_valid()&&drag_){if(mm->get_position().distance_to(pointer_)>8)moved_=true;if(moved_)orbit(mm->get_relative());}
    }
};
}
