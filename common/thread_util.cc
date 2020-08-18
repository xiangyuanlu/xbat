#include "thread_util.h"

void ThreadProcess(callback fn, initializer_list<string> list) {
    fn(list);
}
