// bbport (Android): the NDK's libc++ deliberately omits std::jthread and
// std::stop_token, but shadPS4's net code uses both. This is the small subset
// of the C++20 API that bbnet needs, backed by std::thread and an atomic flag.
#pragma once
#ifdef __ANDROID__
#include <atomic>
#include <memory>
#include <thread>
#include <utility>

namespace std {
class stop_token {
public:
    stop_token() noexcept = default;
    bool stop_requested() const noexcept { return flag_ && flag_->load(memory_order_acquire); }
    bool stop_possible() const noexcept { return static_cast<bool>(flag_); }

private:
    friend class jthread;
    explicit stop_token(shared_ptr<atomic_bool> flag) noexcept : flag_(std::move(flag)) {}
    shared_ptr<atomic_bool> flag_;
};

class jthread {
public:
    jthread() noexcept = default;
    template <class F>
    explicit jthread(F&& func) : flag_(make_shared<atomic_bool>(false)) {
        thread_ = std::thread([fn = std::forward<F>(func), flag = flag_]() mutable { fn(stop_token(flag)); });
    }
    ~jthread() {
        if (thread_.joinable()) thread_.join();
    }
    jthread(jthread&&) noexcept = default;
    jthread& operator=(jthread&& other) noexcept {
        if (thread_.joinable()) thread_.join();
        thread_ = std::move(other.thread_);
        flag_ = std::move(other.flag_);
        return *this;
    }
    jthread(const jthread&) = delete;
    jthread& operator=(const jthread&) = delete;

    bool joinable() const noexcept { return thread_.joinable(); }
    void join() { thread_.join(); }
    void detach() { thread_.detach(); }
    thread::id get_id() const noexcept { return thread_.get_id(); }
    void request_stop() noexcept { if (flag_) flag_->store(true, memory_order_release); }
    stop_token get_stop_token() const noexcept { return stop_token(flag_); }

private:
    std::thread thread_;
    shared_ptr<atomic_bool> flag_;
};
} // namespace std
#endif
