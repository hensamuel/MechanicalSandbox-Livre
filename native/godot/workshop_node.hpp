#pragma once
#include "msl/workshop.hpp"
#include <godot_cpp/classes/node3d.hpp>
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
#include <godot_cpp/classes/cylinder_mesh.hpp>
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/standard_material3d.hpp>
#include <godot_cpp/classes/immediate_mesh.hpp>
#include <godot_cpp/classes/world_environment.hpp>
#include <godot_cpp/classes/environment.hpp>
#include <godot_cpp/classes/canvas_layer.hpp>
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
    struct Visual {MSLImpactBody* body=nullptr;MeshInstance3D* mesh=nullptr;Ref<StandardMaterial3D> material;Node3D* rotor=nullptr;Label3D* display=nullptr;Vector3 previous_velocity;};
    std::unique_ptr<Model> model_;
    std::unordered_map<int,Visual> visuals_;
    State before_;
    std::vector<State> undo_,redo_;
    std::vector<int> group_;
    bool multi_=false;
    int library_mode_=0;
    ConfirmationDialog* property_dialog_=nullptr;
    TextEdit* property_text_=nullptr;
    LineEdit* search_=nullptr;
    std::vector<int> catalog_indices_;
    double recovery_clock_=0;
    bool recovery_dirty_=false;
    int recovery_slot_=0;
    bool has_before_=false;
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
    Vector3 explore_spawn_,explore_move_;
    double explore_pitch_=0,geology_clock_=0;
    bool jump_requested_=false,flash_on_=false;
    int second_touch_=-1;
    Vector2 second_pointer_;
    double pinch_distance_=0;
    std::vector<std::pair<RigidBody3D*,double>> debris_;
    bool simulation_dirty_=true;
    std::unordered_map<std::string,Ref<Mesh>> mesh_cache_;
    std::unordered_map<std::string,Ref<Shape3D>> shape_cache_;
    Camera3D* camera_=nullptr;
    Node3D* terrain_root_=nullptr;
    MeshInstance3D* dynamic_water_=nullptr;
    std::vector<msl_vertex> last_water_mesh_;
    double water_clock_=0,stream_clock_=0,weather_clock_=0,profile_clock_=0;
    std::future<std::vector<msl::app::TerrainMesh>> prefetch_;
    std::map<msl::app::SectorKey,std::vector<msl_vertex>> prefetched_;
    uint64_t terrain_revision_=0,prefetch_revision_=0;
    int worker_mode_=0,graphics_mode_=0,slow_windows_=0,fast_windows_=0;
    bool adaptive_=true;
    std::vector<double> frame_times_;
    DirectionalLight3D* sun_=nullptr;
    Ref<Environment> environment_;
    std::map<msl::app::SectorKey,std::vector<StaticBody3D*>> scenery_;
    std::map<msl::app::SectorKey,StaticBody3D*> terrain_tiles_;
    std::map<msl::app::VoxelKey,StaticBody3D*> mine_tiles_;
    Ref<StandardMaterial3D> terrain_material_,rock_material_,water_material_;
    OptionButton* terrain_select_=nullptr;
    VBoxContainer* terrain_controls_=nullptr;
    FileDialog* library_=nullptr;
    bool library_save_=false;
    bool library_external_=false,editing_link_=false;
    int property_link_index_=-1;
    int terrain_tool_=0;
    bool pan_=false,pending_tap_=false;
    Vector2 pending_point_;
    Label* status_=nullptr;
    Label* inspection_=nullptr;
    Button* play_=nullptr;
    OptionButton* catalog_=nullptr;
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
    static constexpr const char* kinds_[]={"wire","shaft","gear","belt","cross_belt","chain","terminal_p","terminal_n","hose","fluid_actuator","planet_ring","diff_left","diff_right","rope","spring","signal","bevel_drive","worm_drive","damper","weld","hinge","pin","slider","suspension","actuator","servo_joint","linear_drive","winch_cable","winch_guide","physical_rope","water_intake","water_outlet"};
    static constexpr const char* link_labels_[]={"Cabo elétrico","Eixo","Engrenamento","Correia","Correia cruzada","Corrente","Terminal +","Terminal −","Mangueira","Haste","Coroa planetária","Diferencial E","Diferencial D","Corda","Mola","Sinal","Cônica","Sem-fim","Amortecedor","Solda","Dobradiça","Pino","Deslizante","Suspensão","Atuador","Servo","Saída linear","Cabo de guincho","Polia-guia","Corda física","Captação","Descarga"};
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
    void camera_update(){
        if(!camera_||explorer_)return;camera_part_=0;camera_->set_fov(65);
        camera_->set_position(focus_+Vector3(std::sin(yaw_)*std::cos(pitch_),std::sin(pitch_),std::cos(yaw_)*std::cos(pitch_))*distance_);
        camera_->look_at(focus_);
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
    void ui(){
        auto* canvas=memnew(CanvasLayer);add_child(canvas);
        auto* top=memnew(VBoxContainer);canvas->add_child(top);
        top->set_anchors_and_offsets_preset(Control::PRESET_TOP_WIDE);top->set_offset(SIDE_LEFT,12);top->set_offset(SIDE_RIGHT,-12);top->set_offset(SIDE_TOP,12);
        auto* r=scroll_row(top);
        catalog_=memnew(OptionButton);catalog_->set_custom_minimum_size(Vector2(170,44));r->add_child(catalog_);
        for(auto& s:msl::app::catalog()){catalog_indices_.push_back(int(catalog_indices_.size()));catalog_->add_item(s.name);}
        search_=memnew(LineEdit);search_->set_placeholder("Buscar peça");search_->set_custom_minimum_size(Vector2(130,44));r->add_child(search_);search_->connect("text_changed",Callable(this,"filter_catalog"));
        button(r,"Adicionar",1);button(r,"Selecionar",2);
        links_=memnew(OptionButton);links_->set_custom_minimum_size(Vector2(155,44));r->add_child(links_);
        for(auto* s:link_labels_)links_->add_item(s);
        button(r,"Conectar",3);play_=button(r,"Simular",4);button(r,"Reset",5);
        auto* bottom=memnew(VBoxContainer);canvas->add_child(bottom);
        bottom->set_anchors_and_offsets_preset(Control::PRESET_BOTTOM_WIDE);bottom->set_offset(SIDE_LEFT,12);bottom->set_offset(SIDE_RIGHT,-12);bottom->set_offset(SIDE_BOTTOM,-12);bottom->set_offset(SIDE_TOP,-205);
        status_=memnew(Label);status_->set_text("Oficina C++ experimental • toque no chão para adicionar; arraste para orbitar.");bottom->add_child(status_);
        inspection_=memnew(Label);bottom->add_child(inspection_);
        auto* edit=scroll_row(bottom);
        button(edit,"←",6);button(edit,"→",7);button(edit,"↑",8);button(edit,"↓",9);button(edit,"Girar",10);button(edit,"Fixar",11);button(edit,"Ligar",12);button(edit,"Excluir",13);
        button(edit,"Zoom +",14);button(edit,"Zoom −",15);
        auto* file=scroll_row(bottom);
        button(file,"Exemplo",16);button(file,"Limpar",17);button(file,"Salvar",18);button(file,"Abrir",19);
        button(file,"RPM −",20);button(file,"RPM +",21);button(file,"Atribuir canal",22);
        auto* controls=scroll_row(bottom);
        channel_select_=memnew(OptionButton);controls->add_child(channel_select_);
        for(int i=0;i<8;++i)channel_select_->add_item(String("Canal ")+String::num_int64(i+1));
        channel_select_->connect("item_selected",Callable(this,"select_channel"));
        slider_=memnew(HSlider);slider_->set_min(-1);slider_->set_max(1);slider_->set_step(.01);slider_->set_custom_minimum_size(Vector2(150,44));controls->add_child(slider_);
        slider_->connect("value_changed",Callable(this,"channel"));
        program_=memnew(LineEdit);program_->set_placeholder("Programa RPN do controlador");program_->set_custom_minimum_size(Vector2(240,44));controls->add_child(program_);
        program_->connect("text_submitted",Callable(this,"set_program"));program_->hide();
        button(controls,"Modo / fluido",23);button(controls,"Controle −",24);button(controls,"Controle +",25);
        button(file,"Terreno",26);
        terrain_controls_=memnew(VBoxContainer);bottom->add_child(terrain_controls_);
        auto* terrain_row=scroll_row(terrain_controls_);
        terrain_select_=memnew(OptionButton);terrain_row->add_child(terrain_select_);
        for(auto* name:{"Oficina plana","Obstáculos","Rampa","Baixa aderência","Vale aberto"})terrain_select_->add_item(name);
        terrain_select_->connect("item_selected",Callable(this,"select_terrain"));
        button(terrain_row,"Escavar",27);button(terrain_row,"Elevar",28);button(terrain_row,"Minerar",29);button(terrain_row,"Orbitar / mover",30);
        auto* joint_row=scroll_row(terrain_controls_);
        button(joint_row,"Junta: eixo",31);button(joint_row,"Limite",32);button(joint_row,"Ruptura",33);button(joint_row,"Desconectar",34);
        auto* water_row=scroll_row(terrain_controls_);
        button(water_row,"Água",35);button(water_row,"Subsolo",36);button(water_row,"Chuva",37);button(water_row,"Adicionar água",38);button(water_row,"Vale amplo",55);button(water_row,"Clima",56);button(water_row,"Dia/noite",57);button(water_row,"Destruição",58);button(water_row,"CPU",59);button(water_row,"Gráficos",60);button(water_row,"Adaptativo",61);button(water_row,"Diagnóstico",62);button(water_row,"Geologia",63);button(water_row,"Fragmentos",64);button(water_row,"Explorar",65);button(water_row,"Lanterna",66);button(water_row,"Pular",67);button(water_row,"Caminhar",68);button(water_row,"Parar",69);
        terrain_controls_->hide();
        button(file,"Salvar como",39);button(file,"Biblioteca",40);button(edit,"Câmera",41);
        button(edit,"Desfazer",42);button(edit,"Refazer",43);button(edit,"Grupo",44);button(edit,"Duplicar",45);button(edit,"Propriedades",46);button(edit,"Girar X",47);button(edit,"Girar Z",48);button(edit,"Frente",49);button(edit,"Trás",50);button(edit,"Multisseleção",51);
        button(file,"Salvar montagem",52);button(file,"Inserir montagem",53);button(file,"Recuperar",54);button(file,"Importar cópia",70);button(file,"Exportar cópia",71);button(edit,"Propriedades da junta",72);button(edit,"Grade",73);button(edit,"Conexões",74);
        library_=memnew(FileDialog);canvas->add_child(library_);library_->set_access(FileDialog::ACCESS_USERDATA);library_->add_filter("*.msl","Oficinas MechanicalSandbox");
        library_->connect("file_selected",Callable(this,"library_selected"));
        property_dialog_=memnew(ConfirmationDialog);canvas->add_child(property_dialog_);property_dialog_->set_title("Propriedades da peça (JSON)");property_text_=memnew(TextEdit);property_text_->set_custom_minimum_size(Vector2(440,300));property_dialog_->add_child(property_text_);property_dialog_->connect("confirmed",Callable(this,"apply_properties"));
    }
    void filter_catalog(const String& query){
        catalog_->clear();catalog_indices_.clear();auto& all=msl::app::catalog();auto needle=query.to_lower();
        for(size_t i=0;i<all.size();++i)if(String(all[i].name).to_lower().contains(needle)||String(all[i].kind).contains(needle)){catalog_indices_.push_back(int(i));catalog_->add_item(all[i].name);}
        if(!catalog_indices_.empty())catalog_->select(0);
    }
    void checkpoint(){if(running_)return;clear_joints();if(undo_.size()>=30)undo_.erase(undo_.begin());undo_.push_back(model_->state());redo_.clear();recovery_dirty_=true;simulation_dirty_=true;has_before_=false;}
    void history(bool redo){
        if(running_)return;auto& from=redo?redo_:undo_;auto& to=redo?undo_:redo_;if(from.empty()){message("Sem histórico.");return;}
        to.push_back(model_->state());if(to.size()>30)to.erase(to.begin());auto next=std::move(from.back());from.pop_back();auto err=model_->replace(std::move(next));if(!err.empty()){message(gs(err));return;}has_before_=false;recovery_dirty_=true;group_.clear();rebuild();message(redo?"Ação refeita.":"Ação desfeita.");
    }
    void select_group(std::vector<int> ids){
        group_=std::move(ids);if(group_.empty()){select(0);return;}select(group_.front());
    }
    void open_properties(){
        editing_link_=false;property_dialog_->set_title("Propriedades da peça (JSON)");if(!selected_)return;Array parts=encode_state()["parts"];for(int i=0;i<parts.size();++i){Dictionary row=parts[i];if(int(row["id"])==selected_){property_text_->set_text(JSON::stringify(row,"  "));property_dialog_->popup_centered_ratio(.85);return;}}
    }
    void open_link_properties(){if(!selected_)return;Array links=encode_state()["links"];for(int i=links.size()-1;i>=0;--i){Dictionary row=links[i];if(int(row["a"])==selected_||int(row["b"])==selected_){editing_link_=true;property_link_index_=i;property_dialog_->set_title("Propriedades da conexão (JSON)");property_text_->set_text(JSON::stringify(row,"  "));property_dialog_->popup_centered_ratio(.85);return;}}message("Selecione uma peça conectada.");}
    String envelope(const Dictionary& data,const String& kind="world"){String payload=JSON::stringify(data);Dictionary e;e["format"]="MechanicalSandbox-Livre";e["schema"]=1;e["kind"]=kind;e["payload"]=payload;e["sha256"]=payload.sha256_text();return JSON::stringify(e);}
    void apply_properties(){
        if(running_||!selected_)return;Variant parsed=JSON::parse_string(property_text_->get_text());if(parsed.get_type()!=Variant::DICTIONARY){message("JSON inválido.");return;}
        Dictionary row=parsed;if(editing_link_){Dictionary world=encode_state();Array links=world["links"];if(property_link_index_<0||property_link_index_>=links.size()){message("Conexão inválida.");return;}Dictionary old=links[property_link_index_];if(!integer(row.get("a",Variant()))||!integer(row.get("b",Variant()))||int(row["a"])!=int(old["a"])||int(row["b"])!=int(old["b"])||String(row.get("kind",""))!=String(old["kind"])){message("Não altere origem, destino ou tipo da conexão.");return;}links[property_link_index_]=row;world["links"]=links;State next;auto err=decode(envelope(world),next);if(!err.is_empty()){message(err);return;}int selected=selected_;checkpoint();model_->replace(std::move(next));rebuild();select(selected);message("Conexão atualizada.");return;}Variant id=row.get("id",Variant());if(!integer(id)||int(id)!=selected_){message("Não altere o ID da peça.");return;}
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
        mesh.instantiate();mesh->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES,arrays);mesh->surface_set_material(0,mat);return mesh;
    }
    StaticBody3D* tile(const std::vector<msl_vertex>& verts,const Ref<StandardMaterial3D>& mat){
        auto* body=memnew(StaticBody3D);terrain_root_->add_child(body);body->set_collision_layer(2);
        auto mesh=make_mesh(verts,mat);if(mesh.is_null())return body;
        auto* visual=memnew(MeshInstance3D);visual->set_mesh(mesh);body->add_child(visual);
        auto shape=mesh->create_trimesh_shape();if(shape.is_valid()){shape->set_backface_collision_enabled(true);auto* col=memnew(CollisionShape3D);col->set_shape(shape);body->add_child(col);}
        return body;
    }
    void invalidate_terrain(){++terrain_revision_;prefetched_.clear();}
    void install_tiles(const std::vector<msl::app::SectorKey>& keys){
        std::vector<msl::app::TerrainMesh> batches;std::vector<msl::app::SectorKey> missing;for(auto k:keys){auto it=prefetched_.find(k);if(it==prefetched_.end())missing.push_back(k);else{batches.push_back({k,std::move(it->second)});prefetched_.erase(it);}}auto generated=model_->terrain_batch(missing);for(auto& batch:generated)batches.push_back(std::move(batch));
        for(auto& batch:batches){
            if(auto old=terrain_tiles_.find(batch.key);old!=terrain_tiles_.end()){terrain_root_->remove_child(old->second);old->second->queue_free();}
            terrain_tiles_[batch.key]=tile(batch.vertices,terrain_material_);sync_scenery(batch.key);
        }
    }
    void sync_scenery(msl::app::SectorKey key){
        auto& old=scenery_[key];for(auto* body:old){terrain_root_->remove_child(body);body->queue_free();}old.clear();
        auto& state=model_->state().terrain;std::mt19937 rng(uint32_t(state.seed)^(uint32_t(key[0])*73856093u)^(uint32_t(key[1])*19349663u));std::uniform_real_distribution<double> dist(2,22),scale(.7,1.4);
        for(int i=0;i<3;++i){double x=key[0]+dist(rng),z=key[1]+dist(rng),s=scale(rng);std::string id=std::to_string(key[0])+":"+std::to_string(key[1])+":"+std::to_string(i);
            if((std::abs(x)<12&&std::abs(z)<12)||(x>=16&&x<=64&&std::abs(z)<10)||(x>=22&&x<=50&&z>=22&&z<=50)||msl::app::base_water(state,x,z).present||std::abs(x+27-std::sin(z*.055)*8)<11)continue;
            auto damage=state.scenery_damage.find(id);if(damage!=state.scenery_damage.end()&&damage->second>=1)continue;bool tree=i!=0;Vector3 size=tree?Vector3(.48,3,.48)*s:Vector3(1.7,1.1,1.4)*s;
            auto* body=solid(Vector3(x,msl::app::surface_height(state,x,z)+size.y*.5,z),size,tree?Color(.48,.39,.28):Color(.55,.57,.53));body->set_meta("scenery_id",gs(id));old.push_back(body);
            if(tree){auto* crown=memnew(MeshInstance3D);Ref<BoxMesh> box;box.instantiate();box->set_size(Vector3(1.8,1.5,1.8)*s);crown->set_mesh(box);crown->set_position(Vector3(0,size.y*.45,0));Ref<StandardMaterial3D> mat;mat.instantiate();mat->set_albedo(Color(.33,.48,.29));crown->set_material_override(mat);crown->set_visibility_range_end(graphics_mode_==2?30:graphics_mode_==1?55:90);body->add_child(crown);}
        }
    }
    void stream_terrain(){
        auto& state=model_->state().terrain;if(state.mode!=4||!state.wide)return;
        if(prefetch_.valid()&&prefetch_.wait_for(std::chrono::seconds(0))==std::future_status::ready){auto result=prefetch_.get();if(prefetch_revision_==terrain_revision_)for(auto& batch:result)if(prefetched_.size()<64&&!terrain_tiles_.contains(batch.key))prefetched_[batch.key]=std::move(batch.vertices);}
        std::set<msl::app::SectorKey> want,retain;int radius=graphics_mode_==2?1:2;
        auto add=[&](double x,double z,int r){for(auto k:msl::app::region_sectors(x,z,r,true))want.insert(k);for(auto k:msl::app::region_sectors(x,z,r+1,true))retain.insert(k);};
        add(focus_.x,focus_.z,radius);if(camera_part_)add(camera_->get_position().x,camera_->get_position().z,radius);for(auto& p:model_->state().parts)add(p.position.x,p.position.z,1);
        std::vector<msl::app::SectorKey> missing;for(auto k:want)if(!terrain_tiles_.contains(k))missing.push_back(k);install_tiles(missing);
        for(auto it=terrain_tiles_.begin();it!=terrain_tiles_.end();){if(retain.contains(it->first)){++it;continue;}auto k=it->first;terrain_root_->remove_child(it->second);it->second->queue_free();it=terrain_tiles_.erase(it);for(auto* body:scenery_[k]){terrain_root_->remove_child(body);body->queue_free();}scenery_.erase(k);}
        if(!prefetch_.valid()){std::vector<msl::app::SectorKey> keys;for(auto k:msl::app::region_sectors(focus_.x,focus_.z,radius+1,true))if(!terrain_tiles_.contains(k)&&!prefetched_.contains(k))keys.push_back(k);
            if(!keys.empty()){if(keys.size()>8)keys.resize(8);auto snapshot=state;prefetch_revision_=terrain_revision_;prefetch_=std::async(std::launch::async,[snapshot=std::move(snapshot),keys=std::move(keys)](){std::unique_ptr<msl_context,decltype(&msl_destroy)> context(msl_create(1),msl_destroy);return msl::app::generate_terrain(context.get(),snapshot,keys);});}}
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
        terrain_root_=memnew(Node3D);add_child(terrain_root_);terrain_tiles_.clear();mine_tiles_.clear();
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
        if(model_->state().terrain.wide)stream_terrain();else install_tiles(msl::app::all_sectors());for(auto k:msl::app::mine_chunks())install_mine(k);
        solid(Vector3(40,-.3,0),Vector3(44,.6,8),Color(.41,.42,.39));
        for(int side:{-1,1})solid(Vector3(40,1.8,4.2*side),Vector3(33,3.6,.8),Color(.46,.46,.43));
        solid(Vector3(40,3.9,0),Vector3(29,.6,8.8),Color(.46,.46,.43));
        auto water=make_mesh(msl::app::base_water_mesh(model_->state().terrain.wide),water_material_);if(water.is_valid()){auto* visual=memnew(MeshInstance3D);visual->set_mesh(water);terrain_root_->add_child(visual);}
        dynamic_water_=memnew(MeshInstance3D);terrain_root_->add_child(dynamic_water_);refresh_water_mesh();
    }
    void terrain_tap(Vector2 point){
        auto o=camera_->project_ray_origin(point),dir=camera_->project_ray_normal(point);
        auto world=get_world_3d();if(world.is_null())return;
        auto query=PhysicsRayQueryParameters3D::create(o,o+dir*300,2);
        Dictionary hit=world->get_direct_space_state()->intersect_ray(query);
        if(hit.is_empty()){message("Nenhuma superfície encontrada.");return;}
        Vector3 p=hit["position"],normal=hit["normal"];
        auto& state=model_->runtime().terrain;
        if(terrain_tool_==4){checkpoint();double moved=msl::app::add_water(state,p.x+normal.x*.05,p.y+normal.y*.05,p.z+normal.z*.05,4);refresh_water_mesh();message(moved>0?"Água adicionada: "+String::num(moved,2)+" m³":"Local não aceita água.");return;}
        if(terrain_tool_==1||terrain_tool_==2){checkpoint();invalidate_terrain();auto keys=msl::app::sculpt(state,p.x,p.z,4,terrain_tool_==1?-1.:1.);install_tiles(keys);message(keys.empty()?"Área protegida ou sem alteração.":"Terreno atualizado.");return;}
        if(terrain_tool_==3){
            checkpoint();auto c=p-normal*.08;msl::app::VoxelKey key={int(std::floor((c.x-24)/2)),int(std::floor((c.y+8)/2)),int(std::floor((c.z-24)/2))};
            if(msl::app::carve(state,key)){
                std::set<msl::app::VoxelKey> chunks;for(auto delta:std::array<msl::app::VoxelKey,7>{{{0,0,0},{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}}}){
                    auto q=key;for(int i=0;i<3;++i)q[i]+=delta[i];if(q[0]<0||q[0]>=12||q[1]<0||q[1]>=7||q[2]<0||q[2]>=12)continue;for(int& x:q)x=x/4*4;chunks.insert(q);
                }for(auto k:chunks)install_mine(k);message("Rocha removida.");
            }else message("Não é uma célula escavável.");return;
        }
        if(placing_){
            if(catalog_indices_.empty()){message("Nenhuma peça encontrada.");return;}checkpoint();auto& s=msl::app::catalog()[size_t(catalog_indices_[size_t(std::max(0,catalog_->get_selected()))])];double snap=model_->state().snap_step;p.x=std::round(p.x/snap)*snap;p.z=std::round(p.z/snap)*snap;p.y+=s.size.y*.5;
            int id=model_->add(s.kind,plain(p));if(!id){message("Limite de peças atingido.");return;}build_part(*model_->find(id));select(id);
        }
    }
    void build_part(const Part& p){
        auto* s=msl::app::spec(p.kind);if(!s)return;
        Visual x;x.body=memnew(MSLImpactBody);x.body->set_contact_monitor(true);x.body->set_max_contacts_reported(8);x.body->set_name(String("Peca_")+String::num_int64(p.id));
        x.body->set_collision_mask(3);x.body->set_mass(p.mass);x.body->set_gravity_scale(model_->state().gravity/9.8);x.body->set_freeze_enabled(true);add_child(x.body);
        x.body->set_position(v(p.position));x.body->set_rotation(v(p.rotation));
        Vector3 size=v(p.dimensions)*p.scale;
        bool round=p.kind=="gear"||p.kind=="wheel"||p.kind=="pulley"||p.kind=="sprocket"||p.kind=="flywheel"||p.kind=="axle"||p.kind=="tube"||p.kind=="drill"||p.kind=="spring"||p.kind=="piston"||p.kind=="hydraulic"||p.kind=="pneumatic"||p.kind=="strut";
        const bool wheel=p.kind=="wheel";
        std::string key=p.kind+":"+std::to_string(size.x)+":"+std::to_string(size.y)+":"+std::to_string(size.z);
        Ref<PhysicsMaterial> pm;pm.instantiate();pm->set_friction(p.friction);pm->set_bounce(p.bounce);x.body->set_physics_material_override(pm);
        x.material.instantiate();x.material->set_albedo(p.finish_color.empty()?color(s->color):Color::from_string(gs(p.finish_color),color(s->color)));if(p.roughness>=0)x.material->set_roughness(p.roughness);if(p.metallic>=0)x.material->set_metallic(p.metallic);
        x.rotor=memnew(Node3D);x.body->add_child(x.rotor);x.mesh=memnew(MeshInstance3D);x.rotor->add_child(x.mesh);
        auto add_box=[&](Vector3 size,Vector3 position){auto* col=memnew(CollisionShape3D);Ref<BoxShape3D> shape;shape.instantiate();shape->set_size(size);col->set_shape(shape);col->set_position(position);x.body->add_child(col);auto* mesh=memnew(MeshInstance3D);Ref<BoxMesh> box;box.instantiate();box->set_size(size);mesh->set_mesh(box);mesh->set_position(position);mesh->set_material_override(x.material);x.body->add_child(mesh);};
        if(p.kind=="bucket"){
            double t=std::min({.12f,size.x*.15f,size.y*.15f,size.z*.15f});add_box(Vector3(size.x,t,size.z),Vector3(0,-size.y/2+t/2,0));
            for(int side:{-1,1})add_box(Vector3(t,size.y,size.z),Vector3(side*(size.x-t)/2,0,0));
            add_box(Vector3(size.x,size.y,t),Vector3(0,0,-(size.z-t)/2));
            add_box(Vector3(size.x,size.y*.25,t),Vector3(0,-size.y*.375,(size.z-t)/2));
        }else{
            auto* col=memnew(CollisionShape3D);Ref<Shape3D> shape;Ref<Mesh> mesh;
            if(auto it=shape_cache_.find(key);it!=shape_cache_.end()){shape=it->second;mesh=mesh_cache_.at(key);}
            else{
                if(round){
                    double radius=wheel?std::min(size.x,size.y)*.5:std::min(size.x,size.z)*.5,height=wheel?size.z:size.y;
                    Ref<CylinderShape3D> cylinder;cylinder.instantiate();cylinder->set_radius(radius);cylinder->set_height(height);shape=cylinder;
                    Ref<CylinderMesh> visual;visual.instantiate();visual->set_top_radius(p.kind=="drill"?radius*.15:radius);visual->set_bottom_radius(radius);visual->set_height(height);visual->set_radial_segments(24);mesh=visual;
                }else{
                    Ref<BoxShape3D> box;box.instantiate();box->set_size(size);shape=box;Ref<BoxMesh> visual;visual.instantiate();visual->set_size(size);mesh=visual;
                }
                if(shape_cache_.size()>=256){shape_cache_.clear();mesh_cache_.clear();}shape_cache_[key]=shape;mesh_cache_[key]=mesh;
            }
            col->set_shape(shape);x.body->add_child(col);x.mesh->set_mesh(mesh);x.mesh->set_material_override(x.material);
            if(wheel){col->set_rotation(Vector3(1.5707963,0,0));x.mesh->set_rotation(Vector3(1.5707963,0,0));}
        }
        if(p.kind=="gripper"){for(int side:{-1,1})add_box(Vector3(size.x*.18,size.y*.75,size.z*.55),Vector3(side*size.x*.42,-size.y*.65,size.z*.25));}
        // A small rotation marker makes RPM visually inspectable on symmetric wheels/gears.
        if(s->rotor){auto* marker=memnew(MeshInstance3D);Ref<BoxMesh> mesh;mesh.instantiate();mesh->set_size(Vector3(size.x*.35,.045,.06));marker->set_mesh(mesh);marker->set_position(Vector3(size.x*.18,size.y*.5+.025,0));Ref<StandardMaterial3D> mm;mm.instantiate();mm->set_albedo(Color(.92,.94,.98));marker->set_material_override(mm);x.rotor->add_child(marker);}
        if(p.kind=="display"||p.kind=="meter"||p.kind=="voltmeter"||p.kind=="torque_meter"||p.kind=="gauge"){
            x.display=memnew(Label3D);x.display->set_text("0");x.display->set_font_size(40);x.display->set_pixel_size(.004);x.display->set_position(Vector3(0,size.y*.6,0));x.display->set_billboard_mode(BaseMaterial3D::BILLBOARD_ENABLED);x.body->add_child(x.display);
        }
        visuals_.emplace(p.id,x);
    }
    void clear_joints(){ropes_.clear();cables_.clear();for(auto* j:rope_joints_){remove_child(j);j->queue_free();}rope_joints_.clear();for(auto* b:rope_bodies_){remove_child(b);b->queue_free();}rope_bodies_.clear();held_.clear();for(auto& j:joints_){remove_child(j.node);j.node->queue_free();}joints_.clear();}
    void remove_visuals(){
        simulation_dirty_=true;camera_part_=0;clear_joints();for(auto& pair:debris_){remove_child(pair.first);pair.first->queue_free();}debris_.clear();
        for(auto& [id,x]:visuals_){remove_child(x.body);x.body->queue_free();}visuals_.clear();
    }
    void rebuild(){remove_visuals();rebuild_terrain();for(auto& p:model_->state().parts)build_part(p);selected_=origin_=terrain_tool_=0;placing_=linking_=false;pending_tap_=false;draw_links();inspect();}
    void select(int id){
        selected_=id;if(!multi_&&id&&(std::find(group_.begin(),group_.end(),id)==group_.end()))group_={id};if(!id)group_.clear();if(program_){auto* p=model_->find(id);program_->set_visible(p&&p->kind=="controller");if(p&&p->kind=="controller")program_->set_text(gs(p->program));}for(auto& [i,x]:visuals_){auto* p=model_->find(i);if(p)x.material->set_albedo((i==id||std::find(group_.begin(),group_.end(),i)!=group_.end())?Color(.75,.60,1):(p->finish_color.empty()?color(msl::app::spec(p->kind)->color):Color::from_string(gs(p->finish_color),color(msl::app::spec(p->kind)->color))));}inspect();
    }
    void inspect(){
        if(!inspection_)return;auto* p=model_->find(selected_);
        if(!p){if(program_)program_->hide();inspection_->set_text(String::num_int64(model_->state().parts.size())+" peças • "+String::num_int64(model_->state().links.size())+" conexões");return;}
        inspection_->set_text(String(msl::app::spec(p->kind)->name)+" #"+String::num_int64(p->id)+" | "+String::num(p->rpm,1)+" RPM | "+String::num(p->torque,1)+" Nm | "+String::num(p->measured_voltage,2)+" V | "+String::num(p->pressure,1)+" kPa | "+(p->anchored?"Fixa":"Livre")+" | canal "+String::num_int64(p->channel)+" | sinal "+String::num(p->signal,2)+(p->program_error.empty()?String():String(" | ")+gs(p->program_error)));
    }
    void draw_links(){
        if(line_mesh_.is_null())return;line_mesh_->clear_surfaces();if(!model_->state().show_links)return;
        if(model_->state().links.empty())return;
        line_mesh_->surface_begin(Mesh::PRIMITIVE_LINES,line_material_);
        for(auto& l:model_->state().links){
            auto a=visuals_.find(l.a),b=visuals_.find(l.b);if(a==visuals_.end()||b==visuals_.end())continue;
            auto c=l.kind=="wire"||l.kind=="terminal_p"||l.kind=="terminal_n"?Color(.95,.76,.28):l.kind=="hose"?Color(.35,.72,1):Color(.80,.60,1);
            auto segment=[&](Vector3 from,Vector3 to){line_mesh_->surface_set_color(c);line_mesh_->surface_add_vertex(from);line_mesh_->surface_set_color(c);line_mesh_->surface_add_vertex(to);};
            if(l.kind=="winch_cable"){Vector3 last=a->second.body->get_position();if(auto* row=cable(l.a,l.b)){for(auto* node:row->nodes){segment(last,node->get_position());last=node->get_position();}}else for(auto& guide:model_->state().links)if(guide.kind=="winch_guide"&&guide.a==l.a&&visuals_.contains(guide.b)){auto point=visuals_.at(guide.b).body->get_position();segment(last,point);last=point;}segment(last,b->second.body->get_position());}else segment(a->second.body->get_position(),b->second.body->get_position());
        }line_mesh_->surface_end();
    }
    int pick(Vector2 point){
        int id=0;float best=42.f;
        for(auto& [i,x]:visuals_){auto p=x.body->get_global_position();if(camera_->is_position_behind(p))continue;float d=camera_->unproject_position(p).distance_to(point);if(d<best){best=d;id=i;}}
        return id;
    }
    void tap(Vector2 point){
        if(explorer_)return;
        if(running_){select(pick(point));return;}
        if(placing_||terrain_tool_){pending_point_=point;pending_tap_=true;return;}
        int id=pick(point);
        if(linking_&&id){simulation_dirty_=true;if(!origin_){origin_=id;select(id);message("Escolha a peça de destino.");return;}auto* a=visuals_.at(origin_).body;auto* b=visuals_.at(id).body;auto kind=std::string(kinds_[std::max(0,links_->get_selected())]);auto delta=b->get_position()-a->get_position();double len=kind=="linear_drive"?delta.dot(a->get_basis().get_column(2).normalized()):kind=="suspension"?delta.dot(-a->get_basis().get_column(1).normalized()):delta.length();checkpoint();auto err=model_->connect(origin_,id,kind,len);message(err.empty()?String("Conexão criada."):gs(err));origin_=0;draw_links();}
        if(multi_&&id&&!linking_){auto it=std::find(group_.begin(),group_.end(),id);if(it==group_.end())group_.push_back(id);else group_.erase(it);select(group_.empty()?0:group_.back());}else select(id);
    }
    void demo(){
        model_->clear();int b=model_->add("battery",{-3,.25,0}),m=model_->add("motor",{-1.8,.25,0}),a=model_->add("gear",{-.5,.14,0}),g=model_->add("gear",{.75,.14,0});
        model_->find(g)->teeth=24;model_->connect(b,m,"wire");model_->connect(m,a,"shaft");model_->connect(a,g,"gear");rebuild();message("Exemplo: bateria, motor e engrenagens. Simule para observar RPM.");
    }
    static Dictionary preserved(const std::string& raw){if(raw.empty())return {};Variant parsed=JSON::parse_string(gs(raw));return parsed.get_type()==Variant::DICTIONARY?Dictionary(parsed):Dictionary();}
    Dictionary encode_state(){
        Dictionary root=preserved(model_->state().extra_json);root["version"]=1;root["cpp_preview"]=true;auto& state=model_->state();root["wide_valley"]=state.terrain.wide;root["valley_seed"]=state.terrain.seed;root["destruction"]=state.destruction;root["geological_stability"]=state.geological_stability;root["mining_drop"]=state.mining_drop;root["wind"]=arr(state.wind);Dictionary weather;weather["mode"]=state.weather;weather["hour"]=state.hour;weather["cycling"]=state.day_cycle;weather["day_minutes"]=state.day_minutes;root["weather"]=weather;Dictionary damage;for(auto& [id,v]:state.terrain.scenery_damage)damage[gs(id)]=v;root["scenery_damage"]=damage;root["snap_step"]=state.snap_step;root["surface_place"]=state.surface_place;root["show_grid"]=state.show_grid;root["show_links"]=state.show_links;root["show_flow"]=state.show_flow;root["selective_terrain"]=state.selective_terrain;root["water"]=state.water_enabled;root["performance"]=state.performance;root["gravity"]=model_->state().gravity;root["terrain"]=model_->state().terrain.mode;Dictionary edits,voxels;
        for(auto [k,value]:model_->state().terrain.edits)edits[String::num_int64(k[0])+":"+String::num_int64(k[1])]=value;
        for(auto k:model_->state().terrain.removed)voxels[String::num_int64(k[0])+":"+String::num_int64(k[1])+":"+String::num_int64(k[2])]=true;
        root["terrain_edits"]=edits;root["voxel_edits"]=voxels;
        auto& water=model_->state().terrain.water;root["dynamic_water"]=water.enabled;root["underground_water"]=water.underground;root["rain_accumulation"]=water.rain;root["rainfall_mm_min"]=water.rainfall_mm_min;
        Dictionary flood,cave,mine;for(auto [k,v]:water.surface)flood[String::num_int64(k[0])+":"+String::num_int64(k[1])]=v;
        for(auto [k,v]:water.cave)cave[String::num_int64(k[0])+":"+String::num_int64(k[1])]=v;
        for(auto [k,v]:water.mine)mine[String::num_int64(k[0])+":"+String::num_int64(k[1])+":"+String::num_int64(k[2])]=v;
        root["flood_state"]=flood;root["cave_water_state"]=cave;root["mine_water_state"]=mine;Array parts,links;
        for(auto& p:model_->state().parts){
            Dictionary d=preserved(p.extra_json);d["id"]=p.id;d["kind"]=gs(p.kind);d["p"]=arr(p.position);d["r"]=arr(p.rotation);d["dimensions"]=arr(p.dimensions);
            d["mass"]=p.mass;d["scale"]=p.scale;d["anchored"]=p.anchored;d["enabled"]=p.enabled;d["rpm"]=p.target_rpm;d["motor_torque"]=p.torque_limit;d["efficiency"]=p.efficiency;d["gear_ratio"]=p.gear_ratio;
            d["voltage"]=p.voltage;d["charge"]=p.charge;d["capacity"]=p.capacity;d["resistance"]=p.resistance;d["internal_resistance"]=p.internal_resistance;d["capacitance"]=p.capacitance;d["cap_voltage"]=p.cap_voltage;d["current_limit"]=p.current_limit;
            d["thrust"]=p.thrust;d["pressure_limit"]=p.pressure_limit;d["flow_limit"]=p.flow_limit;d["fluid_volume"]=p.fluid_volume;d["fluid_capacity"]=p.fluid_capacity;d["stroke"]=p.stroke;d["piston_area"]=p.area;d["extension"]=p.extension;d["fluid_medium"]=p.air?"air":"oil";
            d["teeth"]=p.teeth;d["sun_teeth"]=p.sun_teeth;d["ring_teeth"]=p.ring_teeth;d["diff_bias"]=p.diff_bias;d["spring_rate"]=p.spring_rate;d["damping"]=p.damping;d["suspension_travel"]=p.suspension_travel;d["suspension_force"]=p.suspension_force;d["channel"]=p.channel;
            d["camera_fov"]=p.camera_fov;d["camera_tilt"]=p.camera_tilt;d["tooth_pitch"]=p.tooth_pitch;d["gear_thickness"]=p.gear_thickness;d["tooth_depth"]=p.tooth_depth;d["durability"]=p.durability;d["health"]=p.health;d["drill_radius"]=p.drill_radius;d["drill_rate"]=p.drill_rate;d["pump_rate"]=p.pump_rate;d["pump_head"]=p.pump_head;d["grip_reach"]=p.grip_reach;d["grip_force"]=p.grip_force;d["cargo_limit"]=p.cargo_limit;d["drum_radius"]=p.drum_radius;d["cable_min"]=p.cable_min;d["cable_max"]=p.cable_max;d["cable_strength"]=p.cable_strength;d["linear_travel"]=p.linear_travel;d["crank_radius"]=p.crank_radius;d["servo_range"]=p.servo_range;d["servo_torque"]=p.servo_torque;d["friction"]=p.friction;d["bounce"]=p.bounce;d["roughness"]=p.roughness;d["metallic"]=p.metallic;d["control_return"]=p.control_return;d["cable_brake"]=p.cable_brake;d["load_feedback"]=p.load_feedback;d["motor_dynamics"]=p.motor_dynamics;d["motor_inertia"]=p.motor_inertia;d["motor_drag"]=p.motor_drag;d["worm_starts"]=p.worm_starts;d["name"]=gs(p.name);d["finish_color"]=gs(p.finish_color);d["period"]=p.period;d["duty"]=p.duty;d["threshold"]=p.threshold;d["gain"]=p.gain;d["bias"]=p.bias;d["logic"]=p.logic_mode;d["count_limit"]=p.count_limit;d["program"]=gs(p.program);d["control_value"]=p.control;d["control_min"]=p.control_min;d["control_max"]=p.control_max;d["control_rest"]=p.control_rest;d["control_invert"]=p.control_invert;parts.append(d);
        }
        for(auto& l:model_->state().links){Dictionary d=preserved(l.extra_json);d["a"]=l.a;d["b"]=l.b;d["kind"]=gs(l.kind);d["length"]=l.length;if(msl::app::physical_joint(l.kind)){auto& j=l.joint;Dictionary row;row["custom"]=j.custom;row["axis"]=j.axis;row["pivot"]=arr(j.pivot);row["limited"]=j.limited;row["lower"]=j.lower;row["upper"]=j.upper;row["exclude_collision"]=j.exclude_collision;row["breakable"]=j.breakable;row["break_distance"]=j.break_distance;row["break_impulse"]=j.break_impulse;d["joint"]=row;}if(l.kind=="physical_rope"){Dictionary rope;rope["segments"]=l.rope_segments?l.rope_segments:std::clamp(int(std::ceil(l.length/.6)),3,12);rope["radius"]=l.rope_radius;rope["density"]=l.rope_density;rope["self_collision"]=l.self_collision;d["rope"]=rope;}if(l.kind=="winch_cable"){Dictionary cable;cable["nodes"]=l.cable_nodes;cable["radius"]=l.cable_radius;d["cable"]=cable;d["segmented"]=l.segmented;d["route_pending"]=l.route_pending;}links.append(d);}
        root["parts"]=parts;root["links"]=links;return root;
    }
    String package(){return envelope(encode_state());}
    String decode(const String& raw,State& output){
        State next;
        if(raw.to_utf8_buffer().size()>4194304)return "Arquivo excede 4 MiB.";
        Variant parsed=JSON::parse_string(raw);if(parsed.get_type()!=Variant::DICTIONARY)return "Pacote inválido.";Dictionary e=parsed;
        Variant format=e.get("format",Variant()),schema=e.get("schema",Variant()),kind=e.get("kind",Variant());
        if(format.get_type()!=Variant::STRING||String(format)!="MechanicalSandbox-Livre"||!integer(schema)||int(schema)!=1||kind.get_type()!=Variant::STRING||String(kind)!="world"||e.get("payload",Variant()).get_type()!=Variant::STRING)return "Cabeçalho inválido.";
        String payload=e["payload"];Variant checksum=e.get("sha256",Variant());if(checksum.get_type()!=Variant::STRING||String(checksum)!=payload.sha256_text())return "SHA-256 inválido.";
        parsed=JSON::parse_string(payload);if(parsed.get_type()!=Variant::DICTIONARY)return "Mundo inválido.";Dictionary d=parsed;
        Variant version=d.get("version",Variant());if(!integer(version)||int(version)!=1||d.get("parts",Variant()).get_type()!=Variant::ARRAY||d.get("links",Variant()).get_type()!=Variant::ARRAY)return "Mundo inválido.";
        Dictionary extras=d.duplicate(true);for(auto* key:{"parts","links","terrain_edits","voxel_edits","flood_state","mine_water_state","cave_water_state","scenery_damage"})extras.erase(key);next.extra_json=str(JSON::stringify(extras));
        Variant mode=d.get("terrain",0);if(!integer(mode))return "Terreno inválido.";next.terrain.mode=int(mode);
        next.terrain.wide=bool(d.get("wide_valley",false));Variant seed=d.get("valley_seed",12345);if(!integer(seed))return "Semente inválida.";next.terrain.seed=int(seed);next.destruction=bool(d.get("destruction",false));next.geological_stability=bool(d.get("geological_stability",false));next.mining_drop=bool(d.get("mining_drop",false));if(d.has("wind")&&!vector(d["wind"],next.wind))return "Vento inválido.";
        if(d.has("weather")){if(d["weather"].get_type()!=Variant::DICTIONARY)return "Clima inválido.";Dictionary weather=d["weather"];Variant mode=weather.get("mode",0),hour=weather.get("hour",14),minutes=weather.get("day_minutes",12);if(!integer(mode)||!number(hour)||!number(minutes))return "Clima inválido.";next.weather=int(mode);next.hour=double(hour);next.day_minutes=double(minutes);next.day_cycle=bool(weather.get("cycling",false));}
        if(d.has("scenery_damage")){if(d["scenery_damage"].get_type()!=Variant::DICTIONARY)return "Dano inválido.";Dictionary damage=d["scenery_damage"];Array keys=damage.keys();if(keys.size()>1024)return "Dano excede limite.";for(int i=0;i<keys.size();++i){if(keys[i].get_type()!=Variant::STRING||!number(damage[keys[i]]))return "Dano inválido.";next.terrain.scenery_damage[str(String(keys[i]))]=double(damage[keys[i]]);}}
        auto& water=next.terrain.water;
        for(auto pair:std::initializer_list<std::pair<const char*,bool*>>{{"dynamic_water",&water.enabled},{"underground_water",&water.underground},{"rain_accumulation",&water.rain}}){Variant x=d.get(pair.first,*pair.second);if(x.get_type()!=Variant::BOOL)return "Estado de água inválido.";*pair.second=bool(x);}
        Variant rainfall=d.get("rainfall_mm_min",15.);if(!number(rainfall))return "Chuva inválida.";water.rainfall_mm_min=double(rainfall);
        for(auto* key:{"flood_state","cave_water_state","mine_water_state"})if(d.has(key)){
            Variant raw=d[key];if(raw.get_type()!=Variant::DICTIONARY)return "Água inválida.";Dictionary table=raw;if(table.size()>2048)return "Água excede limite.";
            Array keys=table.keys();bool mine=String(key)=="mine_water_state";for(int i=0;i<keys.size();++i){if(keys[i].get_type()!=Variant::STRING)return "Chave de água inválida.";String k=keys[i];auto fields=k.split(":");if(fields.size()!=(mine?3:2))return "Chave de água inválida.";
                std::array<int,3> pos{};for(int j=0;j<fields.size();++j){if(!fields[j].is_valid_int()||fields[j].to_int() < -10000||fields[j].to_int()>10000)return "Célula inválida.";pos[j]=int(fields[j].to_int());}
                Variant value=table[keys[i]];if(!number(value))return "Volume inválido.";
                if(mine){water.mine[pos]=double(value);if(double(value)>0)water.mine_order.push_back(pos);}else if(String(key)=="cave_water_state")water.cave[{pos[0],pos[1]}]=double(value);else water.surface[{pos[0],pos[1]}]=double(value);
            }
        }
        for(auto* key:{"terrain_edits","voxel_edits"})if(d.has(key)){
            Variant raw=d[key];if(raw.get_type()!=Variant::DICTIONARY)return "Edições inválidas.";Dictionary table=raw;if(table.size()>(next.terrain.wide?37249:9409))return "Edições excedem limite.";
            Array keys=table.keys();bool voxel=String(key)=="voxel_edits";for(int i=0;i<keys.size();++i){if(keys[i].get_type()!=Variant::STRING)return "Chave inválida.";String k=keys[i];auto fields=k.split(":");if(fields.size()!=(voxel?3:2))return "Chave inválida.";
                std::array<int,3> parsed{};for(int j=0;j<fields.size();++j){if(!fields[j].is_valid_int()||std::abs(fields[j].to_int())>10000)return "Coordenada inválida.";parsed[j]=int(fields[j].to_int());}
                Variant value=table[keys[i]];if(voxel){if(value.get_type()!=Variant::BOOL||!bool(value))return "Voxel inválido.";next.terrain.removed.insert(parsed);}else{if(!number(value))return "Altura inválida.";next.terrain.edits[{parsed[0],parsed[1]}]=double(value);}
            }
        }
        for(auto* k:{"panel","touch_layout"})if(d.has(k)&&d[k].get_type()!=Variant::ARRAY)return "Controles inválidos.";
        Variant snap=d.get("snap_step",.25),performance=d.get("performance",0);if(!number(snap)||!integer(performance))return "Configuração inválida.";next.snap_step=double(snap);next.performance=int(performance);for(auto pair:std::initializer_list<std::pair<const char*,bool*>>{{"surface_place",&next.surface_place},{"show_grid",&next.show_grid},{"show_links",&next.show_links},{"show_flow",&next.show_flow},{"selective_terrain",&next.selective_terrain},{"water",&next.water_enabled}}){Variant val=d.get(pair.first,*pair.second);if(val.get_type()!=Variant::BOOL)return "Configuração inválida.";*pair.second=bool(val);}
        Variant gravity=d.get("gravity",9.8);if(!number(gravity))return "Gravidade inválida.";next.gravity=double(gravity);
        Array ps=d["parts"],ls=d["links"];if(ps.size()>180||ls.size()>4096)return "Limite excedido.";
        for(int i=0;i<ps.size();++i){
            if(ps[i].get_type()!=Variant::DICTIONARY)return "Peça inválida.";Dictionary row=ps[i];Variant kind=row.get("kind",Variant()),id=row.get("id",Variant());
            if(kind.get_type()!=Variant::STRING||!integer(id))return "Peça inválida.";Part p;p.extra_json=str(JSON::stringify(row));p.kind=str(String(kind));p.id=int(id);auto* s=msl::app::spec(p.kind);if(!s)return "Peça ainda não migrada: "+gs(p.kind);
            p.dimensions=s->size;p.mass=s->mass;
            if(!vector(row.get("p",Variant()),p.position)||!vector(row.get("r",Variant()),p.rotation))return "Posição inválida.";
            if(row.has("dimensions")&&!vector(row["dimensions"],p.dimensions))return "Dimensões inválidas.";
            auto read=[&](const char* key,double& out){Variant x=row.get(key,out);if(!number(x))return false;out=double(x);return true;};
            for(auto pair:std::initializer_list<std::pair<const char*,double*>>{{"motor_inertia",&p.motor_inertia},{"motor_drag",&p.motor_drag},{"camera_fov",&p.camera_fov},{"camera_tilt",&p.camera_tilt},{"tooth_pitch",&p.tooth_pitch},{"gear_thickness",&p.gear_thickness},{"tooth_depth",&p.tooth_depth},{"durability",&p.durability},{"health",&p.health},{"drill_radius",&p.drill_radius},{"drill_rate",&p.drill_rate},{"pump_rate",&p.pump_rate},{"pump_head",&p.pump_head},{"grip_reach",&p.grip_reach},{"grip_force",&p.grip_force},{"cargo_limit",&p.cargo_limit},{"drum_radius",&p.drum_radius},{"cable_min",&p.cable_min},{"cable_max",&p.cable_max},{"cable_strength",&p.cable_strength},{"linear_travel",&p.linear_travel},{"crank_radius",&p.crank_radius},{"servo_range",&p.servo_range},{"servo_torque",&p.servo_torque},{"friction",&p.friction},{"bounce",&p.bounce},{"roughness",&p.roughness},{"metallic",&p.metallic},{"mass",&p.mass},{"scale",&p.scale},{"rpm",&p.target_rpm},{"motor_torque",&p.torque_limit},{"efficiency",&p.efficiency},{"gear_ratio",&p.gear_ratio},{"voltage",&p.voltage},{"charge",&p.charge},{"capacity",&p.capacity},{"resistance",&p.resistance},{"internal_resistance",&p.internal_resistance},{"capacitance",&p.capacitance},{"cap_voltage",&p.cap_voltage},{"current_limit",&p.current_limit},{"thrust",&p.thrust},{"pressure_limit",&p.pressure_limit},{"flow_limit",&p.flow_limit},{"fluid_volume",&p.fluid_volume},{"fluid_capacity",&p.fluid_capacity},{"stroke",&p.stroke},{"piston_area",&p.area},{"extension",&p.extension},{"diff_bias",&p.diff_bias},{"spring_rate",&p.spring_rate},{"damping",&p.damping},{"suspension_travel",&p.suspension_travel},{"suspension_force",&p.suspension_force},{"period",&p.period},{"duty",&p.duty},{"threshold",&p.threshold},{"gain",&p.gain},{"bias",&p.bias},{"control_value",&p.control},{"control_min",&p.control_min},{"control_max",&p.control_max},{"control_rest",&p.control_rest}})if(!read(pair.first,*pair.second))return "Propriedade inválida.";
            for(auto pair:std::initializer_list<std::pair<const char*,int*>>{{"worm_starts",&p.worm_starts},{"teeth",&p.teeth},{"sun_teeth",&p.sun_teeth},{"ring_teeth",&p.ring_teeth},{"channel",&p.channel},{"logic",&p.logic_mode},{"count_limit",&p.count_limit}}){Variant x=row.get(pair.first,*pair.second);if(!integer(x))return "Inteiro inválido.";*pair.second=int(x);}
            for(auto pair:std::initializer_list<std::pair<const char*,bool*>>{{"motor_dynamics",&p.motor_dynamics},{"control_return",&p.control_return},{"cable_brake",&p.cable_brake},{"load_feedback",&p.load_feedback},{"anchored",&p.anchored},{"enabled",&p.enabled},{"control_invert",&p.control_invert}}){Variant x=row.get(pair.first,*pair.second);if(x.get_type()!=Variant::BOOL)return "Estado inválido.";*pair.second=bool(x);}
            for(auto pair:std::initializer_list<std::pair<const char*,std::string*>>{{"name",&p.name},{"finish_color",&p.finish_color}}){Variant val=row.get(pair.first,String());if(val.get_type()!=Variant::STRING)return "Texto inválido.";*pair.second=str(String(val));}
            Variant program=row.get("program","a");if(program.get_type()!=Variant::STRING)return "Programa inválido.";p.program=str(String(program));
            Variant medium=row.get("fluid_medium",String(p.kind=="compressor"||p.kind=="air_tank"||p.kind=="pneumatic"?"air":"oil"));if(medium.get_type()!=Variant::STRING||(String(medium)!="air"&&String(medium)!="oil"))return "Fluido inválido.";p.air=String(medium)=="air";
            if(p.kind=="air_tank")p.pressure=p.pressure_limit*p.fluid_volume/std::max(.001,p.fluid_capacity);
            next.parts.push_back(std::move(p));
        }
        for(int i=0;i<ls.size();++i){if(ls[i].get_type()!=Variant::DICTIONARY)return "Conexão inválida.";Dictionary row=ls[i];Variant a=row.get("a",Variant()),b=row.get("b",Variant()),k=row.get("kind",Variant()),len=row.get("length",1);if(!integer(a)||!integer(b)||k.get_type()!=Variant::STRING||!number(len))return "Conexão inválida.";msl::app::Link link{int(a),int(b),str(String(k)),double(len)};link.extra_json=str(JSON::stringify(row));
            if(link.kind=="slider"){link.joint.axis=0;link.joint.lower=-.5;link.joint.upper=.5;}
            if(row.has("joint")){
                if(!msl::app::physical_joint(link.kind)||row["joint"].get_type()!=Variant::DICTIONARY)return "Junta inválida.";Dictionary jd=row["joint"];auto& j=link.joint;
                if(jd.has("pivot")&&!vector(jd["pivot"],j.pivot))return "Pivô inválido.";
                Variant axis=jd.get("axis",j.axis);if(!integer(axis))return "Eixo inválido.";j.axis=int(axis);
                for(auto pair:std::initializer_list<std::pair<const char*,double*>>{{"lower",&j.lower},{"upper",&j.upper},{"break_distance",&j.break_distance},{"break_impulse",&j.break_impulse}}){Variant val=jd.get(pair.first,*pair.second);if(!number(val))return "Limite inválido.";*pair.second=double(val);}
                for(auto pair:std::initializer_list<std::pair<const char*,bool*>>{{"custom",&j.custom},{"limited",&j.limited},{"exclude_collision",&j.exclude_collision},{"breakable",&j.breakable}}){Variant val=jd.get(pair.first,*pair.second);if(val.get_type()!=Variant::BOOL)return "Estado de junta inválido.";*pair.second=bool(val);}
            }
            if(link.kind=="physical_rope"&&row.has("rope")){if(row["rope"].get_type()!=Variant::DICTIONARY)return "Corda inválida.";Dictionary rope=row["rope"];Variant n=rope.get("segments",0),radius=rope.get("radius",.065),density=rope.get("density",.16);if(!integer(n)||!number(radius)||!number(density))return "Corda inválida.";link.rope_segments=int(n);link.rope_radius=double(radius);link.rope_density=double(density);link.self_collision=bool(rope.get("self_collision",false));}
            if(link.kind=="winch_cable"){link.segmented=bool(row.get("segmented",false));link.route_pending=bool(row.get("route_pending",false));if(row.has("cable")){if(row["cable"].get_type()!=Variant::DICTIONARY)return "Cabo inválido.";Dictionary cable=row["cable"];Variant n=cable.get("nodes",8),radius=cable.get("radius",.055);if(!integer(n)||!number(radius))return "Cabo inválido.";link.cable_nodes=int(n);link.cable_radius=double(radius);}}
            next.links.push_back(std::move(link));}
        String error=gs(Model::validate(next));if(error.is_empty())output=std::move(next);return error;
    }
    bool write_atomic(const String& path,const String& raw){
        String temp=path+String(".tmp"),backup=path+String(".bak");Ref<FileAccess> file=FileAccess::open(temp,FileAccess::WRITE);if(file.is_null())return false;file->store_string(raw);file->flush();bool ok=file->get_error()==OK;file->close();if(!ok)return false;
        if(FileAccess::file_exists(path)){if(FileAccess::file_exists(backup))DirAccess::remove_absolute(backup);if(DirAccess::rename_absolute(path,backup)!=OK)return false;}
        if(DirAccess::rename_absolute(temp,path)!=OK){if(FileAccess::file_exists(backup))DirAccess::rename_absolute(backup,path);return false;}return true;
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
            if(file.is_null()||file->get_length()>4194304)continue;
            State next;error=decode(file->get_as_text(),next);if(!error.is_empty())continue;
            error=gs(model_->replace(std::move(next)));if(!error.is_empty())continue;
            has_before_=false;rebuild();message(attempt?"Oficina recuperada do backup.":"Oficina restaurada.");return;
        }
        message(error);
    }
    void open_library(bool writing,int mode=0){
        library_mode_=mode;library_external_=mode==2;library_->set_access(library_external_?FileDialog::ACCESS_FILESYSTEM:FileDialog::ACCESS_USERDATA);
        if(DirAccess::make_dir_recursive_absolute("user://oficinas")!=OK&&!DirAccess::dir_exists_absolute("user://oficinas")){message("Não foi possível abrir a biblioteca.");return;}
        library_save_=writing;library_->set_file_mode(writing?FileDialog::FILE_MODE_SAVE_FILE:FileDialog::FILE_MODE_OPEN_FILE);
        library_->set_title(mode==2?(writing?"Exportar cópia .msl":"Importar cópia .msl — original preservado"):mode==1?(writing?"Salvar montagem":"Inserir montagem"):(writing?"Salvar oficina como":"Biblioteca de oficinas"));library_->set_current_dir(library_external_?OS::get_singleton()->get_system_dir(OS::SYSTEM_DIR_DOCUMENTS):String("user://oficinas"));library_->set_current_file(writing?"Minha oficina.msl":"");library_->popup_centered_ratio(.85);
    }
    void library_selected(const String& selected){
        if(running_)return;String path=selected.simplify_path();
        if(!library_external_&&!path.begins_with("user://oficinas/")){message("Escolha um arquivo dentro da biblioteca.");return;}
        if(!path.to_lower().ends_with(".msl")){if(library_save_)path+=".msl";else{message("Escolha um arquivo .msl.");return;}}
        if(library_external_){if(library_save_)save(path);else import_copy(path);}else if(library_mode_==1){if(library_save_)save_assembly(path);else load_assembly(path);}else if(library_save_)save(path);else load(path);
    }
    void import_copy(const String& path){Ref<FileAccess> file=FileAccess::open(path,FileAccess::READ);if(file.is_null()||file->get_length()>4194304){message("Arquivo inválido.");return;}String raw=file->get_as_text();State next;auto err=decode(raw,next);if(!err.is_empty()){message(err);return;}String backup="user://importado_original_"+raw.sha256_text()+".msl";if(!FileAccess::file_exists(backup)&&!write_atomic(backup,raw)){message("Não foi possível preservar o original.");return;}checkpoint();model_->replace(std::move(next));rebuild();message("Cópia importada; campos não implementados preservados, original intacto.");}
    void save_assembly(const String& path){
        auto ids=group_.empty()?model_->connected(selected_):group_;auto state=model_->assembly(ids);if(state.parts.empty()){message("Selecione uma montagem.");return;}
        Dictionary world=encode_state();Array ps=world["parts"],ls=world["links"],parts,links;
        for(int i=0;i<ps.size();++i){Dictionary row=ps[i];if(std::find(ids.begin(),ids.end(),int(row["id"]))!=ids.end())parts.append(row);}
        for(int i=0;i<ls.size();++i){Dictionary row=ls[i];if(std::find(ids.begin(),ids.end(),int(row["a"]))!=ids.end()&&std::find(ids.begin(),ids.end(),int(row["b"]))!=ids.end())links.append(row);}
        Dictionary data;data["version"]=1;data["cpp_preview"]=true;data["parts"]=parts;data["links"]=links;
        message(write_atomic(path,envelope(data,"assembly"))?"Montagem salva.":"Falha ao salvar montagem.");
    }
    void load_assembly(const String& path){
        Ref<FileAccess> file=FileAccess::open(path,FileAccess::READ);if(file.is_null()||file->get_length()>4194304){message("Montagem inválida.");return;}
        Variant parsed=JSON::parse_string(file->get_as_text());if(parsed.get_type()!=Variant::DICTIONARY){message("Montagem inválida.");return;}Dictionary e=parsed;
        if(String(e.get("kind",""))!="assembly"){message("Escolha uma montagem.");return;}e["kind"]="world";
        State assembly;auto err=decode(JSON::stringify(e),assembly);if(!err.is_empty()||assembly.parts.empty()){message(err.is_empty()?"Montagem vazia.":err);return;}
        checkpoint();std::vector<int> inserted;auto p=assembly.parts.front().position;auto error=model_->insert_assembly(assembly,{focus_.x-p.x+2,0,focus_.z-p.z+2},inserted);
        if(!error.empty()){message(gs(error));return;}rebuild();select_group(inserted);message("Montagem inserida.");
    }
    void recovery_write(){
        if(!model_||running_||!recovery_dirty_)return;String path="user://recovery_cpp_"+String::num_int64(recovery_slot_)+".msl";auto raw=package();
        if(write_atomic(path,raw)){recovery_slot_=1-recovery_slot_;recovery_dirty_=false;}
    }
    void recovery_load(){
        String a="user://recovery_cpp_0.msl",b="user://recovery_cpp_1.msl";if(FileAccess::get_modified_time(b)>FileAccess::get_modified_time(a))std::swap(a,b);
        for(auto path:{a,b}){auto file=FileAccess::open(path,FileAccess::READ);if(file.is_null()||file->get_length()>4194304)continue;State next;auto err=decode(file->get_as_text(),next);if(!err.is_empty())continue;checkpoint();model_->replace(std::move(next));rebuild();message("Edição recuperada.");return;}message("Sem recuperação válida.");
    }
    void build_ropes(){
        for(auto& l:model_->state().links){
            if(l.kind!="physical_rope")continue;auto* a=visuals_.at(l.a).body;auto* b=visuals_.at(l.b).body;
            Vector3 start=a->get_global_position(),end=b->get_global_position();double distance=start.distance_to(end);if(distance<.05)continue;RopeGroup group;group.a=l.a;group.b=l.b;
            int n=l.rope_segments?l.rope_segments:std::clamp(int(std::ceil(distance/.6)),3,12);double length=std::max(distance,l.length);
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
    CableRuntime* cable(int a,int b){for(auto& c:cables_)if(c.a==a&&c.b==b)return &c;return nullptr;}
    void build_cables(){
        for(auto& l:model_->runtime().links){
            if(l.kind!="winch_cable"||!l.segmented)continue;auto* a=visuals_.at(l.a).body;auto* b=visuals_.at(l.b).body;auto* p=model_->find(l.a);
            Vector3 start=a->get_global_position(),end=b->get_global_position();double distance=start.distance_to(end);
            if(distance<.05||distance>12){message("Cabo segmentado fora do alcance; usando cabo ideal.");continue;}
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
            if(l.kind=="weld")j=memnew(Generic6DOFJoint3D);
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
        if(!running_){if(!has_before_){before_=model_->state();has_before_=true;}running_=true;placing_=linking_=false;terrain_tool_=0;pending_tap_=false;if(simulation_dirty_){build_joints();simulation_dirty_=false;}for(auto* b:rope_bodies_)b->set_freeze_enabled(false);for(auto& p:model_->state().parts)visuals_.at(p.id).body->set_freeze_enabled(p.anchored);play_->set_text("Pausar");message("Simulação em C++; Reset retorna ao estado inicial.");}
        else{running_=false;for(auto* b:rope_bodies_)b->set_freeze_enabled(true);for(auto& [id,x]:visuals_)x.body->set_freeze_enabled(true);play_->set_text("Simular");message("Pausado.");}
    }
    void force_link(msl::app::Link& l,double dt){
        if(l.kind=="servo_joint"){auto* p=model_->find(l.a);if(!p->enabled||p->power<=0)return;auto* a=visuals_.at(l.a).body;auto* b=visuals_.at(l.b).body;auto it=std::find_if(joints_.begin(),joints_.end(),[&](auto& j){return j.kind=="servo_joint"&&j.a==l.a&&j.b==l.b;});if(it==joints_.end())return;auto axis=a->get_global_basis().get_column(1).normalized(),ref=a->get_global_basis().get_column(0).normalized(),target=b->get_global_basis().xform(it->axis_a);target=(target-axis*target.dot(axis)).normalized();double angle=std::atan2(axis.dot(ref.cross(target)),ref.dot(target)),error=std::remainder(p->live_input*p->servo_range*.01745329252-angle,6.28318530718),rel=(b->get_angular_velocity()-a->get_angular_velocity()).dot(axis),limit=p->servo_torque*std::clamp(p->power,0.,1.);double torque=std::clamp(error*24-rel*3,-limit,limit);p->sensor_value=angle;if(!a->is_freeze_enabled())a->apply_torque(-axis*torque);if(!b->is_freeze_enabled())b->apply_torque(axis*torque);return;}
        if(l.kind!="fluid_actuator"&&l.kind!="spring"&&l.kind!="rope"&&l.kind!="damper"&&l.kind!="suspension"&&l.kind!="actuator"&&l.kind!="linear_drive"&&l.kind!="winch_cable")return;
        auto& a=visuals_.at(l.a);auto& b=visuals_.at(l.b);auto* p=model_->find(l.a);auto d=b.body->get_position()-a.body->get_position();double len=d.length();if(len<.001)return;auto axis=d/len;
        if(l.kind=="suspension"){axis=-a.body->get_global_basis().get_column(1).normalized();len=d.dot(axis);}
        if(l.kind=="linear_drive"){axis=a.body->get_global_basis().get_column(2).normalized();len=d.dot(axis);}
        double relative=(b.body->get_linear_velocity()-a.body->get_linear_velocity()).dot(axis);
        double force=0;
        if(l.kind=="fluid_actuator"){double lim=p->enabled&&p->pressure>.01?std::min(p->thrust,p->pressure*1000*p->area):0.;force=std::clamp((l.length+p->extension-len)*(p->kind=="hydraulic"?350.:120.)-relative*8,-lim,lim);p->measured_force=std::abs(force);}
        else if(l.kind=="actuator"||l.kind=="linear_drive"){double limit=l.kind=="actuator"?p->thrust*std::clamp(p->power,0.,1.):std::min(500.,p->torque/std::max(.05,p->crank_radius));force=p->enabled?std::clamp((l.length+p->mechanism_position-len)*250-relative*8,-limit,limit):0;}
        else if(l.kind=="winch_cable"){
            std::vector<RigidBody3D*> route{a.body};auto* segmented=cable(l.a,l.b);
            if(segmented)route.insert(route.end(),segmented->nodes.begin(),segmented->nodes.end());
            else for(auto& guide:model_->state().links)if(guide.kind=="winch_guide"&&guide.a==l.a)route.push_back(visuals_.at(guide.b).body);
            route.push_back(b.body);double actual=0,rate=0;for(size_t i=1;i<route.size();++i){auto delta=route[i]->get_global_position()-route[i-1]->get_global_position();actual+=delta.length();rate+=(route[i]->get_linear_velocity()-route[i-1]->get_linear_velocity()).dot(delta.normalized());}
            double drum=p->drum_radius*p->scale,motor_limit=std::min(p->cable_strength,p->torque/std::max(.03,drum));bool powered=p->enabled&&std::abs(p->rpm)>.1&&motor_limit>0;
            if(l.route_pending){l.runtime_length=std::clamp(actual,p->cable_min,p->cable_max);l.route_pending=false;}
            if(l.runtime_length<=0)l.runtime_length=l.length;
            l.runtime_length=msl::app::reel_length(l.runtime_length,actual,powered?p->rpm:0,powered?p->torque:0,drum,p->cable_strength,p->measured_force,p->cable_brake,p->cable_min,p->cable_max,dt);
            double limit=p->cable_brake?p->cable_strength:powered?motor_limit:0.,maximum=0;
            double common=std::clamp((actual-l.runtime_length)*100+rate*4,0.,limit);if(actual<=l.runtime_length)common=0;
            double span=l.runtime_length/(route.size()-1);
            for(size_t i=1;i<route.size();++i){auto diff=route[i]->get_global_position()-route[i-1]->get_global_position();auto dir=diff.normalized();double speed=(route[i]->get_linear_velocity()-route[i-1]->get_linear_velocity()).dot(dir);
                double tension=segmented?msl::app::cable_tension(diff.length(),span,speed,limit):common;maximum=std::max(maximum,tension);
                if(!route[i-1]->is_freeze_enabled())route[i-1]->apply_central_force(dir*tension);if(!route[i]->is_freeze_enabled())route[i]->apply_central_force(-dir*tension);}
            if(segmented)segmented->tension=maximum;p->measured_force=maximum;p->measured_load=std::clamp(maximum*drum/std::max(.01,p->torque),0.,1.);return;
        }
        else if(l.kind=="suspension")force=p->enabled?msl::app::spring_force(len,l.length,relative,p->spring_rate,p->damping,p->suspension_force):0;
        else if(l.kind=="damper")force=std::clamp(-relative*p->damping,-250.,250.);
        else force=msl::app::spring_force(len,l.length,relative,l.kind=="spring"?p->spring_rate:100,l.kind=="spring"?p->damping:6,250,l.kind=="rope");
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
        for(auto& p:state.parts){auto* body=visuals_.at(p.id).body;double impulse=body->impact;body->impact=0;if(state.destruction&&impulse>0){p.health=std::max(0.,p.health-std::max(0.,impulse-std::max(8.,p.mass*2.5))*.65);if(p.health<=0)dead.push_back(p.id);if(!body->scenery_id.is_empty())damage[str(body->scenery_id)]=std::max(damage[str(body->scenery_id)],impulse/90.);}body->scenery_id=String();}
        if(!dead.empty()){for(int id:dead){remove_constraints(id);auto* body=visuals_.at(id).body;spawn_debris(body->get_position(),body->get_linear_velocity(),visuals_.at(id).material->get_albedo());remove_child(body);body->queue_free();visuals_.erase(id);model_->erase(id);if(selected_==id)selected_=0;if(origin_==id)origin_=0;if(camera_part_==id)camera_part_=0;std::erase(group_,id);}message("Peça rompida por impacto.");}
        for(auto& [key,amount]:damage){auto& current=state.terrain.scenery_damage[key];current=std::min(1.,current+amount);}
        if(!damage.empty()){for(auto& [key,bodies]:scenery_)for(auto it=bodies.begin();it!=bodies.end();){auto* body=*it;auto id=str(String(body->get_meta("scenery_id")));auto damage=state.terrain.scenery_damage.find(id);if(damage==state.terrain.scenery_damage.end()||damage->second<1){++it;continue;}spawn_debris(body->get_position(),Vector3(),Color(.5,.48,.42));terrain_root_->remove_child(body);body->queue_free();it=bodies.erase(it);}}
        for(auto it=debris_.begin();it!=debris_.end();){it->second-=dt;if(it->second>0){++it;continue;}remove_child(it->first);it->first->queue_free();it=debris_.erase(it);}
    }
    void release_rock(msl::app::VoxelKey key){
        auto& state=model_->runtime();Vector3 position(25+2*key[0],-7+2*key[1],25+2*key[2]);for(auto chunk:msl::app::mine_chunks())if(std::abs(chunk[0]-key[0])<=4&&std::abs(chunk[1]-key[1])<=4&&std::abs(chunk[2]-key[2])<=4)install_mine(chunk);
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
                    double distance=p.grip_reach;for(auto& other:parts){if(other.id==p.id||other.anchored||other.mass>p.cargo_limit||attached(other.id))continue;double d=visuals_.at(other.id).body->get_position().distance_to(target);if(d<distance){distance=d;id=other.id;}}held_[p.id]=id;
                }
                if(id&&visuals_.contains(id)){auto* other=visuals_.at(id).body;auto delta=target-other->get_position();if(delta.length()>p.grip_reach*2){held_.erase(p.id);continue;}auto force=(delta*120-(other->get_linear_velocity()-body->get_linear_velocity())*8).limit_length(p.grip_force*std::clamp(p.power,0.,1.));other->apply_central_force(force);if(!p.anchored)body->apply_central_force(-force);}
            }else if(p.kind=="conveyor"&&p.enabled&&p.torque>0){
                auto axis=body->get_basis().get_column(2).normalized();std::vector<RigidBody3D*> cargo;
                for(auto& q:parts)if(q.id!=p.id&&!q.anchored){auto* other=visuals_.at(q.id).body;auto pos=body->to_local(other->get_position());if(std::abs(pos.x)<p.dimensions.x*p.scale*.5&&std::abs(pos.z)<p.dimensions.z*p.scale*.5&&pos.y>0&&pos.y<p.dimensions.y*p.scale*.5+q.dimensions.y*q.scale*.65+.2)cargo.push_back(other);}
                double limit=p.torque/std::max(.1,double(cargo.size())*.2);for(auto* other:cargo){auto force=axis*std::clamp((p.rpm*.025-(other->get_linear_velocity()-body->get_linear_velocity()).dot(axis))*20,-limit,limit);other->apply_central_force(force);if(!p.anchored)body->apply_central_force(-force);}
            }else if(p.kind=="water_pump"&&p.enabled&&p.rpm>.1&&p.torque>0&&state.terrain.mode==4){
                int intake=0,outlet=0;for(auto& l:state.links)if(l.a==p.id){if(l.kind=="water_intake")intake=l.b;if(l.kind=="water_outlet")outlet=l.b;}if(!intake||!outlet)continue;
                auto a=visuals_.at(intake).body->get_position(),b=visuals_.at(outlet).body->get_position();if(a.distance_to(body->get_position())>50||b.distance_to(body->get_position())>50)continue;
                auto water=msl::app::sample_water(state.terrain,a.x,a.y,a.z);if(!water.present||a.y>water.height)continue;double head=std::max(.5,b.y-water.height+.5);if(head>p.pump_head)continue;
                double rate=std::min(p.pump_rate*std::clamp(p.rpm/120.,0.,2.),p.torque*p.rpm*.104719755*.65/(1000*std::max(.1,state.gravity)*head));
                p.measured_force=msl::app::transfer_water(state.terrain,a.x,a.y,a.z,b.x,b.y,b.z,rate*dt)/std::max(dt,.001);
            }
        }
        drill_clock_+=dt;if(drill_clock_<.25||state.terrain.mode!=4)return;double elapsed=drill_clock_;drill_clock_=0;int processed=0;
        for(auto& p:parts){if(p.kind!="drill"||!p.enabled||std::abs(p.rpm)<5||p.torque<.5||processed++>=2)continue;auto* body=visuals_.at(p.id).body;auto axis=-body->get_basis().get_column(1).normalized(),from=body->get_position()+axis*.4*p.scale;
            auto query=PhysicsRayQueryParameters3D::create(from,from+axis*1.2*p.scale,2);Dictionary hit=get_world_3d()->get_direct_space_state()->intersect_ray(query);if(hit.is_empty())continue;
            Vector3 pos=hit["position"],normal=hit["normal"],cell=pos-normal*.08;double amount=p.drill_rate*elapsed*std::clamp(std::abs(p.rpm)/120.,.1,2.)*std::clamp(p.torque/20.,.1,1.);
            msl::app::VoxelKey key{int(std::floor((cell.x-24)/2)),int(std::floor((cell.y+8)/2)),int(std::floor((cell.z-24)/2))};
            if(msl::app::occupied(state.terrain,key)&&key[1]>0){auto& progress=drill_progress_[key];progress+=amount;if(progress>=1&&msl::app::carve(state.terrain,key)){drill_progress_.erase(key);release_rock(key);break;}}
            else{invalidate_terrain();auto keys=msl::app::sculpt(state.terrain,pos.x,pos.z,p.drill_radius,-amount);if(!keys.empty())install_tiles(keys);}
        }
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
        check("TERRAIN",terrain_tiles_.size()==64&&mine_tiles_.size()==18&&!edited.empty()&&carved&&err.is_empty()&&terrain.terrain.edits.size()>0&&terrain.terrain.removed.size()==1);
        int frame=model_->add("block",{0,4,0}),wheel=model_->add("wheel",{1,4,0});build_part(*model_->find(frame));build_part(*model_->find(wheel));auto joint_err=model_->connect(frame,wheel,"hinge");build_joints();
        State joints;err=decode(package(),joints);UtilityFunctions::print("NATIVE APP JOINT DETAIL: ",err);
        check("JOINT",joint_err.empty()&&joints_.size()==1&&err.is_empty()&&joints.links.back().kind=="hinge");clear_joints();
        auto& water=model_->runtime().terrain;water.water.enabled=true;water.water.underground=true;
        double added=msl::app::add_water(water,1,0,1,4);bool water_ok=model_->water_step(.1);refresh_water_mesh();State wet;err=decode(package(),wet);UtilityFunctions::print("NATIVE APP WATER DETAIL: ",err);
        check("WATER",added==4&&water_ok&&err.is_empty()&&std::abs(msl::app::water_volume(wet.terrain)-4)<1e-7&&dynamic_water_&&!last_water_mesh_.empty());
        model_->clear();rebuild();for(auto& spec:msl::app::catalog()){int id=model_->add(spec.kind,{double(model_->state().parts.size()%10)*2,2,0});build_part(*model_->find(id));}
        check("CATALOG",visuals_.size()==85);State complete;err=decode(package(),complete);check("CATALOG SAVE",err.is_empty()&&complete.parts.size()==85);
        model_->clear();auto& wide=model_->runtime().terrain;wide.mode=4;wide.wide=true;rebuild();State larger;err=decode(package(),larger);check("WIDE",err.is_empty()&&larger.terrain.wide&&terrain_tiles_.size()>0&&terrain_tiles_.size()<256);
        check("ASSEMBLY",model_->insert_assembly(complete,{0,0,1},group_).empty()&&group_.size()==85);
        model_->clear();int winch=model_->add("winch",{0,3,0}),hook=model_->add("hook",{2,3,0});model_->connect(winch,hook,"winch_cable",3);auto& line=model_->runtime().links[0];line.segmented=true;line.cable_nodes=5;rebuild();build_joints();check("VARIABLE CABLE",cables_.size()==1&&rope_bodies_.size()==5);force_link(line,.016);clear_joints();check("CABLE CLEANUP",cables_.empty()&&rope_bodies_.empty());
        UtilityFunctions::print(ok?"NATIVE APP RESULT: PASS":"NATIVE APP RESULT: FAIL");get_tree()->quit(ok?0:1);
    }
protected:
    static void _bind_methods(){ClassDB::bind_method(D_METHOD("filter_catalog","query"),&MSLWorkshop::filter_catalog);ClassDB::bind_method(D_METHOD("apply_properties"),&MSLWorkshop::apply_properties);ClassDB::bind_method(D_METHOD("library_selected","path"),&MSLWorkshop::library_selected);ClassDB::bind_method(D_METHOD("self_test"),&MSLWorkshop::self_test);ClassDB::bind_method(D_METHOD("action","id"),&MSLWorkshop::action);ClassDB::bind_method(D_METHOD("channel","value"),&MSLWorkshop::channel);ClassDB::bind_method(D_METHOD("select_channel","index"),&MSLWorkshop::select_channel);ClassDB::bind_method(D_METHOD("set_program","program"),&MSLWorkshop::set_program);ClassDB::bind_method(D_METHOD("select_terrain","mode"),&MSLWorkshop::select_terrain);}
public:
    void _ready() override{
        if(Engine::get_singleton()->is_editor_hint())return;
        auto* os=OS::get_singleton();bool mobile=os->has_feature("mobile");model_=std::make_unique<Model>(msl_recommended_workers(os->get_processor_count(),mobile,0));Engine::get_singleton()->set_max_fps(60);
        camera_=memnew(Camera3D);add_child(camera_);camera_->set_current(true);camera_update();
        sun_=memnew(DirectionalLight3D);add_child(sun_);sun_->set_rotation_degrees(Vector3(-55,-30,0));sun_->set_shadow(false);
        auto* env=memnew(WorldEnvironment);Ref<Environment> e;e.instantiate();e->set_background(Environment::BG_COLOR);e->set_bg_color(Color(.10,.13,.18));e->set_ambient_source(Environment::AMBIENT_SOURCE_COLOR);e->set_ambient_light_color(Color(.72,.77,.88));e->set_ambient_light_energy(.8);env->set_environment(e);environment_=e;add_child(env);
        lines_=memnew(MeshInstance3D);line_mesh_.instantiate();line_material_.instantiate();line_material_->set_shading_mode(BaseMaterial3D::SHADING_MODE_UNSHADED);line_material_->set_flag(BaseMaterial3D::FLAG_ALBEDO_FROM_VERTEX_COLOR,true);lines_->set_mesh(line_mesh_);add_child(lines_);
        rain_=memnew(CPUParticles3D);add_child(rain_);rain_->set_amount(100);rain_->set_lifetime(1.2);rain_->set_emitting(false);rain_->set_use_local_coordinates(false);rain_->set_emission_shape(CPUParticles3D::EMISSION_SHAPE_BOX);rain_->set_emission_box_extents(Vector3(8,.1,8));rain_->set_direction(Vector3(0,-1,0));rain_->set_spread(5);rain_->set_gravity(Vector3(0,-8,0));rain_->set_param_min(CPUParticles3D::PARAM_INITIAL_LINEAR_VELOCITY,10);rain_->set_param_max(CPUParticles3D::PARAM_INITIAL_LINEAR_VELOCITY,13);Ref<BoxMesh> drop;drop.instantiate();drop->set_size(Vector3(.02,.34,.02));rain_->set_mesh(drop);
        flashlight_=memnew(OmniLight3D);add_child(flashlight_);flashlight_->set_param(Light3D::PARAM_RANGE,13);flashlight_->set_visible(false);ui();demo();if(os->get_cmdline_user_args().has("--self-test"))call_deferred("self_test");
    }
    void channel(double value){channels_[size_t(active_channel_)]=std::clamp(value,-1.,1.);}
    void select_terrain(int mode){if(running_){terrain_select_->select(model_->state().terrain.mode);message("Pause antes de alterar o terreno.");return;}checkpoint();model_->runtime().terrain.mode=std::clamp(mode,0,4);terrain_tool_=0;pending_tap_=false;rebuild_terrain();camera_->set_far(mode==4?300:120);message("Terreno aplicado.");}
    void select_channel(int index){active_channel_=std::clamp(index,0,7);slider_->set_value(channels_[size_t(active_channel_)]);}
    void set_program(const String& text){if(running_)return;auto* p=model_->find(selected_);if(p&&p->kind=="controller"){auto program=str(text);if(program.size()>4096){message("Programa muito longo.");return;}checkpoint();p->program=program;auto r=msl::app::evaluate(program,{},0);p->program_error=r.error;inspect();}}
    void action(int id){
        if(!model_)return;
        if(id==4){toggle();return;}if(id==5){if(running_)toggle();if(has_before_){model_->replace(before_);has_before_=false;rebuild();}message("Estado inicial restaurado.");return;}
        if(id==26){bool visible=!terrain_controls_->is_visible();terrain_controls_->set_visible(visible);if(!visible){terrain_tool_=0;pending_tap_=false;}return;}if(id==30){pan_=!pan_;message(pan_?"Arraste para mover a câmera.":"Arraste para orbitar.");return;}
        if(id==14||id==15){distance_=std::clamp(distance_*(id==14?.82:1.22),3.,70.);camera_update();return;}
        if(id==65){toggle_explorer();return;}if(id==66){flash_on_=!flash_on_;return;}if(id==67){jump_requested_=true;return;}if(id==68){explore_move_.z=-1;return;}if(id==69){explore_move_=Vector3();return;}
        if(id==41){auto* part=model_->find(selected_);camera_part_=camera_part_?0:part&&part->kind=="camera"?selected_:0;if(!camera_part_)camera_update();return;}
        if(id==62){double p95=0;if(!frame_times_.empty()){auto samples=frame_times_;std::sort(samples.begin(),samples.end());p95=samples[size_t((samples.size()-1)*.95)];}message("P95 "+String::num(p95,2)+" ms | workers "+String::num_int64(model_->workers())+" | setores "+String::num_int64(terrain_tiles_.size()));return;}
        if(id==59){worker_mode_=(worker_mode_+1)%3;auto* os=OS::get_singleton();model_->set_workers(msl_recommended_workers(os->get_processor_count(),os->has_feature("mobile"),worker_mode_));message("Perfil CPU: "+String::num_int64(worker_mode_)+" / "+String::num_int64(model_->workers())+" workers");return;}
        if(id==60){graphics_mode_=(graphics_mode_+1)%3;Engine::get_singleton()->set_max_fps(graphics_mode_==2?30:60);message("Perfil gráfico: "+String::num_int64(graphics_mode_));return;}if(id==61){adaptive_=!adaptive_;message(adaptive_?"Adaptativo ligado.":"Adaptativo desligado.");return;}
        if(running_){message("Pause para editar.");return;}
        if(id==63||id==64){checkpoint();auto& state=model_->runtime();if(id==63)state.geological_stability=!state.geological_stability;else state.mining_drop=!state.mining_drop;message("Configuração aplicada.");return;}
        if(id>=55&&id<=58){checkpoint();auto& state=model_->runtime();if(id==55){if(state.terrain.wide&&std::any_of(state.terrain.edits.begin(),state.terrain.edits.end(),[](auto& e){return std::abs(e.first[0])>96||std::abs(e.first[1])>96;})){message("Vale contém edições externas; não é possível reduzir.");return;}auto next=state;next.terrain.wide=!next.terrain.wide;auto err=Model::validate(next);if(!err.empty()){message(gs(err));return;}state.terrain.wide=next.terrain.wide;rebuild_terrain();camera_->set_far(state.terrain.wide?600:300);message(state.terrain.wide?"Vale 384 m com streaming.":"Vale 192 m.");}else if(id==56){state.weather=(state.weather+1)%3;message(state.weather==0?"Limpo":state.weather==1?"Nublado":"Chuva");}else if(id==57){state.day_cycle=!state.day_cycle;message(state.day_cycle?"Ciclo dia/noite ligado.":"Ciclo dia/noite desligado.");}else{state.destruction=!state.destruction;message(state.destruction?"Destruição ligada.":"Destruição desligada.");}return;}
        if(id==42||id==43){history(id==43);return;}if(id==44){select_group(model_->connected(selected_));message("Montagem selecionada.");return;}if(id==46){open_properties();return;}if(id==51){multi_=!multi_;if(!multi_){group_.clear();if(selected_)group_.push_back(selected_);select(selected_);}message(multi_?"Seleção múltipla ativada.":"Seleção única.");return;}
        if(id==70||id==71){open_library(id==71,2);return;}if(id==72){open_link_properties();return;}if(id==73||id==74){checkpoint();if(id==73){model_->runtime().show_grid=!model_->state().show_grid;rebuild_terrain();}else{model_->runtime().show_links=!model_->state().show_links;draw_links();}return;}if(id==52||id==53){open_library(id==52,1);return;}if(id==54){recovery_load();return;}
        if(id==45){auto ids=group_.empty()?std::vector<int>{selected_}:group_;auto assembly=model_->assembly(ids);if(assembly.parts.empty())return;checkpoint();std::vector<int> inserted;auto error=model_->insert_assembly(assembly,{1,0,1},inserted);if(!error.empty()){message(gs(error));return;}rebuild();select_group(inserted);return;}
        if((group_.size()>1&&(id>=6&&id<=10))||id>=47&&id<=50){auto ids=group_.empty()?std::vector<int>{selected_}:group_;if(!selected_)return;checkpoint();if(id==10||id==47||id==48)model_->rotate_group(ids,id==47?0:id==48?2:1,1.57079632679);else model_->translate(ids,{id==6?-.25:id==7?.25:0,id==8?.25:id==9?-.25:0,id==49?-.25:id==50?.25:0});rebuild();select_group(ids);return;}
        if(id>=27&&id<=29){if(model_->state().terrain.mode!=4){message("Selecione o vale aberto.");return;}terrain_tool_=id-26;placing_=linking_=false;pending_tap_=false;message(id==29?"Toque na rocha da mina.":"Toque no terreno para editar.");return;}
        if(id==1||id==2||id==3){terrain_tool_=0;pending_tap_=false;placing_=id==1;linking_=id==3;origin_=linking_?selected_:0;message(placing_?"Toque no chão para criar.":linking_?"Escolha origem e destino.":"Toque em uma peça.");return;}
        if(id==16){checkpoint();demo();return;}if(id==17){checkpoint();model_->clear();before_=State{};rebuild();message("Oficina limpa.");return;}if(id==18){save();return;}if(id==19){load();return;}if(id==39||id==40){open_library(id==39);return;}
        if(id>=35&&id<=38){checkpoint();auto& s=model_->runtime().terrain;if(s.mode!=4){message("Selecione o vale aberto.");return;}
            if(id==35){s.water.enabled=!s.water.enabled;terrain_tool_=0;refresh_water_mesh();message(s.water.enabled?"Água dinâmica ativada.":"Água dinâmica desativada (volumes preservados).");}
            else if(id==36){s.water.underground=!s.water.underground;refresh_water_mesh();message(s.water.underground?"Água subterrânea ativada.":"Água subterrânea desativada.");}
            else if(id==37){s.water.rain=!s.water.rain;message(s.water.rain?"Acúmulo de chuva ativado (15 mm/min por padrão).":"Acúmulo de chuva desativado.");}
            else {s.water.enabled=true;terrain_tool_=4;placing_=linking_=false;message("Toque no terreno, caverna ou mina para adicionar 4 m³.");}return;}
        if(id>=31&&id<=34){checkpoint();auto& links=model_->runtime().links;auto it=std::find_if(links.rbegin(),links.rend(),[&](auto& l){return (l.a==selected_||l.b==selected_)&&(id==34||msl::app::physical_joint(l.kind));});if(it==links.rend()){message("Selecione uma peça conectada.");return;}if(id==34){links.erase(std::next(it).base());draw_links();message("Última conexão da peça removida.");}else if(id==31){it->joint.custom=true;it->joint.axis=(it->joint.axis+1)%3;message("Eixo local: "+String::num_int64(it->joint.axis));}else if(id==32){it->joint.limited=!it->joint.limited;message(it->joint.limited?"Limite ativado.":"Limite desativado.");}else{it->joint.breakable=!it->joint.breakable;message(it->joint.breakable?"Ruptura por separação ativada.":"Ruptura desativada.");}return;}
        auto* p=model_->find(selected_);if(!p)return;auto& x=visuals_.at(selected_);
        checkpoint();switch(id){
            case 6:p->position.x-=.25;break;case 7:p->position.x+=.25;break;case 8:p->position.y+=.25;break;case 9:p->position.y=std::max(.05,p->position.y-.25);break;
            case 10:p->rotation.y+=1.57079632679;break;case 11:p->anchored=!p->anchored;break;case 12:p->enabled=!p->enabled;break;
            case 13:{int old=selected_;if(origin_==old)origin_=0;remove_child(x.body);x.body->queue_free();visuals_.erase(old);model_->erase(old);select(0);draw_links();return;}
            case 20:p->target_rpm=std::max(-600.,p->target_rpm-30);break;case 21:p->target_rpm=std::min(600.,p->target_rpm+30);break;case 22:p->channel=p->channel==active_channel_+1?0:active_channel_+1;break;
            case 23:if(p->kind=="logic")p->logic_mode=(p->logic_mode+1)%4;else if(p->kind=="valve"||p->kind=="gauge"){if(std::any_of(model_->state().links.begin(),model_->state().links.end(),[&](auto& l){return l.kind=="hose"&&(l.a==p->id||l.b==p->id);})){message("Remova as mangueiras antes de alterar o fluido.");return;}p->air=!p->air;}break;
            case 24:p->control=std::max(p->control_min,p->control-.1);break;case 25:p->control=std::min(p->control_max,p->control+.1);break;default:return;
        }
        x.body->set_position(v(p->position));x.body->set_rotation(v(p->rotation));draw_links();inspect();
    }
    void _physics_process(double dt) override{
        if(!model_)return;
        explore_tick(dt);
        if(!running_&&pending_tap_){pending_tap_=false;terrain_tap(pending_point_);}
        if(!running_)return;
        for(auto& p:model_->runtime().parts){auto& x=visuals_.at(p.id);p.position=plain(x.body->get_position());p.rotation=plain(x.body->get_rotation());
            auto vel=x.body->get_linear_velocity();p.measured_load=0;auto axis=x.body->get_basis().get_column(p.kind=="wheel"?2:1).normalized();p.actual_rpm=x.body->get_angular_velocity().dot(axis)*60/6.28318530718;
            if(p.kind=="speed_sensor")p.sensor_value=vel.length();
            else if(p.kind=="tilt_sensor")p.sensor_value=x.body->get_basis().get_column(1).normalized().dot(Vector3(0,1,0));
            else if(p.kind=="accel_sensor")p.sensor_value=(vel-x.previous_velocity).length()/std::max(dt,.0001);
            else if(p.kind=="gyro_sensor")p.sensor_value=x.body->get_angular_velocity().length()*57.295779513;
            else if(p.kind=="altitude_sensor")p.sensor_value=p.position.y;
            else if(p.kind=="water_sensor"){auto sample=msl::app::sample_water(model_->state().terrain,p.position.x,p.position.y,p.position.z);p.sensor_value=sample.present?std::max(0.,sample.height-p.position.y):0;}
            else if(p.kind=="sensor"){auto axis=x.body->get_basis().get_column(2).normalized();auto query=PhysicsRayQueryParameters3D::create(x.body->get_position()+axis*p.dimensions.z*.6,x.body->get_position()+axis*std::max(.1,p.gain),3);Array exclude;exclude.append(x.body->get_rid());query->set_exclude(exclude);Dictionary hit=get_world_3d()->get_direct_space_state()->intersect_ray(query);p.sensor_value=hit.is_empty()?p.gain:x.body->get_position().distance_to(Vector3(hit["position"]));}
            x.previous_velocity=vel;
        }
        if(!model_->step(dt,channels_)){toggle();message("Solver rejeitou o estado. Simulação pausada.");return;}
        for(auto& p:model_->runtime().parts){auto& x=visuals_.at(p.id);if(p.kind=="wheel")x.rotor->set_rotation(Vector3(0,0,p.phase));else x.rotor->set_rotation(Vector3(0,p.phase,0));
            if(!p.anchored&&p.kind=="wheel"){auto axis=x.body->get_basis().get_column(2).normalized();double target=p.rpm*6.28318530718/60.;double torque=std::clamp((target-x.body->get_angular_velocity().dot(axis))*6.,-p.torque,p.torque);x.body->apply_torque(axis*torque);p.measured_load=p.torque>.001?std::clamp(std::abs(torque)/p.torque,0.,1.):0;}
            if(p.kind=="generator"&&p.torque>.001&&std::abs(p.rpm)>.1){p.measured_load=std::clamp(p.amps*p.voltage/(p.torque*std::abs(p.rpm)*.104719755),0.,1.);}
            if(!p.anchored&&p.kind=="propeller")x.body->apply_central_force(x.body->get_basis().get_column(1).normalized()*std::clamp(p.rpm/120.,-5.,5.)*p.thrust);
            if(!p.anchored&&model_->state().terrain.mode==4){auto water=msl::app::sample_water(model_->state().terrain,p.position.x,p.position.y,p.position.z);if(water.present){double h=p.dimensions.y*p.scale;double submerged=std::clamp((water.height-p.position.y+h*.5)/std::max(.01,h),0.,1.);if(submerged>0){auto vel=x.body->get_linear_velocity();x.body->apply_central_force(Vector3((water.vx-vel.x)*p.mass*.8,p.dimensions.x*p.dimensions.y*p.dimensions.z*p.scale*p.scale*p.scale*model_->state().gravity*submerged*(p.kind=="float"?45.:8.)-vel.y*p.mass*submerged,(water.vz-vel.z)*p.mass*.8));}}}
            if(!p.anchored){auto wind=v(model_->state().wind);x.body->apply_central_force((wind-x.body->get_linear_velocity())*std::min(.1,p.mass*.02));}
            if(!p.anchored&&p.kind=="wing"){auto vel=x.body->get_linear_velocity(),up=x.body->get_basis().get_column(1).normalized();double speed=vel.length();x.body->apply_central_force(up*std::clamp(speed*speed*p.dimensions.x*p.dimensions.z*.8,0.,1000.)-vel*speed*.03);}
            if(!p.anchored&&p.kind=="track"&&p.torque>0){auto axis=x.body->get_basis().get_column(2).normalized();auto query=PhysicsRayQueryParameters3D::create(x.body->get_position(),x.body->get_position()-Vector3(0,p.dimensions.y*.8,0),2);if(!get_world_3d()->get_direct_space_state()->intersect_ray(query).is_empty())x.body->apply_central_force(axis*std::clamp((p.rpm*.025-x.body->get_linear_velocity().dot(axis))*35,-p.torque*5,p.torque*5));}
            if(!p.anchored&&p.kind=="thruster")x.body->apply_central_force(x.body->get_basis().get_column(1).normalized()*p.power*p.thrust*p.live_input);
            if(x.display)x.display->set_text(String::num(p.kind=="gauge"?p.pressure:p.sensor_value,2));
            if(p.kind=="lamp"||p.kind=="led"){x.material->set_feature(BaseMaterial3D::FEATURE_EMISSION,p.power>.01);x.material->set_emission(Color(1,.83,.35));}
        }
        for(auto& l:model_->runtime().links)force_link(l,dt);model_->report_loads();
        check_joint_strain();
        consume_impacts(dt);
        specialized_tick(dt);geology_tick(dt);
        if(model_->state().terrain.mode==4&&model_->state().terrain.water.enabled){water_clock_+=dt;if(water_clock_>=.1){double elapsed=std::min(water_clock_,1.);water_clock_=0;if(!model_->water_step(elapsed)){toggle();message("Falha no passo de água; simulação pausada.");return;}refresh_water_mesh();}}
    }
    void toggle_explorer(){
        if(explorer_){remove_child(explorer_);explorer_->queue_free();explorer_=nullptr;explore_move_=Vector3();camera_update();return;}
        if(model_->state().terrain.mode!=4){message("Explore no vale.");return;}camera_part_=0;explorer_=memnew(CharacterBody3D);add_child(explorer_);explorer_->set_collision_layer(4);explorer_->set_collision_mask(3);
        auto* col=memnew(CollisionShape3D);Ref<CapsuleShape3D> shape;shape.instantiate();shape->set_radius(.35);shape->set_height(1.7);col->set_shape(shape);explorer_->add_child(col);
        explore_spawn_=Vector3(focus_.x,msl::app::surface_height(model_->state().terrain,focus_.x,focus_.z)+1.1,focus_.z);explorer_->set_position(explore_spawn_);explore_pitch_=0;
    }
    void explore_tick(double dt){
        if(!explorer_)return;auto* input=Input::get_singleton();Vector3 move=explore_move_;move.x+=double(input->is_physical_key_pressed(KEY_D))-double(input->is_physical_key_pressed(KEY_A));move.z+=double(input->is_physical_key_pressed(KEY_S))-double(input->is_physical_key_pressed(KEY_W));
        auto world=Basis(Vector3(0,1,0),yaw_).xform(move).limit_length();auto velocity=explorer_->get_velocity();velocity.x=world.x*4;velocity.z=world.z*4;
        auto p=explorer_->get_position();auto water=msl::app::sample_water(model_->state().terrain,p.x,p.y,p.z);bool swimming=water.present&&p.y<water.height;velocity.y-=model_->state().gravity*dt*(swimming?.15:1);
        if((jump_requested_||input->is_physical_key_pressed(KEY_SPACE))&&(explorer_->is_on_floor()||swimming))velocity.y=swimming?2:5;jump_requested_=false;explorer_->set_velocity(velocity);explorer_->move_and_slide();p=explorer_->get_position();
        int extent=model_->state().terrain.wide?192:96;if(p.y<-35||std::abs(p.x)>extent||std::abs(p.z)>extent){explorer_->set_position(explore_spawn_);explorer_->set_velocity(Vector3());}
        p=explorer_->get_position()+Vector3(0,.55,0);auto dir=Vector3(-std::sin(yaw_)*std::cos(explore_pitch_),std::sin(explore_pitch_),-std::cos(yaw_)*std::cos(explore_pitch_));camera_->set_position(p);camera_->look_at(p+dir);focus_=explorer_->get_position();
    }
    void environment_tick(double dt){
        if(!model_)return;auto& state=model_->runtime();stream_clock_+=dt;if(stream_clock_>=.2){stream_clock_=0;stream_terrain();}
        if(rain_){rain_->set_position(camera_->get_position()+Vector3(0,9,0));rain_->set_emitting(state.terrain.mode==4&&state.weather==2&&graphics_mode_<2);}if(flashlight_){flashlight_->set_position(camera_->get_position());flashlight_->set_visible(flash_on_&&explorer_);}
        if(running_&&state.day_cycle)state.hour=std::fmod(state.hour+dt*24/(state.day_minutes*60),24.);weather_clock_+=dt;if(weather_clock_>=.15&&environment_.is_valid()&&sun_){weather_clock_=0;double daylight=state.terrain.mode==4?std::clamp(std::sin((state.hour-6)*.261799388)*1.25,0.,1.):1;double cloud=state.weather==0?1:state.weather==1?.68:.48;environment_->set_bg_color(Color(.08,.12,.20).lerp(Color(.53,.70,.81),daylight).lerp(Color(.38,.43,.50),(1-cloud)*daylight));environment_->set_ambient_light_energy(.25+daylight*.6*cloud);sun_->set_param(Light3D::PARAM_ENERGY,daylight*cloud*1.1);sun_->set_rotation_degrees(Vector3(-std::max(6.,daylight*65),state.hour*15,0));}
        if(running_&&dt>0&&dt<.25){frame_times_.push_back(dt*1000);if(frame_times_.size()>240)frame_times_.erase(frame_times_.begin());profile_clock_+=dt;if(profile_clock_>=2){profile_clock_=0;if(adaptive_&&frame_times_.size()>30){auto sorted=frame_times_;std::sort(sorted.begin(),sorted.end());double p95=sorted[size_t((sorted.size()-1)*.95)];double target=graphics_mode_==2?33.33:16.67;if(p95>target*1.4){++slow_windows_;fast_windows_=0;}else if(p95<target*1.08){++fast_windows_;slow_windows_=0;}else{slow_windows_=fast_windows_=0;}if(slow_windows_>=2&&graphics_mode_<2){++graphics_mode_;slow_windows_=0;Engine::get_singleton()->set_max_fps(graphics_mode_==2?30:60);}if(fast_windows_>=5&&graphics_mode_>0){--graphics_mode_;fast_windows_=0;Engine::get_singleton()->set_max_fps(graphics_mode_==2?30:60);}}}}
    }
    void _process(double dt) override{environment_tick(dt);if(camera_part_&&visuals_.contains(camera_part_)){auto* p=model_->find(camera_part_);auto* b=visuals_.at(camera_part_).body;auto axis=-b->get_global_basis().get_column(2).normalized();camera_->set_fov(p->camera_fov);auto point=b->get_global_position()+axis*p->dimensions.z*.6;camera_->set_global_position(point);camera_->look_at(point+axis.rotated(b->get_global_basis().get_column(0).normalized(),p->camera_tilt*.01745329252),b->get_global_basis().get_column(1).normalized());}if(!running_){recovery_clock_+=dt;if(recovery_clock_>=25){recovery_clock_=0;recovery_write();}}if(running_){refresh_+=dt;if(refresh_>=.1){refresh_=0;draw_links();inspect();}}}
    void _notification(int what){if(what==NOTIFICATION_APPLICATION_FOCUS_OUT||what==NOTIFICATION_APPLICATION_PAUSED){touch_=-1;drag_=false;pending_tap_=false;recovery_write();}}
    void _unhandled_input(const Ref<InputEvent>& event) override{
        if(!model_||(library_&&library_->is_visible())||(property_dialog_&&property_dialog_->is_visible())){touch_=second_touch_=-1;drag_=false;return;}
        Ref<InputEventScreenTouch> t=event;if(t.is_valid()){
            if(t->is_pressed()&&touch_<0){touch_=t->get_index();pointer_=t->get_position();moved_=false;}
            else if(t->is_pressed()&&second_touch_<0&&t->get_index()!=touch_){second_touch_=t->get_index();second_pointer_=t->get_position();pinch_distance_=pointer_.distance_to(second_pointer_);moved_=true;}
            else if(!t->is_pressed()&&t->get_index()==second_touch_){second_touch_=-1;moved_=true;}
            else if(!t->is_pressed()&&touch_==t->get_index()){if(!moved_)tap(t->get_position());touch_=-1;if(second_touch_>=0){touch_=second_touch_;second_touch_=-1;pointer_=second_pointer_;moved_=true;}}return;
        }
        Ref<InputEventScreenDrag> sd=event;if(sd.is_valid()){if(second_touch_>=0&&(sd->get_index()==touch_||sd->get_index()==second_touch_)){if(sd->get_index()==touch_)pointer_=sd->get_position();else second_pointer_=sd->get_position();double next=pointer_.distance_to(second_pointer_);if(next>10&&pinch_distance_>10){distance_=std::clamp(distance_*pinch_distance_/next,2.,100.);camera_update();}pinch_distance_=next;return;}if(sd->get_index()==touch_){if(sd->get_position().distance_to(pointer_)>8)moved_=true;if(moved_)orbit(sd->get_relative());}return;}
        if(OS::get_singleton()->has_feature("mobile"))return; // no duplicate emulated mouse clicks
        Ref<InputEventMouseButton> mb=event;if(mb.is_valid()){
            if(mb->is_pressed()&&mb->get_button_index()==MOUSE_BUTTON_WHEEL_UP){action(14);return;}if(mb->is_pressed()&&mb->get_button_index()==MOUSE_BUTTON_WHEEL_DOWN){action(15);return;}
            if(mb->get_button_index()==MOUSE_BUTTON_LEFT||mb->get_button_index()==MOUSE_BUTTON_RIGHT){
                if(mb->is_pressed()){drag_=true;pointer_=mb->get_position();moved_=mb->get_button_index()==MOUSE_BUTTON_RIGHT;}
                else if(drag_){if(!moved_)tap(mb->get_position());drag_=false;}
            }return;
        }
        Ref<InputEventMouseMotion> mm=event;if(mm.is_valid()&&drag_){if(mm->get_position().distance_to(pointer_)>8)moved_=true;if(moved_)orbit(mm->get_relative());}
    }
};
}
