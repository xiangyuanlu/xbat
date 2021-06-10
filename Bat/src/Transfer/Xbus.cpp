#include <Transfer/Xbus.h>


json Xbus::getInfo() {
    json js;
    js["r_num"] = 10;
    js["i_num"] = 10;
    js["v_num"] = 10;
    return js;
}
