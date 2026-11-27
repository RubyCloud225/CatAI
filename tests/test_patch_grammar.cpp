#include "catai/PatchGrammar.hpp"
#include <iostream>
int main(){
    using catai::safe_patch_transition;
    if(!safe_patch_transition("reason</think>\n \t\r") ||
       !safe_patch_transition("</think>") ||
       safe_patch_transition("reason</think>{") ||
       safe_patch_transition("reason</think>```json") ||
       safe_patch_transition("reason without delimiter") ||
       safe_patch_transition("</think>\n</think>")){
        std::cerr<<"Unsafe reasoning boundary accepted or valid boundary rejected\n";return 1;
    }
    return 0;
}
