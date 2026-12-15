#pragma once
#include "msl/session.hpp"
#include <godot_cpp/classes/tcp_server.hpp>
#include <godot_cpp/classes/stream_peer_tcp.hpp>
#include <godot_cpp/classes/packet_peer_udp.hpp>
#include <godot_cpp/classes/json.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <functional>
#include <algorithm>
#include <memory>
namespace godot {
class MSLLanSession {
    struct Peer {
        Ref<StreamPeerTCP> tcp;msl::app::SessionFrame rx;
        PackedByteArray tx;int64_t sent=0;bool accepted=false,dead=false,editable=false;
        double age=0,idle=0;int requests=0;
        explicit Peer(Ref<StreamPeerTCP> p):tcp(p){}
        bool send(const Dictionary& row){
            auto raw=JSON::stringify(row,"",true,true).utf8();
            auto data=msl::app::frame_message(std::string_view(raw.get_data(),raw.length()));
            if(data.empty()||tx.size()-sent+int64_t(data.size())>int64_t(msl::app::session_max_frame)*2){dead=true;return false;}
            if(sent){tx=tx.slice(sent);sent=0;}PackedByteArray packet;packet.resize(data.size());std::copy(data.begin(),data.end(),packet.ptrw());tx.append_array(packet);return true;
        }
        void poll(double dt,const std::function<void(Peer&,const Dictionary&)>& handle){
            age+=dt;idle+=dt;tcp->poll();auto status=tcp->get_status();
            if(status==StreamPeerTCP::STATUS_CONNECTING){if(age>10)dead=true;return;}
            if(status!=StreamPeerTCP::STATUS_CONNECTED){dead=true;return;}
            if((!accepted&&age>12)||idle>60){dead=true;return;}
            int available=tcp->get_available_bytes();if(available>0){Array r=tcp->get_partial_data(std::min(available,65536));if(r.size()!=2||int(r[0])!=OK){dead=true;return;}PackedByteArray p=r[1];if(!rx.push(std::span<const uint8_t>(p.ptr(),p.size()))){dead=true;return;}idle=0;}
            for(int i=0;i<16&&!dead;++i){std::string raw;int result=rx.take(raw);if(result<0){dead=true;break;}if(!result)break;
                Variant v=JSON::parse_string(String::utf8(raw.data(),raw.size()));if(v.get_type()!=Variant::DICTIONARY){dead=true;break;}handle(*this,Dictionary(v));}
            if(!dead&&sent<tx.size()){auto data=tx.slice(sent,std::min(sent+65536,tx.size()));Array r=tcp->put_partial_data(data);if(r.size()!=2||int(r[0])!=OK){dead=true;return;}sent+=int64_t(r[1]);if(sent==tx.size()){tx.clear();sent=0;}}
        }
    };
    Ref<TCPServer> server_;Ref<PacketPeerUDP> discovery_;std::vector<std::unique_ptr<Peer>> peers_;
    std::unique_ptr<Peer> client_;String secret_,observer_secret_;int port_=0;double heartbeat_=0,discover_age_=0,rate_=0;bool discover_client_=false;
    static Dictionary message(const String& type){Dictionary d;d["type"]=type;return d;}
public:
    std::function<String()> snapshot;
    std::function<String(const Dictionary&)> edit;
    std::function<void(const String&)> received,notice,found;
    std::function<void(const Dictionary&)> poses;
    bool hosting()const{return server_.is_valid();}
    bool guest()const{return bool(client_);}
    bool connected()const{return client_&&client_->accepted;}
    bool can_edit()const{return connected()&&client_->editable;}
    int count()const{int n=0;for(auto& p:peers_)if(p->accepted&&!p->dead)++n;return n;}
    void close(){if(server_.is_valid())server_->stop();server_.unref();if(discovery_.is_valid())discovery_->close();discovery_.unref();peers_.clear();client_.reset();discover_client_=false;secret_="";observer_secret_="";heartbeat_=rate_=0;}
    String host(int port,const String& token,const String& observer=String()){
        close();if(port<1024||port>65535||token.length()<8||token.length()>128)return "Porta inválida ou senha menor que 8 caracteres.";
        if(!observer.is_empty()&&(observer.length()<8||observer.length()>128||observer==token))return "Senha de observador inválida ou igual à de edição.";observer_secret_=observer;
        server_.instantiate();if(server_->listen(port,"0.0.0.0")!=OK){close();return "Não foi possível abrir a porta TCP.";}port_=port;secret_=token;
        discovery_.instantiate();if(discovery_->bind(port,"0.0.0.0")!=OK)discovery_.unref();
        return "";
    }
    String join(const String& address,int port,const String& token){
        close();if(address.is_empty()||address.length()>255||port<1024||port>65535||token.length()<8||token.length()>128)return "Endereço, porta ou senha inválida.";
        Ref<StreamPeerTCP> tcp;tcp.instantiate();if(tcp->connect_to_host(address,port)!=OK)return "Falha ao conectar.";
        secret_=token;client_=std::make_unique<Peer>(tcp);Dictionary d=message("hello");d["version"]=int(msl::app::session_protocol);d["token"]=secret_;client_->send(d);return "";
    }
    String discover(int port){
        if(hosting()||guest())return "Encerre a sessão antes de procurar.";
        if(port<1024||port>65535)return "Porta inválida.";
        if(discovery_.is_valid())discovery_->close();discovery_.instantiate();if(discovery_->bind(0,"0.0.0.0")!=OK){discovery_.unref();return "Falha ao abrir descoberta.";}
        discovery_->set_broadcast_enabled(true);discovery_->set_dest_address("255.255.255.255",port);auto err=discovery_->put_packet(String("MSL_DISCOVER_3").to_utf8_buffer());discover_client_=err==OK;discover_age_=0;return err==OK?"":"Falha na descoberta.";
    }
    void publish(Peer* only=nullptr){
        if(!snapshot||(!only&&count()==0))return;String raw=snapshot();if(raw.to_utf8_buffer().size()>int64_t(msl::app::session_max_frame)/2){if(notice)notice("Oficina excede o orçamento de sincronização.");return;}
        Dictionary d=message("snapshot");d["world"]=raw;for(auto& p:peers_)if(p->accepted&&!p->dead&&(!only||p.get()==only))p->send(d);
    }
    void publish_poses(const Array& rows){if(!hosting()||count()==0)return;Dictionary d=message("poses");d["rows"]=rows;for(auto& p:peers_)if(p->accepted&&!p->dead&&p->tx.size()==p->sent)p->send(d);}
    void request(Dictionary d){if(can_edit()){d["type"]="edit";client_->send(d);}}
    void refresh(){if(connected())client_->send(message("refresh"));}
    void tick(double dt){
        heartbeat_+=dt;rate_+=dt;if(rate_>=1){rate_=0;for(auto& p:peers_)p->requests=0;}
        if(discovery_.is_valid()){for(int i=0;i<8&&discovery_->get_available_packet_count()>0;++i){auto raw=discovery_->get_packet().get_string_from_utf8();auto ip=discovery_->get_packet_ip();int port=discovery_->get_packet_port();if(hosting()&&raw=="MSL_DISCOVER_3"){discovery_->set_dest_address(ip,port);discovery_->put_packet((String("MSL_HOST_3:")+String::num_int64(port_)).to_utf8_buffer());}else if(discover_client_&&raw.begins_with("MSL_HOST_3:")&&found)found(ip+":"+raw.substr(11));}if(discover_client_&&(discover_age_+=dt)>4){discovery_->close();discovery_.unref();discover_client_=false;}}
        if(hosting()){
            while(server_->is_connection_available()&&peers_.size()<8)peers_.push_back(std::make_unique<Peer>(server_->take_connection()));
            if(peers_.size()>=8&&server_->is_connection_available()){auto p=server_->take_connection();p->disconnect_from_host();}
            for(auto& p:peers_)p->poll(dt,[&](Peer& peer,const Dictionary& d){
                String type=d.get("type","");if(!peer.accepted){Variant version=d.get("version",0);if(type!="hello"||(version.get_type()!=Variant::INT&&version.get_type()!=Variant::FLOAT)||double(version)!=msl::app::session_protocol||d.get("token",Variant()).get_type()!=Variant::STRING){peer.dead=true;return;}String token=d["token"];peer.editable=token==secret_;if(!peer.editable&&(observer_secret_.is_empty()||token!=observer_secret_)){peer.dead=true;return;}peer.accepted=true;auto welcome=message("welcome");welcome["editable"]=peer.editable;peer.send(welcome);publish(&peer);return;}
                if(type=="ping"){peer.send(message("pong"));return;}if(++peer.requests>8){peer.dead=true;return;}
                if(type=="refresh"){publish(&peer);return;}if(type=="edit"&&edit){String err=peer.editable?edit(d):String("Permissão de edição negada.");Dictionary reply=message("result");reply["text"]=err.is_empty()?String("Alteração aceita pelo anfitrião."):err;peer.send(reply);if(err.is_empty())publish();}else peer.dead=true;
            });std::erase_if(peers_,[](auto& p){return p->dead;});
        }
        if(client_){client_->poll(dt,[&](Peer& peer,const Dictionary& d){String type=d.get("type","");if(type=="welcome"){peer.accepted=true;peer.editable=bool(d.get("editable",false));}else if(type=="snapshot"&&peer.accepted){if(received)received(String(d.get("world","")));}else if(type=="poses"&&peer.accepted){if(poses)poses(d);}else if(type=="result"&&peer.accepted){if(notice)notice(String(d.get("text","")));}else if(type!="pong")peer.dead=true;});if(client_->dead){client_.reset();if(notice)notice("Sessão desconectada.");}else if(heartbeat_>=5)client_->send(message("ping"));}
        if(heartbeat_>=5)heartbeat_=0;
    }
};
}
