#pragma once
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
namespace msl::app {
struct Timing {double median=0,p95=0,p99=0,peak=0;size_t n=0;};
template<size_t N=240> class TimingWindow {
    std::array<double,N> values_{};size_t count_=0,next_=0;
public:
    void add(double v){if(!std::isfinite(v)||v<0)return;values_[next_]=v;next_=(next_+1)%N;count_=std::min(N,count_+1);}
    void clear(){count_=next_=0;}
    size_t size()const{return count_;}
    Timing stats()const{if(!count_)return {};auto copy=values_;std::sort(copy.begin(),copy.begin()+count_);auto q=[&](double p){return copy[size_t((count_-1)*p)];};return {q(.5),q(.95),q(.99),copy[count_-1],count_};}
};
template<class Window> struct ScopeTiming {
    Window& target;std::chrono::steady_clock::time_point start=std::chrono::steady_clock::now();
    ~ScopeTiming(){target.add(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());}
};
struct QualityController {
    int slow=0,fast=0;
    int update(int current,double frame95,double physics95){double target=current==2?33.333:16.667;
        if(frame95>target*1.25||physics95>12){++slow;fast=0;}else if(frame95<target*1.08&&physics95<7){++fast;slow=0;}else slow=fast=0;
        if(slow>=3&&current<2){slow=fast=0;return current+1;}if(fast>=10&&current>0){slow=fast=0;return current-1;}return current;}
};
}
