#include <Monitor/Metric.h>
#include <ctime>
#include <strstream>
#include <iomanip>

using namespace std;
namespace Xbat {

Metric::Metric(float val, int state) : state_(state) {
    valType_ = 1;
    val_.floatVal = val;
    time_ = std::time(nullptr);
}

Metric::Metric(int val, int state) : state_(state) {
    valType_ = 0;
    val_.intVal = val;
    time_ = std::time(nullptr);
}

Metric::Metric(int state) : state_(state) { time_ = std::time(nullptr); }


string Metric::ValueTxt() {
    if (valType_) {
        std::stringstream ss;
        ss << fixed << setprecision(3) << val_.floatVal;
        return ss.str();
    }
    return to_string(val_.intVal);
}

float Metric::ValueFloat() {
    return val_.floatVal;
}

int Metric::ValueInt() {
    return val_.intVal;
}

int Metric::State() { return state_; }
uint Metric::Time() { return time_; }

string Metric::ID() {
    return to_string(group_) + "_" + to_string(addr_) + "_" + to_string(index_);
}
}