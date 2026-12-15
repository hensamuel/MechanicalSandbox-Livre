#pragma once
#include "save_codec.hpp"
#include <godot_cpp/classes/json.hpp>
#include <functional>
#include <map>
#include <set>
namespace godot {
class MSLRegionSave {
    using Key=std::array<int,2>;
    static Key region(double x,double z){return {int(std::floor(x/96)),int(std::floor(z/96))};}
    static Dictionary dict(const Dictionary& d,const char* key){Variant v=d.get(key,Variant());return v.get_type()==Variant::DICTIONARY?Dictionary(v):Dictionary();}
    static Array array(const Dictionary& d,const char* key){Variant v=d.get(key,Variant());return v.get_type()==Variant::ARRAY?Array(v):Array();}
    static bool hash_valid(const String& h){if(h.length()!=64)return false;for(int i=0;i<h.length();++i){auto c=h.unicode_at(i);if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')))return false;}return true;}
public:
    struct Bundle{String manifest;std::vector<std::pair<String,String>> chunks;};
    static bool manifest_payload(const String& raw,Dictionary& result){
        Variant v=MSLSaveCodec::parse(raw);if(v.get_type()!=Variant::DICTIONARY)return false;Dictionary d=v;
        if(String(d.get("format",""))!="MechanicalSandbox-Regions"||int(d.get("schema",0))!=1||d.get("payload",Variant()).get_type()!=Variant::STRING)return false;
        String payload=d["payload"];if(String(d.get("sha256",""))!=payload.sha256_text())return false;v=MSLSaveCodec::parse(payload);if(v.get_type()!=Variant::DICTIONARY)return false;result=v;return result.get("global",Variant()).get_type()==Variant::DICTIONARY&&result.get("regions",Variant()).get_type()==Variant::ARRAY;
    }
    static Bundle split(const Dictionary& input){
        Dictionary global=input.duplicate(true);std::map<Key,Dictionary> regions;
        auto add_row=[&](Key k,const char* name,Variant row){auto& r=regions[k];Array a=array(r,name);a.append(row);r[name]=a;};
        auto add_key=[&](Key k,const char* name,Variant key,Variant value){auto& r=regions[k];Dictionary a=dict(r,name);a[key]=value;r[name]=a;};
        for(auto name:{"terrain_edits","scenery_damage","flood_state"}){Dictionary src=dict(global,name),remaining;Array keys=src.keys();for(int i=0;i<keys.size();++i){String key=keys[i];auto c=key.split(":");if(c.size()<2||!c[0].is_valid_int()||!c[1].is_valid_int()){remaining[key]=src[key];continue;}double scale=String(name)=="flood_state"?2.:1.;add_key(region(double(c[0].to_int())*scale,double(c[1].to_int())*scale),name,key,src[key]);}global[name]=remaining;}
        Array removed=array(global,"regional_removed");for(int i=0;i<removed.size();++i){Array row=removed[i];add_row(region(double(row[0])*2,double(row[2])*2),"regional_removed",row);}global["regional_removed"]=Array();
        Dictionary life=dict(global,"life");Array entities=array(life,"entities"),generated=array(life,"generated");for(int i=0;i<entities.size();++i){Array row=entities[i];add_row(region(double(row[2]),double(row[3])),"entities",row);}for(int i=0;i<generated.size();++i){Array row=generated[i];add_row(region(double(row[0]),double(row[1])),"generated",row);}life["entities"]=Array();life["generated"]=Array();global["life"]=life;
        Bundle b;Array hashes;for(auto& [key,chunk]:regions){Array pos;pos.append(key[0]);pos.append(key[1]);chunk["region"]=pos;String raw=JSON::stringify(chunk,"",true,true),hash=raw.sha256_text();hashes.append(hash);b.chunks.push_back({hash,raw});}
        Dictionary payload;payload["global"]=global;payload["regions"]=hashes;String raw=JSON::stringify(payload,"",true,true);Dictionary envelope;envelope["format"]="MechanicalSandbox-Regions";envelope["schema"]=1;envelope["payload"]=raw;envelope["sha256"]=raw.sha256_text();b.manifest=JSON::stringify(envelope);return b;
    }
    static String merge(const String& manifest,const std::function<String(const String&)>& reader,Dictionary& output){
        Dictionary payload;if(!manifest_payload(manifest,payload))return "Manifesto regional inválido.";
        Dictionary global=Dictionary(payload["global"]).duplicate(true),life=dict(global,"life");Array hashes=payload["regions"];if(hashes.size()>4096)return "Regiões demais.";
        std::set<std::string> seen;size_t bytes=manifest.to_utf8_buffer().size();
        for(int i=0;i<hashes.size();++i){if(hashes[i].get_type()!=Variant::STRING)return "Hash inválido.";String hash=hashes[i];if(!hash_valid(hash)||!seen.insert(std::string(hash.utf8().get_data())).second)return "Hash inválido ou duplicado.";String raw=reader(hash);bytes+=raw.to_utf8_buffer().size();if(bytes>67108864||raw.is_empty()||raw.sha256_text()!=hash)return "Região ausente, corrompida ou acima do orçamento.";Variant parsed=MSLSaveCodec::parse(raw);if(parsed.get_type()!=Variant::DICTIONARY)return "Região inválida.";Dictionary chunk=parsed;
            for(auto name:{"terrain_edits","scenery_damage","flood_state"}){Dictionary dst=dict(global,name),src=dict(chunk,name);Array keys=src.keys();for(int j=0;j<keys.size();++j){if(dst.has(keys[j]))return "Chave regional duplicada.";dst[keys[j]]=src[keys[j]];}global[name]=dst;}
            auto append=[&](Dictionary& dst,const char* name){Array a=array(dst,name),b=array(chunk,name);a.append_array(b);dst[name]=a;};append(global,"regional_removed");append(life,"entities");append(life,"generated");
        }
        global["life"]=life;output=global;return "";
    }
};
}
