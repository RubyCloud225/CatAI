#include "catai/TaskClassifier.hpp"
#include <iostream>
#include <string>
int main(){using namespace catai;int failures=0;auto check=[&](bool b,const char* m){if(!b){++failures;std::cerr<<m<<'\n';}};
check(classify_task("What is FIFO?").complexity==TaskComplexity::Simple,"simple");
check(classify_task("Write a C++ class").kind==TaskKind::Coding,"coding");
check(classify_task("Write a thread-safe FIFO queue").complexity==TaskComplexity::Complex,"concurrency");
check(classify_task("Explain this",true).kind==TaskKind::SourceExplanation,"source");
check(classify_task("hello",false,true).kind==TaskKind::Patch,"trusted patch");
check(classify_task("hello",false,true,true).kind==TaskKind::Repair,"trusted repair");
check(classify_task("hello",false,true,true).suggested_reasoning==1024,"repair budget");
check(classify_task("whatever").suggested_reasoning==1024,"uncertain fallback");
check(classify_task(std::string(3000,'x')).complexity==TaskComplexity::Complex,"large input");
check(!has_word("showcase classroom","class"),"word boundary");
check(has_word("DEBUG now","debug"),"case folding");
check(classify_task("hello",true).complexity==TaskComplexity::Moderate,"source precedence");
return failures?1:0;}
