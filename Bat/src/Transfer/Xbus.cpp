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

Xbus::Xbus(int index): portIndex_(index) {
    auto &config = ConfigXbus::GetInstance();
    auto sNum = config.GetSensorCount(index);
    rSensorNum_ = std::get<0>(sNum);
    iSensorNum_ = std::get<1>(sNum);
    vSensorNum_ = std::get<2>(sNum);
    protocol_ = config.GetProtocol(index);


    //init serial
    string dev = config.GetDev(index);
    serialPort_ = make_shared<SerialPort>(dev);
    serialPort_->SetBaudRate(config.GetBaudrate(index));
    serialPort_->Open();// TODO open fail check

//    std::cout<<"portIndex_:"<<portIndex_<<" rSensorNum_:"<<rSensorNum_<<" iSensorNum_"<<iSensorNum_<<" vSensorNum_:"<<vSensorNum_<<std::endl;


    //start work thread and recv thread
    thread trdMaster(&Xbus::recvLoop, this);
    vcTrdHandle_.push_back(trdMaster.native_handle());
    trdMaster.detach();

    thread trdWork(&Xbus::workLoop, this);
    vcTrdHandle_.push_back(trdWork.native_handle());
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
    std::unique_lock<mutex> lk(mtxAllReqs_);

    if (addr < 0 || addr >= 256) return 1;

    map<int, shared_ptr<Request>>::iterator iter = reqs.find(addr);
    if (iter == reqs.end()) {
        return -1;
    }
    reqs[addr] = nullptr;
    reqs[addr] = reqNew;
    return 0;
}

shared_ptr<Request> Xbus::getReq(int addr) {
    std::unique_lock<mutex> lk(mtxAllReqs_);

    map<int, shared_ptr<Request>>::iterator iter = reqs.find(addr);
    if (iter == reqs.end()) {
        return nullptr;
    }

    return reqs[addr];
}


shared_ptr<Response> Xbus::Query(int addr, int cmd) {
    auto req = make_shared<Request>(addr, cmd);

    if (spdlog::default_logger()->level() <= spdlog::level::trace) {
        std::array<char, 256> hex;
        std::memcpy(hex.data(), req->frm_, req->frmLen_);
        SPDLOG_TRACE( "{0:n}", spdlog::to_hex(std::begin(hex), std::begin(hex) + req->frmLen_));
    }

    serialPort_->Write(req->frm_, req->frmLen_);
    setReq(addr, req);
    auto resp = req->Wait(300);
    return resp;
}

shared_ptr<Request> Xbus::QueryAsync(int addr, int cmd, int reg,
                                            int num) {
    std::unique_lock<mutex> lk(mtxReq_);
    cndReq_.wait_for(lk, 2000ms, [this]() { return reqRealtime_ == nullptr; });
    if (reqRealtime_ == nullptr) {
//        auto req = make_shared<Request>(addr, cmd, reg, num);
//        reqRealtime_ = req;
//        return req;
        return nullptr;

    }
    return nullptr;
}


void Xbus::recvLoop() {
    char buffer[128];
    char frm[256];
    int frmLen = 0;
    while (true) {

        int length = serialPort_->Read(buffer, 128);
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
        while (reqRealtime_ != nullptr) {
            if (spdlog::default_logger()->level() <= spdlog::level::trace) {
                std::array<char, 256> hex;
                std::memcpy(hex.data(), reqRealtime_->frm_, reqRealtime_->frmLen_);
                SPDLOG_TRACE("{0:n}",  spdlog::to_hex(std::begin(hex), std::begin(hex) + reqRealtime_->frmLen_));
            }

            int tWait = 200;
            if (reqRealtime_->frm_[1] == 0x43) {
                if (reqRealtime_->frm_[3] == 0x02) {  // read custom info
                    tWait = 3000;
                } else {
                    tWait = 200 + ((reqRealtime_->frmLen_) << 2);
                }
            }

            serialPort_->Write(reqRealtime_->frm_, reqRealtime_->frmLen_);

            setReq(reqRealtime_->Address(), reqRealtime_);

            reqRealtime_->Wait(tWait);
            reqRealtime_ = nullptr;
            cndReq_.notify_all();
            std::this_thread::sleep_for(20ms);
        }

        unique_lock<mutex> lk(lstMtx_);
        if (lstPeriod_.empty() == false) {
            auto tran = lstPeriod_.front();
            lstPeriod_.pop_front();

            if (auto stran = tran.lock()) {
                stran->DO(portIndex_);
                lstPeriod_.push_back(tran);
            }

            continue;
        }

        std::this_thread::sleep_for(10ms);
    }

}


int Xbus::GetIndex() {
//    std::cout<<"GetIndex"<<std::endl;
    return portIndex_;
}

void Xbus::AddPeriod(weak_ptr<Transaction> trans) {
//    std::cout<<"AddPeriod 1"<<std::endl;
    unique_lock<mutex> lk(lstMtx_);
    lstPeriod_.push_back(trans);
//    std::cout<<"AddPeriod 2"<<std::endl;

}

int Xbus::GetProtocol() {
    return protocol_;
}

}
}