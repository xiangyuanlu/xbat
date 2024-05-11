#include <Gpio.h>

#include <fstream>
#include <iostream>
#include <string.h>
#include <unistd.h>   // write(), read(), close()

using namespace std;
namespace Xbat {
namespace Util {

Gpio::Gpio(const string &name, const string &dir, int port) {
    string value_path = "/sys/class/gpio/gpio" + std::to_string(port) + "/value";
    if (0 != access(value_path.c_str(), F_OK)){
        ofstream exp("/sys/class/gpio/export");
        if (exp.is_open() == false) {
            return;
        }
        exp << std::to_string(port) << std::endl;
    }
    ofstream direct("/sys/class/gpio/gpio" + std::to_string(port) + "/direction");
    if (direct.is_open() == false) {
        return;
    }
    direct << dir << std::endl;
    fValue = make_shared<fstream>(
            "/sys/class/gpio/gpio" + std::to_string(port) + "/value",
            ios::in | ios::out);
}

int Gpio::IN() {
    std::unique_lock<mutex> lk(mtx);
    if (fValue == nullptr) {
        return -1;
    }
    if (fValue->is_open() == false) return -2;
    fValue->seekp(0);

    char buffer[2];
    fValue->read(buffer, 2);

    return buffer[0] - '0';
}

int Gpio::OUT(int value) {
    std::unique_lock<mutex> lk(mtx);
    if (fValue == nullptr) return -1;
    if (fValue->is_open() == false) return -2;

    fValue->seekp(0);
    if (value == 0) {
        fValue->write("0", 2);
    } else {
        fValue->write("1", 2);
    }
    fValue->flush();
    return 0;
}

}
}
