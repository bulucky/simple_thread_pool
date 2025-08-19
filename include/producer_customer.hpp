#ifndef PRODUCER_CUSTOMRT_HPP_
#define PRODUCER_CUSTOMRT_HPP_

#include <queue>
#include <mutex>
#include <atomic>
#include <thread>
#include <vector>
#include <iostream>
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

template<typename T>
class producerCustomerModel
{
public:
    producerCustomerModel(bool running, const size_t warehouse_max_size, const uint8_t producer_num, const uint8_t customer_num) : 
        running_(running), warehouse_max_size_(warehouse_max_size), producer_(producer_num), customer_(customer_num)  {
        init();
    }

     producerCustomerModel() : 
        running_(true), warehouse_max_size_(20), producer_(2), customer_(2)  {
        init();
    }

    ~producerCustomerModel() {
        running_ = false;

        isempty_cv_.notify_all();
        isfull_cv_.notify_all();
        
        for (auto& producer : producer_) if(producer.joinable()) producer.join();
        for (auto& customer : customer_) if(customer.joinable()) customer.join();
    }

private:
    bool isfull() {
        if(warehouse_.size() >= warehouse_max_size_) {
            return true;
        }else {
            return false;
        }
    }

    void init() {
        for(size_t i = 0; i < producer_.size(); ++i) {
            producer_[i] = std::thread(&producerCustomerModel::produce_task, this);
        }
         for(size_t i = 0; i < customer_.size(); ++i) {
            customer_[i] = std::thread(&producerCustomerModel::custom_task, this);
        }
    }

    void produce_task() {
        while(running_) {
            std::unique_lock<std::mutex> lock(mtx_);
            // 仓库满
            if(isfull()) {
                std::cout << "producer:warehouse is full!" << std::endl;
                isfull_cv_.wait(lock, [&]()->bool {return !this->isfull();});      // 
            }else {
                T val = 3;
                warehouse_.push(val);
                std::cout << "producer:produce element!" << 3 << std::endl;
                isempty_cv_.notify_one();
            }
        }
    }

    void custom_task() {
        while(running_) {
            std::unique_lock<std::mutex> lock(mtx_);
            if(warehouse_.empty()) {
                std::cout << "customer:warehouse is empty!" << std::endl;
                isempty_cv_.wait(lock, [&]()->bool {return !this->warehouse_.empty();});     //
            }else {
                T res;
                warehouse_.pop(res);
                std::cout << "customer:consume element!"<< res+1 << std::endl;
                isfull_cv_.notify_one();
            }
        }
    }

    safeQueue<T> warehouse_;

    size_t warehouse_max_size_;

    std::mutex mtx_;

    std::condition_variable isfull_cv_;
    std::condition_variable isempty_cv_;

    std::vector<std::thread> producer_;
    std::vector<std::thread> customer_;

    std::atomic<bool> running_;
};

#endif