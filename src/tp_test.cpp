#include <thread_pool.hpp>

using namespace std::chrono_literals;

int func_add(int a, int b) {
    std::this_thread::sleep_for(100ms);
    return a+b;
}

int main(int argc, char const *argv[]) 
{
    std::cout << "--------thread pool--------" << std::endl;
    theradPool tp(true, std::thread::hardware_concurrency());
    
    std::vector<std::future<int>> res(16);
    for(size_t i = 0; i < 16; ++i) {
        res[i] = tp.submit_task(func_add, i, i+1);
    }
    
    std::this_thread::sleep_for(10s);

    for(size_t i = 0; i < 16; ++i) {
        std::cout << "workers[" << i << "]" << res[i].get() << std::endl;
    }

    return 0;
}