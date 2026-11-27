#pragma once
#include <string>
#include <string_view>
#include <deque>
#include <algorithm>
namespace catai {
class ConversationMemory {
public:
 struct Turn {std::string user, answer;};
 static constexpr size_t max_bytes=8192, max_turns=8;
 bool enabled=true;
 size_t discarded=0;
 const auto& turns() const {return turns_;}
 size_t bytes() const {size_t n=0;for(auto& t:turns_)n+=t.user.size()+t.answer.size();return n;}
 void clear(){turns_.clear();discarded=0;}
 void remember(std::string_view user,std::string_view answer){
  if(!enabled||answer.empty())return;
  turns_.push_back({excerpt(user,1024),excerpt(answer,2048)});
  while(turns_.size()>max_turns||bytes()>max_bytes){turns_.pop_front();++discarded;}
 }
 std::string prompt(std::string_view current,size_t allowance) const {
  if(!enabled||turns_.empty()||allowance<128)return std::string(current);
  std::string history;
  for(auto i=turns_.rbegin();i!=turns_.rend();++i){
   auto entry="Previous user: "+i->user+"\nPrevious answer: "+i->answer+"\n";
   if(history.size()+entry.size()+96>allowance)break;
   history=entry+history;
  }
  if(history.empty())return std::string(current);
  return "Conversation excerpts (may be incomplete):\n"+history+"\nCurrent user request:\n"+std::string(current);
 }
private:
 static std::string excerpt(std::string_view s,size_t limit){
  std::string clean;clean.reserve(std::min(s.size(),limit));
  auto append=[&](std::string_view part){for(char c:part)clean+=c=='<'?'[':c=='>'?']':c;};
  if(s.size()<=limit){append(s);return clean;}
  size_t a=(limit-32)/2,b=s.size()-(limit-32-a);
  while(a>0&&(static_cast<unsigned char>(s[a])&0xc0)==0x80)--a;
  while(b<s.size()&&(static_cast<unsigned char>(s[b])&0xc0)==0x80)++b;
  append(s.substr(0,a));clean+="\n[excerpt omitted]\n";append(s.substr(b));return clean;
 }
 std::deque<Turn> turns_;
};
}
