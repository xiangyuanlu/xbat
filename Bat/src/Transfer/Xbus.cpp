#include <Transfer/Xbus.h>
#include <ConfigXbus.h>
#include <thread>

using namespace std;
using namespace Xbat::Config;
using namespace Xbat::Util;

namespace Xbat {
namespace Transfer {

Xbus::Xbus(int index) {
    auto &config = ConfigXbus::GetInstance();
    auto sNum = config.GetSensorCount(index);
    m_rsNum = std::get<0>(sNum);
    m_isNum = std::get<1>(sNum);
    m_vsNum = std::get<2>(sNum);

    //init serial
    string dev = config.GetDev(index);
    serialPort = make_shared<SerialPort>(dev);
    serialPort->SetBaudRate(config.GetBaudrate(index));
    serialPort->Open();// TODO open fail check

    //start work thread and recv thread
    thread trdMaster(&Xbus::recvLoop, this, 0);
    vcTrdHandle.push_back(trdMaster.native_handle());
    trdMaster.detach();

    thread trdWork(&Xbus::workLoop, this);
    vcTrdHandle.push_back(trdWork.native_handle());
    trdWork.detach();
}

Xbus::~Xbus() {

}

json Xbus::GetInfo() {
    json js;
    js["r_num"] = 10;
    js["i_num"] = 10;
    js["v_num"] = 10;
    return js;
}

int Xbus::AutoAddress() {
    return 0;
}

void Xbus::recvLoop() {

}

void Xbus::workLoop() {

}

}
}