#include <Monitor/Metric.h>
#include <ctime>
#include <strstream>
#include <iomanip>

using namespace std;
namespace Xbat {


Metric::Metric(std::string val, int state){
    valType_ = 2;
    strVal = val;
    time_ = std::time(nullptr);
}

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

Metric::Metric(int state) : state_(state) { time_ = std::time(nullptr); valType_ = 2;}


string Metric::ValueTxt() {
    if (valType_ == 1) {
        std::stringstream ss;
        ss << fixed << setprecision(3) << val_.floatVal;
        return ss.str();
    } else if (valType_ == 2) {
        return strVal;
    }
    return to_string(val_.intVal);
}

float Metric::ValueFloat() {
    return val_.floatVal;
}

int Metric::ValueInt() {
    return val_.intVal;
}

string Metric::ValueStr() {
    return strVal;
}

int Metric::State() { return state_; }
uint Metric::Time() { return time_; }

string Metric::ID() {
    return id_;
}
}