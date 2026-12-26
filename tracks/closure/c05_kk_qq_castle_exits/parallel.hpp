#include <thread>
#include <mutex>
#include <atomic>
constexpr int NT=14;
std::mutex outputMutex;
template<typename F> void parallel(int n, F run){
    std::atomic<int> next{0};
    std::vector<std::thread> pool;
    for(int t=0;t<std::min(NT,n);++t)pool.emplace_back([&,t]{
        for(;;){int k=next++; if(k>=n)break;run(k,t);}
    });
    for(auto &p:pool)p.join();
}
