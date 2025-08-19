#ifndef THREAD_POOL_HPP_
#define THREAD_POOL_HPP_

#include <mutex>
#include <queue>
#include <atomic>
#include <vector>
#include <thread>
#include <future>
#include <iostream>
#include <functional>
#include <condition_variable>

template<typename T>
class safeQueue
{
public:
    safeQueue() = default;

    ~safeQueue() = default;

    safeQueue(const safeQueue& other) = delete;

    safeQueue& operator=(const safeQueue& other) = delete;

    safeQueue(safeQueue&& other) = delete;

    safeQueue& operator=(const safeQueue&& other) = delete;

    safeQueue(const safeQueue&& other) = delete;

    bool empty() {
        std::lock_guard<std::mutex> lock(mtx_);
        return m_queue_.empty();
    }

    size_t size() {
        std::lock_guard<std::mutex> lock(mtx_);
        return m_queue_.size();
    }

    void push(T& val) {
        std::lock_guard<std::mutex> lock(mtx_);
        m_queue_.emplace(val);
    }

    void push(T&& val) {
        std::lock_guard<std::mutex> lock(mtx_);
        m_queue_.emplace(std::move(val));
    }

    bool pop(T& val) {
        std::lock_guard<std::mutex> lock(mtx_);
        if(m_queue_.empty()) {
            return false;
        }else {
            val = std::move(m_queue_.front());  // 移动语义
            m_queue_.pop();
            return true;
        }
    }

private:
    std::queue<T> m_queue_;
    std::mutex mtx_;
};

class theradPool
{
public:
    theradPool(bool running, size_t thread_num) : running_(running), work_threads_(thread_num) {
        init();
    }
    ~theradPool() {
        running_ = false;
        istask_cv_.notify_all();
        for(auto& work_thread : work_threads_) {
            if(work_thread.joinable()) work_thread.join();
        }
    }

    // 将任务函数封装为任务队列内形式并存入任务队列
    template<typename Func, typename... Args>
    auto submit_task(Func&& func, Args... args) {
        // 推断传入函数返回类型
        using return_type = typename std::invoke_result<Func, Args...>::type;
        // 将函数与参数绑定进而封装为仅有返回值函数(可调用对象)
        std::function<return_type()> task_wrapper_1 = std::bind(std::forward<Func>(func), std::forward<Args>(args)...);
        // 将可调用对象进一步封装为可异步调用对象(利于执行任务线程执行)，返回一个future对象
        auto task_wrapper_2 = std::make_shared<std::packaged_task<return_type()>>(task_wrapper_1);
        // 通过lambda封装成任务队列任务函数形式
        task_type wrapper_function = [task_wrapper_2]() -> void {
            (*task_wrapper_2)();        // 执行任务
        };
        
        // 将任务函数存入任务对象并通知任务执行线程
        task_queue_.push(wrapper_function);
        istask_cv_.notify_one();

        return task_wrapper_2->get_future();    // 返回future对象，任务函数结果占位符，实现异步获取
    } 


private:
    void init() {
        for(size_t i = 0; i < work_threads_.size(); ++i) {
            // 将任务队列内的任务执行逻辑封装为lambda并放入任务执行线程
            auto worker = [this, i]() -> void{
                while(running_) {
                    task_type task;
                    bool task_success = false;
                    {
                        std::unique_lock<std::mutex> lock(mtx_);
                        if(this->task_queue_.empty()) {
                            this->istask_cv_.wait(lock, [&]() -> bool {return !this->task_queue_.empty();});
                        }else {
                            task_success = this->task_queue_.pop(task);
                        }
                    }
                    if(task_success) {
                        std::cout << "workers[" << i << "]" << "starting run task" << std::endl;
                        task();
                        std::cout << "workers[" << i << "]" << "ending run task" << std::endl;
                    } 
                }
            };
            // lambda放入任务任务线程执行
            work_threads_[i] = std::thread(worker);
        }
    }

    using task_type = std::function<void()>;    // 任务类型

    safeQueue<task_type> task_queue_;           // 任务队列

    std::vector<std::thread> work_threads_;     // 执行任务线程

    std::mutex mtx_;                            // 任务队列互斥锁

    std::condition_variable istask_cv_;         // 任务条件变量

    std::atomic<bool> running_;                 // 工作标志
    
};

#endif