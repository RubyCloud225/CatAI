#include "../src/gui/ChatBlocks.hpp"
#include <cassert>
#include <iostream>
using namespace catai::desktop::chat;
int main(){
 auto a=blocks("Hello **world**\n\n```cpp\nint x = 1;\n```\nNext\n~~~sh\necho hi\n~~~\n");
 assert(a.size()==4 && !a[0].code && a[1].code && a[1].language=="cpp" && a[1].text=="int x = 1;\n" && a[3].text=="echo hi\n");
 auto b=blocks("````python\n```\nx\n"); assert(b.size()==1 && b[0].code && b[0].text=="```\nx\n");
 auto c=blocks("    ```not-a-fence\n"); assert(c.size()==1&&!c[0].code);
 auto d=blocks("```cpp\n  x  \r\n```"); assert(d[0].text=="  x  \r\n");
 assert(blocks("").empty());
 std::cout<<"PASS Markdown fence parsing, streaming, multiple languages and exact code bytes\n";
}
