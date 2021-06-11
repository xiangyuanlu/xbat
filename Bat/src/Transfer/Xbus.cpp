#include <Transfer/Xbus.h>
#include <ConfigXbus.h>
#include <CRC.h>
#include <thread>
#include <spdlog/spdlog.h>
#include "spdlog/fmt/bin_to_hex.h"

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

    //init sensor


    //start work thread and recv thread
    thread trdMaster(&Xbus::recvLoop, this);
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

int Xbus::setReq(int addr, shared_ptr<Request> reqNew) {
    std::unique_lock<mutex> lk(mtxAllReqs);

    if (addr < 0 || addr >= 256) return 1;

    map<int, shared_ptr<Sensor>>::iterator iter = sensors_.find(addr);
    if (iter == sensors_.end()) {
        return -1;
    }
    iter->second->req = nullptr;
    iter->second->req = reqNew;
    return 0;
}

shared_ptr<Request> Xbus::getReq(int addr) {
    std::unique_lock<mutex> lk(mtxAllReqs);

    map<int, shared_ptr<Sensor>>::iterator iter = sensors_.find(addr);
    if (iter == sensors_.end()) {
        return nullptr;
    }

    return iter->second->req;
}


shared_ptr<Response> Xbus::Query(int addr, int cmd) {
    auto req = make_shared<Request>(addr, cmd);

    if (spdlog::default_logger()->level() <= spdlog::level::trace) {
        std::array<char, 256> hex;
        std::memcpy(hex.data(), req->frm, req->frmLen);
        SPDLOG_TRACE( "{0:n}", spdlog::to_hex(std::begin(hex), std::begin(hex) + req->frmLen));
    }

    serialPort->Write(req->frm, req->frmLen);
    setReq(addr, req);
    auto resp = req->Wait(300);
    return resp;
}

shared_ptr<Request> Xbus::QueryAsync(int addr, int cmd, int reg,
                                            int num) {
    std::unique_lock<mutex> lk(mtxReq);
    cndReq.wait_for(lk, 2000ms, [this]() { return reqRealtime == nullptr; });
    if (reqRealtime == nullptr) {
        auto req = make_shared<Request>(addr, cmd, reg, num);
        reqRealtime = req;
        return req;
    }
    return nullptr;
}


void Xbus::recvLoop() {
    char buffer[128];
    char frm[256];
    int frmLen = 0;
    while (true) {

        int length = serialPort->Read(buffer, 128);
        if (length <= 0) {
            if (frmLen >= 5) {
                auto crc = Xbat::Util::CRC::ComputeCRC((const uint8_t *)(frm), frmLen - 2);

                if ((frm[frmLen - 2] == (char)(crc & 0xff)) &&
                    (frm[frmLen - 1] == (char)((crc >> 8) & 0xff))) {
                    auto req = getReq(frm[0]);
                    if (req != nullptr) {
                        req->Ack(frm, frmLen);
                    }
                    auto req0 = getReq(0);
                    if (req0 != nullptr) {
                        req0->Ack(frm, frmLen);
                        setReq(0, nullptr);
                    }
                }
            }
            frmLen = 0;
            continue;
        }

        for (int i = 0; i < length; i++) {
            frm[frmLen++] = buffer[i];

            if (frmLen >= sizeof(frm)) {
                frmLen = 0;
            }

            if (frmLen >= 5) {
                if ((frmLen < 8) && ((frm[1] & 0x80) == 0)) {  // to small
                    continue;
                }
                auto crc = Xbat::Util::CRC::ComputeCRC((const uint8_t *)(frm), frmLen - 2);

                if ((frm[frmLen - 2] == (char)(crc & 0xff)) &&
                    (frm[frmLen - 1] == (char)((crc >> 8) & 0xff))) {
                    if (spdlog::default_logger()->level() <= spdlog::level::trace) {
                        std::array<char, 256> hex;

                        std::memcpy(hex.data(), frm, frmLen);

                        SPDLOG_TRACE("{0:n}", spdlog::to_hex(std::begin(hex), std::begin(hex) + frmLen));
                    }
                    auto req = getReq(frm[0]);
                    if (req != nullptr) {
                        req->Ack(frm, frmLen);
                    }
                    auto req0 = getReq(0);
                    if (req0 != nullptr) {
                        req0->Ack(frm, frmLen);
                        setReq(0, nullptr);
                    }
                    frmLen = 0;
                }
            }
        }
    }

}

void Xbus::workLoop() {
    while (true) {
        while (reqRealtime != nullptr) {
            if (spdlog::default_logger()->level() <= spdlog::level::trace) {
                std::array<char, 256> hex;
                std::memcpy(hex.data(), reqRealtime->frm, reqRealtime->frmLen);
                SPDLOG_TRACE("{0:n}",  spdlog::to_hex(std::begin(hex), std::begin(hex) + reqRealtime->frmLen));
            }

            int tWait = 200;
            if (reqRealtime->frm[1] == 0x43) {
                if (reqRealtime->frm[3] == 0x02) {  // read custom info
                    tWait = 3000;
                } else {
                    tWait = 200 + ((reqRealtime->frmLen) << 2);
                }
            }

            serialPort->Write(reqRealtime->frm, reqRealtime->frmLen);

            setReq(reqRealtime->Address(), reqRealtime);

            reqRealtime->Wait(tWait);
            reqRealtime = nullptr;
            cndReq.notify_all();
            std::this_thread::sleep_for(20ms);
        }

        unique_lock<mutex> lk(lstMtx);
        if (lstPeriod.empty() == false) {
            auto tran = lstPeriod.front();
            lstPeriod.pop_front();

            if (auto stran = tran.lock()) {
                stran->DO();
                lstPeriod.push_back(tran);
            }

            continue;
        }

        std::this_thread::sleep_for(5ms);
    }

}

shared_ptr<Sensor> Xbus::GetSensor(int addr) {
    map<int, shared_ptr<Sensor>>::iterator iter = sensors_.find(addr);
    if (iter == sensors_.end()) {
        return nullptr;
    }
    return iter->second;
}

}
}