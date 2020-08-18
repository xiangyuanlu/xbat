#include <thread>
#include "typedef.h"

//thread api
//example:
/*    auto fn = [](initializer_list<string> list) {
        cout<<"fn start"<<endl;
        for (auto a : list) {
            cout<<a<<" ";
        }
        cout<<"fn end"<<endl;
    };

    ThreadProcess(fn, {"s1", "s2"});

 * */

typedef void(*callback)(initializer_list<string> list);
void ThreadProcess(callback fn, initializer_list<string> list);

