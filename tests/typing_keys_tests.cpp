#include "typing_keys.h"
#include <iostream>
#include <stdexcept>

namespace {
void require(bool value,const char* cause){if(!value)throw std::runtime_error(cause);}
}
int main(){
    try{
        enum{w,enter,q,count};
        mt2fw::mt2::TypingKeys<count> typing;bool keys[count]{};
        keys[w]=true;
        require(typing.filter(keys,count,false)[w],"A key does not reach the game without a text field");
        const auto* seen=typing.filter(keys,count,true);
        require(!seen[w]&&!seen[enter]&&!seen[q],"A key reaches the game while a text field is open");
        keys[enter]=true;typing.filter(keys,count,true);
        keys[q]=true;
        seen=typing.filter(keys,count,false);
        require(!seen[w]&&!seen[enter],"A key from the text field reaches the game after it");
        require(seen[q],"A new key waits for the keys of the text field");
        keys[w]=false;typing.filter(keys,count,false);keys[w]=true;
        seen=typing.filter(keys,count,false);
        require(seen[w]&&!seen[enter],"A key pressed again does not reach the game");
        std::cout<<"typing keys: ok\n";return 0;
    }catch(const std::exception& error){std::cerr<<error.what()<<'\n';return 1;}
}
