#pragma once
#include "msl/workshop.hpp"
#include <cstdint>
#include <span>
#include <vector>
namespace msl::app {
inline constexpr uint32_t session_protocol=3, session_max_frame=8*1024*1024;
struct SessionFrame {
    std::vector<uint8_t> bytes;
    size_t offset=0;
    bool push(std::span<const uint8_t>);
    // 0 = incomplete, 1 = frame, -1 = invalid length
    int take(std::string&);
};
std::vector<uint8_t> frame_message(std::string_view);
struct RemoteEdit {
    enum Type {add,connect,remove} type=add;
    int a=0,b=0;
    std::string kind;
    Vec3 position{};
};
std::string apply_remote_edit(Workshop&,const RemoteEdit&,bool running,bool allow_edit,int& created);
}
