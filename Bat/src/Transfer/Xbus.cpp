#include <AlarmManager.h>
#include <CRC.h>
#include <ConfigGpio.h>
#include <ConfigXbus.h>
#include <Transfer/Xbus.h>
#include <spdlog/spdlog.h>
#include <stdlib.h>
#include <ConfigFliter.h>

#include <memory>
#include <thread>
#include <chrono>

#include "spdlog/fmt/bin_to_hex.h"
#include <unistd.h>

using namespace std;
using namespace Xbat::Config;
using namespace Xbat::Util;

const int GPIO_HIGH = 1;
const int GPIO_LOW = 0;
namespace {
constexpr int DEFAULT_XBUS_QUERY_TIMEOUT = 1000;
int xbus_query_timeout = DEFAULT_XBUS_QUERY_TIMEOUT;

void ReloadXbusQueryTimeout() {
  xbus_query_timeout = ConfigXbus::GetInstance().GetXbusQueryTimeout();
}

int XbusQueryTimeout() {
  return xbus_query_timeout;
}
}

namespace Xbat {
namespace Transfer {

Xbus::Xbus(int index) : portIndex_(index) {
  SPDLOG_DEBUG("XBUS Init port:{0}", portIndex_);

  auto &config = ConfigXbus::GetInstance();
  auto sNum = config.GetSensorCount(index);
  rSensorNum_ = std::get<0>(sNum);
  iSensorNum_ = std::get<1>(sNum);
  vSensorNum_ = std::get<2>(sNum);
  protocol_ = (SensorVersion)config.GetProtocol(index);

  xbusStatus_ = XBUS_FREE;
  if (rSensorNum_ > 0 || iSensorNum_ > 0 || vSensorNum_ > 0) {
    autoAddrStatus_ = ADDRESSED_OK;
  } else {
    autoAddrStatus_ = ADDRESS_NONE;
  }

  // init serial
  string dev = config.GetDev(index);
  serialPort_ = make_shared<SerialPort>(dev);
  baudrate_ = config.GetBaudrate(index);
  serialPort_->SetBaudRate(baudrate_);
  if (serialPort_->Open() < 0) {
    SPDLOG_ERROR("XBUS{0} name:{1} open serial fail.", portIndex_ + 1, dev);
  }

  //内阻模块从1开始，地址0的为发布广播指令使用
  for (int i = 0; i <= rSensorNum_; i++) {
    sensors_[i] = make_shared<Sensor>(index, i);
  }

  for (int i = 1; i <= iSensorNum_; i++) {
    sensors_[i + 0x8000] = make_shared<Sensor>(index, i + 0x8000);
  }

  for (int i = 1; i <= vSensorNum_; i++) {
    sensors_[i + 0x9000] = make_shared<Sensor>(index, i + 0x9000);
  }

  auto &fliter_config = ConfigFliter::GetInstance();
  auto[min, max, std_v,fac_v, legal] = fliter_config.GetFliter(portIndex_);
  r_fliter.min = min;
  r_fliter.max = max;
  r_fliter.std_v = std_v;
  r_fliter.fac_v = fac_v;
  r_fliter.legal = legal;
  SPDLOG_INFO("Xbus Init r_fliter port:{0} min:{1} max:{2} std_v:{3} fac_v:{4} legal:{5}", portIndex_, min, max, std_v, fac_v, legal);

  // start work thread and recv thread
  thread trdMaster(&Xbus::recvLoop, this);
  vcTrdHandle_.push_back(trdMaster.native_handle());
  trdMaster.detach();

  thread trdWork(&Xbus::workLoop, this);
  vcTrdHandle_.push_back(trdWork.native_handle());
  trdWork.detach();
}

Xbus::~Xbus() {}

json Xbus::GetInfo() {
  json js;
  js["port"] = portIndex_;
  js["r_count"] = rSensorNum_;
  js["i_count"] = iSensorNum_;
  js["v_count"] = vSensorNum_;
  js["status"] = autoAddrStatus_;
  return js;
}

int Xbus::ExcAutoAddress() {
  if (xbusStatus_ != XBUS_FREE) {
    SPDLOG_INFO("XBUS{0} ExcAutoAddress xbusStatus_ != XBUS_FREE", portIndex_ + 1);
    return 1;
  }
  xbusStatus_ = XBUS_ADDR;
  return 0;
}

int Xbus::autoAddress() {
  SPDLOG_ERROR("XBUS{0} AutoAddress start protocol_:{1}", portIndex_ + 1, protocol_);
  autoAddrStatus_ = ADDRESSING;

    // clean sensor
    rSensorNum_ = 0;
    iSensorNum_ = 0;
    vSensorNum_ = 0;
    {
        std::unique_lock<mutex> lks(mtxAllSensor_);
        sensors_.clear();
        std::unique_lock<mutex> lk(mtxAllReqs_);
        reqs_.clear();
    }

    auto b_sensor = make_unique <Sensor>(portIndex_, 0);
    b_sensor->SetAlarmSync(0xB0,false);  //编址前清除所有模块告警灯，编址失败后可以检查编到哪个模块，广播关灯，不需要回包
    this_thread::sleep_for(1000ms);
    if (protocol_ >= V_3_1) {
        auto &config = ConfigXbus::GetInstance();
        int curBaudrate = config.GetBaudrate(portIndex_);

        //通过循环广播波特率
        int baudrateArr[4] = {1200, 2400, 4800, 9600};

        for (int j = 0; j < 4; j++) {
            serialPort_->SetBaudRate(baudrateArr[j]);
            this_thread::sleep_for(50ms);
            b_sensor->SetSleepStatusSync(SENSOR_AWAKEN);
            std::this_thread::sleep_for(1000ms);
            b_sensor->SetSleepStatusSync(SENSOR_AWAKEN);
            std::this_thread::sleep_for(1000ms);
        }
        this_thread::sleep_for(5000ms);
        //关键参数,设置两次
        for (int j = 0; j < 4; j++) {
            this_thread::sleep_for(50ms);
            serialPort_->SetBaudRate(baudrateArr[j]);
            b_sensor->SetBaudrate(curBaudrate);
            this_thread::sleep_for(250ms);
            b_sensor->SetBaudrate(curBaudrate);
            this_thread::sleep_for(200ms);
        }
        serialPort_->SetBaudRate(curBaudrate);
    }

  auto &config = ConfigGpio::GetInstance();
  string inGpio = "Xbus" + to_string(portIndex_ + 1) + "_IN";
  string outGpio = "Xbus" + to_string(portIndex_ + 1) + "_OUT";
  int rc = config.OUT(outGpio, GPIO_LOW);
  if (rc != 0) SPDLOG_ERROR("XBUS{0} AutoAddress write gpio rc:{1}", portIndex_ + 1, rc);
  bool first = true;
  while (true) {
    if (config.IN(inGpio) == GPIO_LOW) {
      autoAddrStatus_ = ADDRESSED_OK;
      int iCnt = 3;
      while (iCnt > 0) {
        iCnt--;
        if (config.IN(inGpio) == GPIO_HIGH) {
          break;
        }
        std::this_thread::sleep_for(1000ms);
      }
      SPDLOG_ERROR("XBUS{0} gpio in is low, auto address finish", portIndex_ + 1);
      break;
    }

    shared_ptr<Request> req = Query(0, 0x30, rSensorNum_, iSensorNum_ + 0x8000);  // XBUS_AddrAutoSetting
    if (first && protocol_ >= V_2_2) {
      std::this_thread::sleep_for(250ms);
      config.OUT(outGpio, GPIO_HIGH);
      first = false;
      SPDLOG_ERROR("XBUS{0} WriteGpio GPIO_HIGH end.", portIndex_ + 1);
    }

    shared_ptr<Response> resp = req->Wait(3000);
    if (resp == nullptr || !(resp->OK())) {
      autoAddrStatus_ = ADDRESSED_FAIL;
      SPDLOG_ERROR("XBUS{0} AutoAddressing recv data error. send data:{1}", portIndex_ + 1, req->Dump().c_str());
      if (resp) SPDLOG_ERROR("XBUS{0} recv data {1}", portIndex_ + 1, resp->Dump().c_str());
      if (first) {
        config.OUT(outGpio, GPIO_HIGH);
        SPDLOG_ERROR("XBUS{0} WriteGpio GPIO_HIGH end.", portIndex_ + 1);
      }
      break;
    }

    if (first && protocol_ < V_2_2) {
      config.OUT(outGpio, GPIO_HIGH);
      first = false;
      SPDLOG_ERROR("XBUS{0} WriteGpio GPIO_HIGH end.", portIndex_ + 1);
    }

    int sensorAddr = resp->GetAddr();
    SPDLOG_INFO("XBUS{0} sensorAddr {1}", portIndex_ + 1, sensorAddr);
    if (rSensorNum_ + 1 == sensorAddr) {
      rSensorNum_++;
    } else if (iSensorNum_ + 0x8001 == sensorAddr) {
      iSensorNum_++;
    } else if (iSensorNum_ + 0x8005 == sensorAddr) {
      // this is V sensor,mannul set address
      this_thread::sleep_for(std::chrono::milliseconds(2000));
      req = Query(sensorAddr, 0x35, 0, vSensorNum_ + 0x9001);
      resp = req->Wait(XbusQueryTimeout());
      if (resp == nullptr || !resp->OK()) {
        SPDLOG_ERROR("XBUS{0} AutoAddressing recv data error. send data:{1}", portIndex_ + 1, req->Dump().c_str());
        if (resp) SPDLOG_ERROR("XBUS{0} recv data {1}", portIndex_ + 1, resp->Dump().c_str());
        autoAddrStatus_ = ADDRESSED_FAIL;
        break;
      }
      vSensorNum_++;
    } else {
      SPDLOG_ERROR("XBUS{0} AutoAddressing data error.send data:{1} recv data:{2}.", portIndex_ + 1,
                   req->Dump().c_str(), resp->Dump().c_str());
      autoAddrStatus_ = ADDRESSED_FAIL;
      break;
    }
  }

  //内阻模块从1开始，地址0的为发布广播指令使用
  for (int i = 0; i <= rSensorNum_; i++) {
    sensors_[i] = make_shared<Sensor>(portIndex_, i);
  }

  for (int i = 1; i <= iSensorNum_; i++) {
    sensors_[i + 0x8000] = make_shared<Sensor>(portIndex_, i + 0x8000);
  }

  for (int i = 1; i <= vSensorNum_; i++) {
    sensors_[i + 0x9000] = make_shared<Sensor>(portIndex_, i + 0x9000);
  }

  if (autoAddrStatus_ == ADDRESSED_OK && (rSensorNum_ > 0 || iSensorNum_ > 0 || vSensorNum_ > 0)) {
    sensors_[0]->SetAlarm(0xB0, false);  //编址完成后清除所有模块告警灯
  }
  //如果编址后没有识别到任何模块,则编址失败.
  if(0 == rSensorNum_ && 0 == iSensorNum_ && 0 == vSensorNum_){
    autoAddrStatus_ = ADDRESSED_FAIL;
  }
  auto &xbusConfig = ConfigXbus::GetInstance();
  xbusConfig.SetSeneorCount(portIndex_, rSensorNum_, iSensorNum_, vSensorNum_);
  xbusConfig.FileChange();
  xbusConfig.Save();
  SPDLOG_TRACE("XBUS{0} AutoAddress end, rNum:{1} iNum:{2} vNum:{3}", portIndex_ + 1, rSensorNum_, iSensorNum_, vSensorNum_);
  return 0;
}

int Xbus::setBaudrate() {
  auto &config = ConfigXbus::GetInstance();
  int curBaudrate = config.GetBaudrate(portIndex_);
  //通过循环波特率，设置1200，不知道模块的波特率
  int baudrateArr[4] = {1200, 2400, 4800, 9600};
  setBaudrateRec_ = "";
  for (auto item : sensors_) {
    if (setBaudrateAddr_ != 0 && item.first != setBaudrateAddr_) {
      continue;
    }
    if (item.first == 0) continue;
    int rc = item.second->SetBaudrate(baudrate_);
    if (rc != 0) {  //发送失败，判断为本地波特率与模块不符合，循环修改本地波特率，以不同波特率将信息发送出去
      for (int j = 0; j < 4; j++) {
        serialPort_->SetBaudRate(baudrateArr[j]);
        this_thread::sleep_for(20ms);
        rc = item.second->SetBaudrate(baudrate_);
        if (rc == 0) break;
      }
      if (rc != 0) {
        SPDLOG_ERROR("XBUS{0} setBaudrate error. addr:{1} baudrate:{2} .", portIndex_ + 1, item.first, baudrate_);
      }
      serialPort_->SetBaudRate(curBaudrate);  //发送完之后，重新将波特率修改回来
      this_thread::sleep_for(20ms);
    }
    if (rc != 0) {
      if (setBaudrateRec_ != "") setBaudrateRec_ += ",";
      if (item.first < 0x8000) {
        setBaudrateRec_ += "r_" + to_string(item.first);
      } else if (item.first < 0x9000) {
        setBaudrateRec_ += "i_" + to_string(item.first - 0x8000);
      } else {
        setBaudrateRec_ += "v_" + to_string(item.first - 0x9000);
      }
    }
  }
  serialPort_->SetBaudRate(baudrate_);
  config.SetBaudrate(portIndex_, baudrate_);
  config.FileChange();
  config.Save();
  return true;
}

int Xbus::setReq(int addr, shared_ptr<Request> reqNew) {
  // if(0 == (addr & 0xFFFF00)){
  //   return -1;
  // }
  //broadcast, alarm, aweak, no need rsp
  if(0xB0 == addr || 0xB6 == addr) {
    return -1;
  }
  std::unique_lock<mutex> lk(mtxAllReqs_);
  reqs_[addr] = nullptr;
  reqs_[addr] = reqNew;
  // SPDLOG_TRACE("int set req addr:{0}", addr);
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
    SPDLOG_TRACE("XBUS{0} Send data:{1} cmd:{2}", portIndex_ + 1, req->Dump().c_str(), cmd);
  }else if(spdlog::default_logger()->level() == spdlog::level::debug) {
    SPDLOG_DEBUG("XBUS{0} Send data:{1} cmd:{2}", portIndex_ + 1, req->Dump().c_str(), cmd);
  }

  serialPort_->Write(req->frm_, req->frmLen_);
  // SPDLOG_TRACE("------> saveReq add:{0}", req->Address());
  setReq(req->Address(), req);
//    SetRecData((unsigned char*)req->frm_, req->frmLen_);
  shared_ptr<Response> resp = nullptr;
  if (cmd == 0x11) {
    resp = req->Wait(5000);  //采集内阻时，等待时间较长
  } else {
    resp = req->Wait(XbusQueryTimeout());
  }
  return resp;
}

shared_ptr<Response> Xbus::Query(int addr, int cmd, int baudrate) {
  auto req = make_shared<Request>(addr, cmd, baudrate);
  if (spdlog::default_logger()->level() <= spdlog::level::trace) {
    SPDLOG_TRACE("XBUS{0} Send data:{1}", portIndex_ + 1, req->Dump().c_str());
  }else if(spdlog::default_logger()->level() == spdlog::level::debug) {
    SPDLOG_DEBUG("XBUS{0} Send data:{1}", portIndex_ + 1, req->Dump().c_str());
  }

  serialPort_->Write(req->frm_, req->frmLen_);
  // SPDLOG_TRACE("------> saveReq add:{0}", req->Address());
  setReq(req->Address(), req);
//    SetRecData((unsigned char*)req->frm_, req->frmLen_);
  auto resp = req->Wait(XbusQueryTimeout());
  return resp;
}

shared_ptr<Request> Xbus::Query(int addr, int cmd, int rAddr, int iAddr) {
  auto req = make_shared<Request>(addr, cmd, rAddr, iAddr);
  if (spdlog::default_logger()->level() <= spdlog::level::trace) {
    SPDLOG_TRACE("XBUS{0} Send data:{1}", portIndex_ + 1, req->Dump().c_str());
  }
  // else if(spdlog::default_logger()->level() == spdlog::level::debug){
  //   SPDLOG_DEBUG("XBUS{0} Send data:{1}", portIndex_ + 1, req->Dump().c_str());
  // }

  serialPort_->Write(req->frm_, req->frmLen_);
  if (cmd == 0x35) {
    addr = rAddr > iAddr ? rAddr : iAddr;
  }
  setReq(req->Address(), req);
  // SPDLOG_TRACE("------> saveReq add:{0}", req->Address());
//    SetRecData((unsigned char*)req->frm_, req->frmLen_);
  return req;
}

shared_ptr<Request> Xbus::QueryAsync(int addr, int cmd) {
  std::unique_lock<mutex> lk(mtxReq_);
  cndReq_.wait_for(lk, 5000ms, [this]() { return reqRealtime_ == nullptr; });
  if (reqRealtime_ == nullptr) {
    auto req = make_shared<Request>(addr, cmd);
    reqRealtime_ = req;
    return req;
  }
  return nullptr;
}

shared_ptr<Request> Xbus::QueryAsync(int addr, int cmd, int baudrate) {
  std::unique_lock<mutex> lk(mtxReq_);
  cndReq_.wait_for(lk, 5000ms, [this]() { return reqRealtime_ == nullptr; });
  if (reqRealtime_ == nullptr) {
    auto req = make_shared<Request>(addr, cmd, baudrate);
    reqRealtime_ = req;
    return req;
  }
  return nullptr;
}

shared_ptr<Request> Xbus::QueryAsync(int addr, int cmd, float range) {
  std::unique_lock<mutex> lk(mtxReq_);
  cndReq_.wait_for(lk, 5000ms, [this]() { return reqRealtime_ == nullptr; });
  if (reqRealtime_ == nullptr) {
    auto req = make_shared<Request>(addr, cmd, range);
    reqRealtime_ = req;
    return req;
  }
  return nullptr;
}

shared_ptr<Request> Xbus::QueryAsync(int addr, int cmd, int rAddr, int iAddr) {
  std::unique_lock<mutex> lk(mtxReq_);
  cndReq_.wait_for(lk, 5000ms, [this]() { return reqRealtime_ == nullptr; });
  if (reqRealtime_ == nullptr) {
    auto req = make_shared<Request>(addr, cmd, rAddr, iAddr);
    reqRealtime_ = req;
    return req;
  }
  return nullptr;
}

shared_ptr<Request> Xbus::QueryAsync(int addr, int cmd, char *buf, int len) {
  std::unique_lock<mutex> lk(mtxReq_);
  cndReq_.wait_for(lk, 5000ms, [this]() { return reqRealtime_ == nullptr; });
  if (reqRealtime_ == nullptr) {
    auto req = make_shared<Request>(addr, cmd, buf, len);
    reqRealtime_ = req;
    return req;
  }
  return nullptr;
}

shared_ptr<Request> Xbus::QueryAsync(int addr, int cmd, int caliPoint, float factor) {
  std::unique_lock<mutex> lk(mtxReq_);
  cndReq_.wait_for(lk, 5000ms, [this]() { return reqRealtime_ == nullptr; });
  if (reqRealtime_ == nullptr) {
    auto req = make_shared<Request>(addr, cmd, caliPoint, factor);
    reqRealtime_ = req;
    return req;
  }
  return nullptr;
}

// void Xbus::recvLoop() {
//   char buffer[128];
//   char frm[256];
//   int frmLen = 0;
//   int length = 0;

//   auto f_trace_pkg = [&](){
//     std::array<char, 256> rh;
//     rh.fill(0);
//     std::memcpy(rh.data(), frm, frmLen);
//     if(spdlog::default_logger()->level() <= spdlog::level::trace){
//         SPDLOG_TRACE("XBUS{0} port rec frmlen:{1} frm:{2:n}", portIndex_ + 1,frmLen,
//                     spdlog::to_hex(std::begin(rh), std::begin(rh) + frmLen));
//     }else if (spdlog::default_logger()->level() == spdlog::level::debug){
//         SPDLOG_DEBUG("XBUS{0} port rec frmlen:{1} frm:{2:n}", portIndex_ + 1,frmLen,
//                     spdlog::to_hex(std::begin(rh), std::begin(rh) + frmLen));
//     }
//   };

//   auto f_trace_buffer = [&](){
//     // if(length > 0){
//     //   std::array<char, 256> rh;
//     //   rh.fill(0);
//     //   std::memcpy(rh.data(), buffer, length);

//     //   std::array<char, 256> rhf;
//     //   rhf.fill(0);
//     //   std::memcpy(rhf.data(), frm, frmLen);
//     //   if(spdlog::default_logger()->level() <= spdlog::level::trace){
//     //       SPDLOG_TRACE("XBUS{0} port rec bufer length:{1}  bufer:{2:n}", portIndex_ + 1,length,
//     //                   spdlog::to_hex(std::begin(rh), std::begin(rh) + length));
//     //       SPDLOG_TRACE("XBUS{0} port rec frame frmLen:{1}  frmme:{2:n}", portIndex_ + 1,frmLen,
//     //                   spdlog::to_hex(std::begin(rhf), std::begin(rhf) + frmLen));
//     //   }
//     // }
//   };

//   while (true) {
//     length = serialPort_->Read(buffer, 128);
// //        if (length < 0 && tempLen_ > 0) {
// //            length = tempLen_;
// //            memcpy(buffer, tempTest_, length);
// //            tempLen_ = 0;
// //        }
//     f_trace_buffer();
//     // if(0 == access("/proc/net/can",F_OK) && spdlog::default_logger()->level() <= spdlog::level::trace){
//     //     std::array<char, 256> rh;
//     //     rh.fill(0);
//     //     std::memcpy(rh.data(), frm, frmLen);
//     //     SPDLOG_TRACE("+++XBUS{0} port rec data {1:n}", portIndex_ + 1,
//     //                 spdlog::to_hex(std::begin(rh),  std::begin(rh) + frmLen));
//     // }else{
//     //   if (length > 0 && spdlog::default_logger()->level() <= spdlog::level::trace) {
//     //     std::array<char, 256> rh;
//     //     std::memcpy(rh.data(), buffer, length);
//     //     SPDLOG_TRACE("XBUS{0} frmLen:{1} port rec data {2:n}", portIndex_ + 1,frmLen,
//     //                 spdlog::to_hex(std::begin(rh),  std::begin(rh) + length));
//     //   }
//     // }
//     if (length <= 0) {
//       if (frmLen >= 5) {
//         auto crc1 = Xbat::Util::CRC::ComputeCRC((const uint8_t *)(frm), frmLen - 2);
//         auto crc2 = Xbat::Util::CRC::CheckCRC((unsigned char *)(frm), frmLen - 2);
//         if ((frm[frmLen - 2] == (char)(crc1 & 0xff) && frm[frmLen - 1] == (char)((crc1 >> 8) & 0xff)) ||
//             (frm[frmLen - 2] == (char)(crc2 & 0xff) && frm[frmLen - 1] == (char)((crc2 >> 8) & 0xff))) {
//           int req_addr = frm[1];
//           req_addr = (req_addr << 8) | frm[2];
//           req_addr = (req_addr << 8) | frm[3];
//           if(0x30 == frm[3] || 0x35 == frm[3]){   //addressing req_addr is diff from rsp_addr, 0x35 double channle i mode
//             req_addr = frm[3];
//           }else if(0x80 == frm[2] || 0x90 == frm[2]){ //   //i mod rsp no cmd
//             req_addr = frm[1];
//             req_addr = (req_addr << 8) | frm[2];
//           }

//           // SPDLOG_TRACE("------> findReq add:{0}", req_addr);
//           // auto req0 = getReq(req_addr);
//           // if (req0 != nullptr) {
//           //   setReq(req_addr, nullptr);
//           //   req0->Ack(frm, frmLen);
//           // }

//           auto req = getReq(req_addr);
//           if (req != nullptr) {
//             req->Ack(frm, frmLen);
//           }
//         }
//         f_trace_pkg();
//       }
//       frmLen = 0;
//       if (rSensorNum_ == 0) {
//           std::this_thread::sleep_for(100ms);
//       } else {
//           std::this_thread::sleep_for(10ms);
//       }
//       continue;
//     }

//     for (int i = 0; i < length; i++) {
//       frm[frmLen++] = buffer[i];

//       if (frmLen >= sizeof(frm)) {
//         frmLen = 0;
//         break;
//       }
//     }
//       if (frmLen >= 5) {
//         auto crc1 = Xbat::Util::CRC::ComputeCRC((const uint8_t *)(frm), frmLen - 2);
//         auto crc2 = Xbat::Util::CRC::CheckCRC((unsigned char *)(frm), frmLen - 2);
//         if ((frm[frmLen - 2] == (char)(crc1 & 0xff) && frm[frmLen - 1] == (char)((crc1 >> 8) & 0xff)) ||
//             (frm[frmLen - 2] == (char)(crc2 & 0xff) && frm[frmLen - 1] == (char)((crc2 >> 8) & 0xff))) {
//           f_trace_pkg();
//           // SPDLOG_DEBUG("XBUS{0} Recv packet check success", portIndex_ + 1);
//           unsigned short int addr = ((unsigned)(frm[2]) << 8) | (unsigned)(frm[1]);
//           unsigned char ch = frm[1];
//           if (ch == 0xFE) {
//             addr = frm[0];
//           } else if (ch == 0xFD) {
//               addr = frm[0];
//               if (addr > 0) addr += 0x8000;
//           }
//           int req_addr = frm[1];
//           req_addr = (req_addr << 8) | frm[2];
//           req_addr = (req_addr << 8) | frm[3];
//           if(0x30 == frm[3] ||0x35 == frm[3]){   //addressing req_addr is diff from rsp_addr
//             req_addr = frm[3];
//           }else if(0x80 == frm[2] || 0x90 == frm[2]){ //   //i mod rsp no cmd
//             req_addr = frm[1];
//             req_addr = (req_addr << 8) | frm[2];
//           }

//           bool isAck = false;
//           // auto req0 = getReq(req_addr);
//           // if (req0 != nullptr) {
//           //   setReq(req_addr, nullptr);
//           //   req0->Ack(frm, frmLen);
//           //   SPDLOG_DEBUG("XBUS{0} Ack 0", portIndex_ + 1);
//           //   isAck = true;
//           // }

//           // SPDLOG_TRACE("------> findReq add:{0}", req_addr);
//           auto req = getReq(req_addr);
//           if (req != nullptr) {
//             req->Ack(frm, frmLen);
//             isAck = true;
//           }

//           if (!isAck) {
//             SPDLOG_ERROR("XBUS{0} Ack false addr:{1}", portIndex_ + 1, req_addr);
//           }
//           if(0 == access("/proc/net/can",F_OK)){
//             frmLen = 0;
//           }
//         }
//         //保持非国产化版本的稳定性
//         if(0 != access("/proc/net/can",F_OK)){
//           frmLen = 0;
//         }
//       }
//   }
// }

void Xbus::recvLoop() {
  char buffer[128];
  char frm[256];
  int frmLen = 0;
  int length = 0;

  auto resetIter = [&]() {
    frmLen = 0;
    std::memset(frm,0, 256);
  };

  auto f_trace_pkg = [&](int pos, char *pbuf, int len){
    std::array<char, 256> rh;
    rh.fill(0);
    std::memcpy(rh.data(), pbuf, len);
    if(spdlog::default_logger()->level() <= spdlog::level::trace){
        SPDLOG_TRACE("XBUS{0} pos{1} port rec frmlen:{2} frm:{3:n}", portIndex_ + 1,pos, len,  spdlog::to_hex(std::begin(rh), std::begin(rh) + len));
    }
    // else if (spdlog::default_logger()->level() == spdlog::level::debug){
    //     SPDLOG_DEBUG("XBUS{0} pos{1} port rec frmlen:{2} frm:{3:n}", portIndex_ + 1,pos, len,  spdlog::to_hex(std::begin(rh), std::begin(rh) + len));
    // }
  };

  while (true) {
    std::memset(buffer,0, 128);
    length = serialPort_->Read(buffer, 128);
    if (length <= 0) {
      resetIter();
      if (rSensorNum_ == 0) {
          std::this_thread::sleep_for(100ms);
      } else {
          std::this_thread::sleep_for(10ms);
      }
      continue;
    }
    // f_trace_pkg(1, buffer, length);

    for (int i = 0; i < length; i++) {
      frm[frmLen++] = buffer[i];
      if (frmLen >= sizeof(frm)) {
        resetIter();
        break;
      }
    }
    if (frmLen >= 5) {
      if (0x00 == frm[2] && 0x18 == frm[3] && frmLen < 10)
      {
        continue;
      }
      if (0x00 == frm[2] && 0x19 == frm[3] && frmLen < 12)
      {
        continue;
      }
      auto crc1 = Xbat::Util::CRC::ComputeCRC((const uint8_t *)(frm), frmLen - 2);
      auto crc2 = Xbat::Util::CRC::CheckCRC((unsigned char *)(frm), frmLen - 2);
      if ((frm[frmLen - 2] == (char)(crc2 & 0xff) && frm[frmLen - 1] == (char)((crc2 >> 8) & 0xff))||
          (frm[frmLen - 2] == (char)(crc1 & 0xff) && frm[frmLen - 1] == (char)((crc1 >> 8) & 0xff) && (0xFE == frm[1] || 0xFD == frm[1])) ) {
        f_trace_pkg(2, frm, frmLen);
        // SPDLOG_DEBUG("XBUS{0} Recv packet check success", portIndex_ + 1);

        int req_addr = frm[1];
        if(0xFE == frm[1] || 0xFD == frm[1]){
          req_addr = (req_addr << 8) | frm[0];
        }else{
          req_addr = (req_addr << 8) | frm[2];
          req_addr = (req_addr << 8) | frm[3];
          if(0x30 == frm[3] ||0x35 == frm[3]){   //addressing req_addr is diff from rsp_addr
            req_addr = frm[3];
          }else if(0x80 == frm[2] || 0x90 == frm[2]){ //   //i mod rsp no cmd
            req_addr = frm[1];
            req_addr = (req_addr << 8) | frm[2];
          }
        }

        auto req = getReq(req_addr);
        if (req != nullptr) {
          req->Ack(frm, frmLen);
        }else{
          SPDLOG_ERROR("XBUS{0} Ack false addr:{1}", portIndex_ + 1, req_addr);
        }
        resetIter();
      }
      //保持非国产化版本的稳定性
      // if(0 != access("/proc/net/can",F_OK)){
      //   resetIter();
      // }
    }
  }
}

//循环发送数据：先执行异步任务，然后循环本端口的传感器，然后执行其他需要循环的任务（当前没有）
void Xbus::workLoop() {
  auto &aMng = AlarmManager::GetInstance();
  while (true) {
    ReloadXbusQueryTimeout();

    if (xbusStatus_ == XBUS_ADDR) {
      autoAddress();
      xbusStatus_ = XBUS_FREE;
    }

    if (xbusStatus_ == XBUS_SETBR) {
      setBaudrate();
      xbusStatus_ = XBUS_FREE;
    }
    while (reqRealtime_ != nullptr) {
      if (spdlog::default_logger()->level() <= spdlog::level::trace) {
        SPDLOG_TRACE("XBUS{0} Send data {1}", portIndex_ + 1, reqRealtime_->Dump().c_str());
      }else if(spdlog::default_logger()->level() == spdlog::level::debug){
        SPDLOG_DEBUG("XBUS{0} Send data {1}", portIndex_ + 1, reqRealtime_->Dump().c_str());
      }
      std::unique_lock<mutex> lk(mtxReq_);
      int tWait = 1000;                                                       //根据不同命令等待不同时间
      if (reqRealtime_->frm_[3] == 0x11 || reqRealtime_->frm_[3] == 0x14) {  //内阻采集
        tWait = 5000;
      }
      if (reqRealtime_->frm_[1] == 0xFE || reqRealtime_->frm_[1] == 0xFD) {  //升级
        int timeout = 2 * (reqRealtime_->frmLen_ * 10000) / baudrate_;
        if (timeout < 500) timeout = 500;
        if (timeout > 2500) timeout = 2500;
        tWait = timeout;
      }
      serialPort_->Write(reqRealtime_->frm_, reqRealtime_->frmLen_);
      setReq(reqRealtime_->Address(), reqRealtime_);
      // SPDLOG_TRACE("------> saveReq add:{0}", reqRealtime_->Address());
//            SetRecData((unsigned char*)reqRealtime_->frm_, reqRealtime_->frmLen_);

      reqRealtime_->Wait(tWait);
      reqRealtime_ = nullptr;
      cndReq_.notify_all();
      std::this_thread::sleep_for(20ms);
    }

    bool isCommAlarm = true;
    int checkNum = 0;
    for (auto sensor : sensors_) {
      if (xbusStatus_ != XBUS_FREE || reqRealtime_ != nullptr) {
        break;  //优先执行自动编址或波特率设置 或其他异步请求
      }
      sensor.second->DO();
      checkNum++;
      //获取组号和模块在线状态
      if (isCommAlarm) {
        if (sensor.second->GetGroup() < 0 || sensor.second->GetOnlineStatus() != 0) {
          isCommAlarm = false;
        }
      }
    }

    if (checkNum == sensors_.size()) {
      //当全部模块都分配有组号且都离线，判断为通讯告警，否则恢复
      if (isCommAlarm) {
        auto alarm = make_shared<AlarmInfo>(portIndex_, 0, 0, 0, ALARM_PORT_COMMUNICATION_EXCEPTION, 0);
        aMng.AddAlarm(alarm);
      } else {
        aMng.ResAlarm(portIndex_, 0, ALARM_PORT_COMMUNICATION_EXCEPTION);
      }
    }

      if (rSensorNum_ == 0) {
          std::this_thread::sleep_for(100ms);
      } else {
          std::this_thread::sleep_for(50ms);
      }
  }
}

XbusState Xbus::GetXbusStatus() { return xbusStatus_; }

XbusAutoAddrState Xbus::GetAddressStatus() { return autoAddrStatus_; }

SensorVersion Xbus::GetProtocol() { return protocol_; }

int Xbus::SetProtocol(SensorVersion protocol) {
  SPDLOG_DEBUG("SetProtocol:{0}", protocol);
  protocol_ = protocol;
  auto &config = ConfigXbus::GetInstance();
  config.SetProtocol(portIndex_, protocol);
  config.FileChange();
  config.Save();
  return 0;
}

RFliter Xbus::GetRFliter(){
  return r_fliter;
}

int Xbus::GetBaudrate() { return baudrate_; }

int Xbus::SetBaudrate(int baudrate, int addr) {
  if (baudrate_ != baudrate) {
    baudrate_ = baudrate;
    setBaudrateAddr_ = addr;
    xbusStatus_ = XBUS_SETBR;
  }
  return baudrate_;
}

shared_ptr<Sensor> Xbus::GetSensor(int addr) {
  std::unique_lock<mutex> lks(mtxAllSensor_);
  map<int, shared_ptr<Sensor>>::iterator iter = sensors_.find(addr);
  if (iter != sensors_.end()) {
    return iter->second;
  }
  return nullptr;
}

tuple<int, int, int> Xbus::GetSensorNum() { return {rSensorNum_, iSensorNum_, vSensorNum_}; }

int Xbus::SetSensorAddress(int type, int addr, int baudrate) {
  int baudrateArr[4] = {1200, 2400, 4800, 9600};
  auto &config = ConfigXbus::GetInstance();
  int curBaudrate = config.GetBaudrate(portIndex_);  //当前波特率

  int rAddr = 0;
  int iAddr = 0x8000;
  if (type == 0) {
    rAddr = addr;
  } else if (type == 1) {
    iAddr = 0x8000 + addr;
  } else {
    iAddr = 0x9000 + addr;
  }
  int rcAddr = -1;// 返回读取的模块地址
  //设置地址
  for (int j = 0; j < 4; j++) {  //循环修改本地波特率，以不同波特率将发送数据
    serialPort_->SetBaudRate(baudrateArr[j]);
    this_thread::sleep_for(20ms);
    auto req = QueryAsync(00, 0x35, rAddr, iAddr);
    if (req) {
      auto resp = req->Wait(XbusQueryTimeout());
      if (resp != nullptr && resp->OK()) {
        rcAddr = resp->GetAddr();
        break;
      }
    }
  }

  if (rcAddr <= 0) {
      SPDLOG_INFO("XBUS{0} SetSensorAddress error, rAddr:{1} iAddr:{2}", portIndex_ + 1, rAddr, iAddr);
      serialPort_->SetBaudRate(curBaudrate);
      return -1;
  }

  int rc = 0;
  if (baudrate > 0) {
      //根据波特率判断是否要设置波特率
      auto req = QueryAsync(rcAddr, 0xc3, baudrate);
      if (req) {
          auto resp = req->Wait(XbusQueryTimeout());
          if (resp == nullptr || !(resp->OK())) {
              rc = -2;
          }
      } else {
          rc = -3;
      }
  }

  serialPort_->SetBaudRate(curBaudrate);
  return rc;
}

int Xbus::SetSleepStatus(SensorSleepStatus status, bool isBreak) {
    if (rSensorNum_ == 0) { // 没有内阻模块，直接返回成功
        return 0;
    }
    if (protocol_ <= V_3_1) {
        auto sensor = GetSensor(0);
        if (sensor) {
            sensor->SetSleepStatus(status);
        }
        std::this_thread::sleep_for(3000ms);

        for (int i=1; i<=rSensorNum_; i++) {
            auto sensor = GetSensor(i);
            if (sensor) {
                if (sensor->GetGroup() < 0) {//未分配组的模块不做检查
                    continue;
                }
                //查询模块休眠状态
                int rc = sensor->GetSleepStatus();
                if (rc < 0) {
                    this_thread::sleep_for(1000ms);
                    rc = sensor->GetSleepStatus();
                }
                if (rc != status) {//如果与设置状态不同，重新设置一次
                    sensor->SetSleepStatus(status);
                    this_thread::sleep_for(3000ms);
                    rc = sensor->GetSleepStatus();//再次获取状态
                }

                if (rc != status && isBreak) {
                    return sensor->addr_;
                }
            }
        }
    } else {
        for (int i=1; i<=rSensorNum_; i++) {
            auto sensor = GetSensor(i);
            if (sensor) {
                if (sensor->addr_ > 32768 || sensor->GetGroup() < 0) {//未分配组的模块不做检查, 0x8000地址开始为电压电流，不需要休眠。
                    continue;
                }
                int rc = sensor->SetSleepStatus(status);
                if (status == SENSOR_SLEEP ) {
                    if (rc != 0) {// 如果是下发命令休眠，根据返回值判断是否下发成功，重试一次
                        rc = sensor->SetSleepStatus(status);
                    }
                    if (rc != 0 && isBreak) {
                        return sensor->addr_;
                    }
                }
            }
        }
        if (status == SENSOR_AWAKEN) {// 如果是下发命令唤醒，根据状态查询判断是否下发成功，重试一次
            this_thread::sleep_for(3000ms);
            for (int i=1; i<=rSensorNum_; i++) {
                auto sensor = GetSensor(i);
                if (sensor) {
                    if (sensor->addr_ > 32768 || sensor->GetGroup() < 0) {//未分配组的模块不做检查
                        continue;
                    }
                    int rc = sensor->GetSleepStatus();
                    if (rc != status) {
                       sensor->SetSleepStatus(status);
                        this_thread::sleep_for(3000ms);
                        rc = sensor->GetSleepStatus();
                        if (rc != status  && isBreak) {
                            return sensor->addr_;
                        }
                    }
                }
            }
        }
    }

    return 0;
}
}  // namespace Transfer
}  // namespace Xbat
