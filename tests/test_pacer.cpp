#include "catai/Pacer.hpp"
#include <iostream>
int main(){using P=catai::Pacer;using namespace std::chrono;P p(15);auto t=P::Clock::now();if(!p.wait(t,{}))return 1;if(P::Clock::now()-t<milliseconds(66))return 2;if(p.wait(P::Clock::now(),[]{return true;}))return 3;try{P bad(0);return 4;}catch(const std::invalid_argument&){}return 0;}
