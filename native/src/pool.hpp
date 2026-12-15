#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <functional>
#include <mutex>
#include <thread>
#include <vector>

namespace msl {
// Persistent threads sleep between batches. Caller participates; no nested run.
// The callable and captured storage remain alive until every worker finishes.
class Pool {
    std::mutex gate_, mutex_;
    std::array<std::condition_variable,31> wake_;
    std::condition_variable done_;
    std::vector<std::thread> threads_;
    std::function<void(size_t)> task_;
    std::atomic_size_t next_{0};
    std::atomic_uint32_t participation_{0};
    size_t count_=0, generation_=0, remaining_=0, grain_=1, active_=0;
    bool stop_=false;
    std::exception_ptr failure_;
    void consume(unsigned id) noexcept {
        try {
            for (;;) {
                const auto i=next_.fetch_add(grain_,std::memory_order_relaxed);
                if (i>=count_) break;
                participation_.fetch_or(uint32_t(1)<<id,std::memory_order_relaxed);
                for(size_t j=i;j<std::min(count_,i+grain_);++j)task_(j);
            }
        } catch (...) {
            next_.store(count_,std::memory_order_relaxed);
            std::lock_guard lock(mutex_);
            if (!failure_) failure_=std::current_exception();
        }
    }
    void worker(unsigned id) {
        size_t seen=0;
        for (;;) {
            {
                std::unique_lock lock(mutex_);
                wake_[id-1].wait(lock,[&]{return stop_ || (generation_!=seen && id<=active_);});
                if (stop_) return;
                seen=generation_;
            }
            consume(id);
            {
                std::lock_guard lock(mutex_);
                if (--remaining_==0) done_.notify_one();
            }
        }
    }
    void shutdown() noexcept {
        { std::lock_guard lock(mutex_); stop_=true; }
        for(auto& cv:wake_)cv.notify_all();
        for (auto& t:threads_) if(t.joinable()) t.join();
    }
public:
    explicit Pool(size_t workers) {
        try {
            for(size_t i=1;i<workers;++i) threads_.emplace_back([this,i]{worker(unsigned(i));});
        } catch (...) { shutdown(); throw; }
    }
    ~Pool(){ shutdown(); }
    Pool(const Pool&)=delete;
    Pool& operator=(const Pool&)=delete;
    size_t size() const noexcept {return threads_.size()+1;}
    uint32_t participation() const noexcept {return participation_.load();}
    void run(size_t count,std::function<void(size_t)> task,size_t grain=1,size_t min_tasks=4) {
        std::lock_guard gate(gate_);
        participation_.store(0);
        if (!count) return;
        grain=std::max(size_t(1),grain);
        const size_t chunks=(count+grain-1)/grain;
        if (threads_.empty() || count<min_tasks || chunks<2) {
            participation_.store(1);
            for(size_t i=0;i<count;++i) task(i);
            return;
        }
        {
            std::lock_guard lock(mutex_);
            task_=std::move(task); count_=count; grain_=grain; next_.store(0);
            failure_=nullptr; active_=std::min(threads_.size(),chunks-1); remaining_=active_; ++generation_;
        }
        for(size_t i=0;i<active_;++i)wake_[i].notify_one();
        consume(0);
        std::unique_lock lock(mutex_);
        done_.wait(lock,[&]{return remaining_==0;});
        task_={};
        if(failure_) std::rethrow_exception(failure_);
    }
};
}
