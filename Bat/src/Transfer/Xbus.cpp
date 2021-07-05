#include <Transfer/Xbus.h>
#include <ConfigXbus.h>
#include <CRC.h>
#include <thread>
#include <spdlog/spdlog.h>
#include "spdlog/fmt/bin_to_hex.h"
#include <memory>
#include <ConfigGpio.h>

using namespace std;
using namespace Xbat::Config;
using namespace Xbat::Util;

const int  XBUS_ADDRESS_NONE = 0;
const int  XBUS_ADDRESSING = 1;
const int  XBUS_ADDRESSED_FAIL = 2;
const int  XBUS_ADDRESSED_OK = 3;

const int XBUS_FREE = 0;
const int XBUS_BUSY = 1;

const int GPIO_HIGH = 1;
const int GPIO_LOW = 0;


//        PORT_ADDRESSED_OK,
namespace Xbat {
namespace Transfer {

Xbus::Xbus(int index): portIndex_(index) {
    auto &config = ConfigXbus::GetInstance();
    auto sNum = config.GetSensorCount(index);
    rSensorNum_ = std::get<0>(sNum);
    iSensorNum_ = std::get<1>(sNum);
    vSensorNum_ = std::get<2>(sNum);
    protocol_ = config.GetProtocol(index);

    xbusStatus_ = XBUS_FREE;
    if (rSensorNum_ > 0 || iSensorNum_ > 0 || vSensorNum_ > 0) {
        autoAddressStatus_ = XBUS_ADDRESSED_OK;
    } else {
        autoAddressStatus_ = XBUS_ADDRESS_NONE;
    }

    //init serial
    string dev = config.GetDev(index);
    serialPort_ = make_shared<SerialPort>(dev);
    serialPort_->SetBaudRate(config.GetBaudrate(index));
    serialPort_->Open();// TODO open fail check

//    std::cout<<"portIndex_:"<<portIndex_<<" rSensorNum_:"<<rSensorNum_<<" iSensorNum_"<<iSensorNum_<<" vSensorNum_:"<<vSensorNum_<<std::endl;

    //内阻模块从1开始
    for (int i = 1; i <= rSensorNum_; i++) {
        sensors_[i] = make_shared<Sensor>(index, i);
    }

    for (int i = 1; i <= iSensorNum_; i++) {
        sensors_[i + 0x8000] = make_shared<Sensor>(index, i + 0x8000);
    }

    for (int i = 1; i <= vSensorNum_; i++) {
        sensors_[i + 0x9000] = make_shared<Sensor>(index, i + 0x9000);
    }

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
    js["port"] = portIndex_;
    js["r_count"] = rSensorNum_;
    js["i_count"] = iSensorNum_;
    js["v_count"] = vSensorNum_;
    js["status"] = autoAddressStatus_;
    return js;
}

int Xbus::ExcAutoAddress() {
    if (autoAddressStatus_ == XBUS_ADDRESSING) {
        return 1;
    }
    if (xbusStatus_ != XBUS_FREE) {
        return 2;
    }
    autoAddressStatus_ = XBUS_ADDRESSING;
    xbusStatus_ = XBUS_BUSY;
    return 0;
}

int Xbus::autoAddress() {
    SPDLOG_ERROR("AutoAddress start xbus{0}", portIndex_+1);
    //clean sensor
    rSensorNum_ = 0;
    iSensorNum_ = 0;
    vSensorNum_ = 0;
    sensors_.clear();
    {
        std::unique_lock<mutex> lk(mtxAllReqs_);
        reqs_.clear();
    }

    auto &config = ConfigGpio::GetInstance();
    string inGpio = "Xbus" + to_string(portIndex_+1) + "_IN";
    string outGpio = "Xbus" + to_string(portIndex_+1) + "_OUT";
    config.OUT(outGpio , GPIO_LOW);
    bool first = true;
    while (true) {
        if (config.IN(inGpio) == GPIO_LOW) {
            autoAddressStatus_ = XBUS_ADDRESSED_OK;
            int iCnt = 3;
            while (iCnt > 0)
            {
                iCnt--;
                if (config.IN(inGpio) == GPIO_HIGH) {
                    break;
                }
                std::this_thread::sleep_for(1000ms);
            }
            SPDLOG_ERROR("gpio in is low, auto address finish");
            break;
        }

        shared_ptr<Request> req = Query(0, 0x30, rSensorNum_, iSensorNum_ + 0x8000);//XBUS_AddrAutoSetting
        if (first && protocol_ >= 2) {
            std::this_thread::sleep_for(200ms);
            config.OUT(outGpio , GPIO_HIGH);
            first = false;
            SPDLOG_ERROR("WriteGpio GPIO_HIGH end.");
        }

        shared_ptr<Response> resp = req->Wait(300);
        if (resp == nullptr && !resp->OK()) {
            autoAddressStatus_ = XBUS_ADDRESSED_FAIL;
            SPDLOG_ERROR("AutoAddressing recv data error. send data:{0}", req->Dump().c_str());
            if (resp) SPDLOG_ERROR("recv data {0}", resp->Dump().c_str());
            if (first) {
                config.OUT(outGpio, GPIO_HIGH);
                SPDLOG_ERROR("WriteGpio GPIO_HIGH end.");
            }
            break;
        }

        if (first && protocol_ < 2) {
            config.OUT(outGpio, GPIO_HIGH);
            first = false;
            SPDLOG_ERROR("WriteGpio GPIO_HIGH end.");
        }

        int sensorAddr = resp->GetAddr();
        SPDLOG_INFO("sensorAddr {0}", sensorAddr);
        if (rSensorNum_ + 1 == sensorAddr) {
            rSensorNum_++;
        } else if (iSensorNum_ + 0x8001 == sensorAddr) {
            iSensorNum_++;
        } else if (iSensorNum_ + 0x8005 == sensorAddr) {
            //this is V sensor,mannul set address
            this_thread::sleep_for(std::chrono::milliseconds(2000));
            req = Query(0, 0x35, sensorAddr, vSensorNum_ + 0x9001);
            resp = req->Wait(300);
            if (resp == nullptr && !resp->OK()) {
                SPDLOG_ERROR("AutoAddressing recv data error. send data:{0}", req->Dump().c_str());
                if (resp) SPDLOG_ERROR("recv data {0}", resp->Dump().c_str());
                autoAddressStatus_ = XBUS_ADDRESSED_FAIL;
                break;
            }
            vSensorNum_++;
        } else {
            SPDLOG_ERROR("AutoAddressing data error.send data:{0} recv data:{1}.",
                    req->Dump().c_str(), resp->Dump().c_str());
            autoAddressStatus_ = XBUS_ADDRESSED_FAIL;
            break;
        }
    }

    if (autoAddressStatus_ == XBUS_ADDRESSED_OK && (rSensorNum_ > 0 || iSensorNum_ > 0 || vSensorNum_ > 0)) {
        ClearAlarm();//编址完成后清除所有模块告警灯
    }
    xbusStatus_ = XBUS_FREE;
    auto &xbusConfig = ConfigXbus::GetInstance();
    xbusConfig.SetSeneorCount(portIndex_, rSensorNum_, iSensorNum_, vSensorNum_);
    return 0;
}

int Xbus::setReq(int addr, shared_ptr<Request> reqNew) {
    std::unique_lock<mutex> lk(mtxAllReqs_);
    reqs_[addr] = nullptr;
    reqs_[addr] = reqNew;
    return 0;
}

shared_ptr<Request> Xbus::getReq(int addr) {
    std::unique_lock<mutex> lk(mtxAllReqs_);

    map<int, shared_ptr<Request>>::iterator iter = reqs_.find(addr);
    if (iter == reqs_.end()) {
        return nullptr;
    }

    return reqs_[addr];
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

shared_ptr<Request>  Xbus::Query(int addr, int cmd, int rAddr, int iAddr) {
    auto req = make_shared<Request>(addr, cmd, rAddr, iAddr);
    if (spdlog::default_logger()->level() <= spdlog::level::trace) {
        std::array<char, 256> hex;
        std::memcpy(hex.data(), req->frm_, req->frmLen_);
        SPDLOG_TRACE( "{0:n}", spdlog::to_hex(std::begin(hex), std::begin(hex) + req->frmLen_));
    }

    serialPort_->Write(req->frm_, req->frmLen_);
    setReq(addr, req);
    return req;
}

shared_ptr<Request> Xbus::QueryAsync(int addr, int cmd) {
    std::unique_lock<mutex> lk(mtxReq_);
    cndReq_.wait_for(lk, 2000ms, [this]() { return reqRealtime_ == nullptr; });
    if (reqRealtime_ == nullptr) {
        auto req = make_shared<Request>(addr, cmd);
        reqRealtime_ = req;
        return req;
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
                auto crc1 = Xbat::Util::CRC::ComputeCRC((const uint8_t *)(frm), frmLen - 2);
                auto crc2 = Xbat::Util::CRC::CheckCRC((unsigned char *)(frm), frmLen - 2);
                if ((frm[frmLen - 2] == (char)(crc1 & 0xff) && frm[frmLen - 1] == (char)((crc1 >> 8) & 0xff))
                    || (frm[frmLen - 2] == (char)(crc2 & 0xff) && frm[frmLen - 1] == (char)((crc2 >> 8) & 0xff))) {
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
                auto crc1 = Xbat::Util::CRC::ComputeCRC((const uint8_t *)(frm), frmLen - 2);
                auto crc2 = Xbat::Util::CRC::CheckCRC((unsigned char *)(frm), frmLen - 2);
                if ((frm[frmLen - 2] == (char)(crc1 & 0xff) && frm[frmLen - 1] == (char)((crc1 >> 8) & 0xff))
                || (frm[frmLen - 2] == (char)(crc2 & 0xff) && frm[frmLen - 1] == (char)((crc2 >> 8) & 0xff))) {
                    if (spdlog::default_logger()->level() <= spdlog::level::trace) {
                        std::array<char, 256> hex;
                        std::memcpy(hex.data(), frm, frmLen);
                        SPDLOG_TRACE("Recv data {0:n}", spdlog::to_hex(std::begin(hex), std::begin(hex) + frmLen));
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
                } else {
                    if (spdlog::default_logger()->level() <= spdlog::level::warn) {
                        std::array<char, 256> hex;
                        std::memcpy(hex.data(), frm, frmLen);
                        SPDLOG_WARN("Recv data {0:n}", spdlog::to_hex(std::begin(hex), std::begin(hex) + frmLen));
                    }
                }
            }
        }
    }

}

//循环发送数据：先执行异步任务，然后循环本端口的传感器，然后执行其他需要循环的任务（当前没有）
void Xbus::workLoop() {
    while (true) {
        if (autoAddressStatus_ == 1) {
            autoAddress();
        }
        while (reqRealtime_ != nullptr) {
            if (autoAddressStatus_ == 1) {
                break;
            }
            if (spdlog::default_logger()->level() <= spdlog::level::trace) {
                std::array<char, 256> hex;
                std::memcpy(hex.data(), reqRealtime_->frm_, reqRealtime_->frmLen_);
                SPDLOG_TRACE("Send data {0:n}",  spdlog::to_hex(std::begin(hex), std::begin(hex) + reqRealtime_->frmLen_));
            }

            int tWait = 200;//TODO 根据不同命令等待不同时间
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

        for (auto sensor : sensors_) {
            if (reqRealtime_ != nullptr || autoAddressStatus_ == 1) {
                break;
            }
            sensor.second->DO();
        }

        std::this_thread::sleep_for(10ms);
    }

}


int Xbus::GetPort() {
//    std::cout<<"GetIndex"<<std::endl;
    return portIndex_;
}


int Xbus::GetProtocol() {
    return protocol_;
}

int Xbus::GetBandrate() {
    auto &config = ConfigXbus::GetInstance();
    return config.GetBaudrate(portIndex_);
}

int Xbus::GetStatus() {
    return xbusStatus_;
}

shared_ptr<Sensor> Xbus::GetSensor(int addr) {
    map<int, shared_ptr<Sensor>>::iterator iter = sensors_.find(addr);
    if (iter != sensors_.end()) {
        return iter->second;
    }
    return nullptr;
}

tuple<int, int, int> Xbus::GetSensorNum() {
    return {rSensorNum_, iSensorNum_, vSensorNum_};
}

void Xbus::ClearAlarm() {

}

int Xbus::SetConfig(int protocol, int bandrate) {
    return 0;
}

}
}