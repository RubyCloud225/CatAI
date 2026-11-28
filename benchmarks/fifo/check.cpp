#include "queue.hpp"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <future>
#include <iostream>
#include <thread>
#include <vector>
using namespace std::chrono_literals;
bool check(bool result, const char* id) {
    std::cout << (result ? "PASS " : "FAIL ") << id << std::endl;
    return result;
}
int main() {
    bool ok = true;
    { ThreadSafeFIFOQueue q; q.enqueue(1); q.enqueue(2); q.enqueue(3); q.close();
      ok &= check(q.dequeue()==1 && q.dequeue()==2 && q.dequeue()==3 && !q.dequeue(), "FIFO-01 order and drain"); }
    { ThreadSafeFIFOQueue q; q.close();
      ok &= check(!q.enqueue(4) && !q.dequeue(), "FIFO-02 reject after close"); }
    { ThreadSafeFIFOQueue q; q.enqueue(-1); q.close();
      ok &= check(q.dequeue()==-1 && !q.dequeue(), "FIFO-03 negative data"); }
    { ThreadSafeFIFOQueue q; q.close(); q.close();
      ok &= check(!q.dequeue() && !q.enqueue(1), "FIFO-04 repeated close"); }
    { ThreadSafeFIFOQueue q; std::promise<void> entered; auto ready=entered.get_future();
      auto consumer=std::async(std::launch::async,[&]{ entered.set_value(); return q.dequeue(); });
      ready.wait(); const bool waited=consumer.wait_for(50ms)==std::future_status::timeout;
      q.close(); const bool woke=consumer.wait_for(1s)==std::future_status::ready;
      if (!woke) { check(false,"FIFO-05 blocked consumer wake"); std::_Exit(1); }
      ok &= check(waited && !consumer.get(), "FIFO-05 blocked consumer wake"); }
    { ThreadSafeFIFOQueue q; std::vector<int> got; std::mutex collected; std::atomic<bool> accepted{true};
      std::vector<std::thread> consumers, producers;
      for(int i=0;i<3;++i) consumers.emplace_back([&]{while(auto value=q.dequeue()){std::lock_guard lock(collected);got.push_back(*value);}});
      for(int i=0;i<4;++i) producers.emplace_back([&,i]{for(int j=0;j<100;++j)if(!q.enqueue(i*100+j))accepted=false;});
      for(auto& t:producers)t.join();
      q.close();
      for(auto& t:consumers)t.join();
      std::sort(got.begin(),got.end()); bool exact=got.size()==400;
      for(int i=0;exact && i<400;++i)exact=got[i]==i;
      ok &= check(accepted && exact,"FIFO-06 concurrent delivery"); }
    return ok ? 0 : 1;
}
