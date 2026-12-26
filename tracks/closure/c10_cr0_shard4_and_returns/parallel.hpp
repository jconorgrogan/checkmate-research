#pragma once
#include <thread>
#include <mutex>
#include <atomic>
#include <chrono>
#ifdef _OPENMP
#include <omp.h>
#endif
double seconds(){
 using namespace std::chrono;
 static const auto start=steady_clock::now();
 return duration<double>(steady_clock::now()-start).count();
}
template<class F> void parallel(int n,int nt,F work){
#ifdef _OPENMP
 #pragma omp parallel for schedule(dynamic,1) num_threads(nt)
 for(int i=0;i<n;++i)work(i);
#else
 std::atomic<int> next{};
 std::vector<std::thread> pool;
 for(int i=0;i<nt;++i)pool.emplace_back([&]{
   for(int j;(j=next++)<n;)work(j);
 });
 for(auto& t:pool)t.join();
#endif
}
