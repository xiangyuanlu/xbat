
#include <spdlog/spdlog.h>

#include <array>
#include <memory>
#include <thread>

#include "spdlog/fmt/bin_to_hex.h"

using namespace xassets::util;
namespace Xbat {

namespace transfer {

ZigbeeChannel::ZigbeeChannel(
    std::string master,
    std::function<void(std::shared_ptr<ZigbeeNode> node, int sts)> nodeCallback)
    : nodeCallback(nodeCallback) {
  if (master != "") {
    auto pt = PortManager::GetInstance().GetPort(master);

    serialPort = std::get<0>(pt);
    portID = std::get<1>(pt);
    portName = master;
    auto& cfgGpio = xassets::config::ConfigGpio::GetInstance();
    if (master == "COM9") {
      cfgGpio.OUT("SW1", 0);
    } else if (master == "COM10") {
      cfgGpio.OUT("SW2", 0);
    }
    //兼容国产化网关,如果没有/dev/ttyS9和/dev/ttyS10设备,就不要启动线程
    if (( 0 == access ("/dev/ttyS9", F_OK)) && ( 0 == access ("/dev/ttyS10", F_OK))) {
      std::thread trdMaster(&ZigbeeChannel::recvLoop, this);
      threadIDs.push_back(trdMaster.native_handle());
      trdMaster.detach();
      std::thread trdWork(&ZigbeeChannel::workLoop, this);
      threadIDs.push_back(trdWork.native_handle());
      trdWork.detach();
    }
  }
}
ZigbeeChannel::~ZigbeeChannel() {
  for (auto handle : threadIDs) {
    pthread_cancel(handle);
  }

  std::this_thread::sleep_for(200ms);  // must sleep
}

int ZigbeeChannel::Start() {
  if (running <= 0) {
    serialPort->SetBaudRate(115200);
    serialPort->Open();
  }

  running = 1;
  return 0;
}
int ZigbeeChannel::Stop() { return 0; }

int ZigbeeChannel::Match(const string& com1, const string& com2) {
  if ((com1 == portName) && (com2 == "")) {
    return 0;
  }
  return 2;
}

string ZigbeeChannel::ID() {
  return std::to_string(portID + 1) + "-" + std::to_string(portID + 1);
}
tuple<string, string, string> ZigbeeChannel::PortInfo() {
  return {portName, "", ""};
}

int ZigbeeChannel::SwitchMode(int mode) {
  zigState = (ZigbeeState)mode;

  SPDLOG_INFO("channel {0} switch to mode {1}", portName, mode);
  return 0;
}
shared_ptr<Response> ZigbeeChannel::Query(int addr, int cmd, int reg, int num) {
  auto req = make_shared<Request>(addr, cmd, reg, num, true);

  if (spdlog::default_logger()->level() <= spdlog::level::trace) {
    std::array<char, 256> hex;

    std::memcpy(hex.data(), req->frm, req->frmLen);

    SPDLOG_TRACE(
        "{0} {1:n}", portName,
        spdlog::to_hex(std::begin(hex), std::begin(hex) + req->frmLen));
  }

  serialPort->Write(req->frm, req->frmLen);

  if (addr >= 0 && addr < MaxStripNum) {
    std::unique_lock<mutex> lk(mtxReq);
    if (reqsNextIndex[addr] & 0x01) {
      reqs2[addr] = req;
      reqsNextIndex[addr] = 0;
    } else {
      reqs[addr] = req;
      reqsNextIndex[addr] = 1;
    }
  }

  auto resp = req->Wait(500);

  return resp;
}
shared_ptr<Request> ZigbeeChannel::QueryAsync(int addr, int cmd, int reg,
                                              int num) {
  auto req = make_shared<Request>(addr, cmd, reg, num, true);
  if (spdlog::default_logger()->level() <= spdlog::level::trace) {
    std::array<char, 256> hex;

    std::memcpy(hex.data(), req->frm, req->frmLen);

    SPDLOG_TRACE(
        "{0} {1:n}", portName,
        spdlog::to_hex(std::begin(hex), std::begin(hex) + req->frmLen));
  }
  serialPort->Write(req->frm, req->frmLen);

  if (addr >= 0 && addr < MaxStripNum) {
    std::unique_lock<mutex> lk(mtxReq);
    if (reqsNextIndex[addr] & 0x01) {
      reqs2[addr] = req;
      reqsNextIndex[addr] = 0;
    } else {
      reqs[addr] = req;
      reqsNextIndex[addr] = 1;
    }
  }

  return req;
}
shared_ptr<Request> ZigbeeChannel::QueryAsync(int addr, int cmd, char* args,
                                              int len) {
  auto req =
      make_shared<Request>(addr, cmd, const_cast<char*>(args), len, true);
  if (spdlog::default_logger()->level() <= spdlog::level::trace) {
    std::array<char, 256> hex;

    std::memcpy(hex.data(), req->frm, req->frmLen);

    SPDLOG_TRACE(
        "{0} {1:n}", portName,
        spdlog::to_hex(std::begin(hex), std::begin(hex) + req->frmLen));
  }
  serialPort->Write(req->frm, req->frmLen);
  if (addr >= 0 && addr < MaxStripNum) {
    std::unique_lock<mutex> lk(mtxReq);
    if (reqsNextIndex[addr] & 0x01) {
      reqs2[addr] = req;
      reqsNextIndex[addr] = 0;
    } else {
      reqs[addr] = req;
      reqsNextIndex[addr] = 1;
    }
  }
  return req;
}
shared_ptr<Response> ZigbeeChannel::Set(int addr, int cmd, char* args,
                                        int len) {
  auto req =
      make_shared<Request>(addr, cmd, const_cast<char*>(args), len, true);

  if (spdlog::default_logger()->level() <= spdlog::level::trace) {
    std::array<char, 256> hex;

    std::memcpy(hex.data(), req->frm, req->frmLen);

    SPDLOG_TRACE(
        "{0} {1:n}", portName,
        spdlog::to_hex(std::begin(hex), std::begin(hex) + req->frmLen));
  }

  serialPort->Write(req->frm, req->frmLen);
  if (addr >= 0 && addr < MaxStripNum) {
    std::unique_lock<mutex> lk(mtxReq);
    if (reqsNextIndex[addr] & 0x01) {
      reqs2[addr] = req;
      reqsNextIndex[addr] = 0;
    } else {
      reqs[addr] = req;
      reqsNextIndex[addr] = 1;
    }
  }

  auto resp = req->Wait(500);

  return resp;
}
shared_ptr<Request> ZigbeeChannel::SetAsync(int addr, int cmd, int reg, int num,
                                            const char* buffer, int len) {
  auto req = make_shared<Request>(addr, cmd, reg, num, buffer, len, true);
  if (spdlog::default_logger()->level() <= spdlog::level::trace) {
    std::array<char, 256> hex;

    std::memcpy(hex.data(), req->frm, req->frmLen);

    SPDLOG_TRACE(
        "{0} {1:n}", portName,
        spdlog::to_hex(std::begin(hex), std::begin(hex) + req->frmLen));
  }
  serialPort->Write(req->frm, req->frmLen);
  if (addr >= 0 && addr < MaxStripNum) {
    std::unique_lock<mutex> lk(mtxReq);
    if (reqsNextIndex[addr] & 0x01) {
      reqs2[addr] = req;
      reqsNextIndex[addr] = 0;
    } else {
      reqs[addr] = req;
      reqsNextIndex[addr] = 1;
    }
  }
  return req;
}

int ZigbeeChannel::Ack(int addr, int cmd, char* args, int len) {
  auto req =
      make_shared<Request>(addr, cmd, const_cast<char*>(args), len, true);

  if (spdlog::default_logger()->level() <= spdlog::level::trace) {
    std::array<char, 256> hex;

    std::memcpy(hex.data(), req->frm, req->frmLen);

    SPDLOG_TRACE(
        "{0} {1:n}", portName,
        spdlog::to_hex(std::begin(hex), std::begin(hex) + req->frmLen));
  }

  serialPort->Write(req->frm, req->frmLen);
  std::this_thread::sleep_for(3ms);

  return 0;
}

shared_ptr<Response> ZigbeeChannel::QueryZigbee(int mod, char* args, int length,
                                                int to) {
  auto req = make_shared<Request>(mod, args, length);

  if (spdlog::default_logger()->level() <= spdlog::level::trace) {
    std::array<char, 256> hex;

    std::memcpy(hex.data(), req->frm, req->frmLen);

    SPDLOG_TRACE(
        "{0} {1:n}", portName,
        spdlog::to_hex(std::begin(hex), std::begin(hex) + req->frmLen));
  }

  serialPort->Write(req->frm, req->frmLen);

  int cmdIdx = args[0] - 0xd0;

  if (mod == 1) {
    if (cmdIdx >= 0 &&
        cmdIdx < sizeof(reqsZigbeeTemp) / sizeof(reqsZigbeeTemp[0])) {
      std::unique_lock<mutex> lk(mtxReq);
      reqsZigbeeTemp[cmdIdx] = req;
    }
  } else if (mod == 2) {
    if (cmdIdx >= 0 &&
        cmdIdx < sizeof(reqsZigbeePerm) / sizeof(reqsZigbeePerm[0])) {
      std::unique_lock<mutex> lk(mtxReq);
      reqsZigbeePerm[cmdIdx] = req;
    }
  }

  auto resp = req->Wait(to);

  return resp;
}
void ZigbeeChannel::recvLoop() {
  char buffer[128];
  char frm[256];
  int frmLen = 0;
  int frmType = -1;
  int exptLen = -1;
  char expect1Len[] = {
      0, 5, 5, 5, 7, 7, 7, 8, 0, 5, 7, 5, 5,
  };  // d0 d1,d2
  char expect2Len[] = {
      0, 74, 5, 0, 13, 74, 7, 0, 0, 0, 9, 0, 7, 7, 8, 7, 0, 8,
  };

  for (;;) {
    if (running <= 0) {
      std::this_thread::sleep_for(10ms);
      continue;
    }
    int length = serialPort->Read(buffer, 128);

    if (length <= 0) {
      frmLen = 0;
      frmType = -1;
#ifdef RAINBOW_C  //在彩虹CRJ45上会导致CPU飙升
      std::this_thread::sleep_for(30ms);
#endif

      continue;
    }

    for (int i = 0; i < length; i++) {
      frm[frmLen++] = buffer[i];

      if (frmLen == 3) {
        if ((frm[0] == 0xde) && (frm[1] == 0xdf) && (frm[2] == 0xef)) {
          frmType = 1;
        } else if ((frm[0] == 0xab) && (frm[1] == 0xbc) && (frm[2] == 0xcd)) {
          frmType = 2;
        } else {
          if ((frm[0] == 0) && (frm[2] == 0xfe)) {
            frmType = 0;
          } else {
            frm[0] = frm[1];
            frm[1] = frm[2];
            frmLen = 2;
          }
        }
      }

      if (frmLen >= sizeof(frm)) {
        frmLen = 0;
        frmType = -1;
      }

      if (frmType == 0) {
        if (frmLen == 6) {
          switch (frm[3]) {
            case 0x01:  ////
                        /// 0x01、0x02、0x03、0x04、0x20、0x21、0x22、0x23、0x24、0x41、0x43
            case 0x02:
            case 0x03:
            case 0x04:
            case 0x20:
            case 0x21:
            case 0x22:
            case 0x23:
            case 0x24:
            case 0x43:
              exptLen = frm[4] + 7;
              break;
            case 0x41:
              if (frm[5] == 2) {
                exptLen = 12;
              } else {
                exptLen = frm[4] + 7;
              }
              break;
            // 0x05、0x06、0x10,则数据总长度为10个字节
            case 0x05:
            case 0x06:
            case 0x10:
              exptLen = 10;
              break;
          }
        }
        if (exptLen == frmLen) {
          auto crc =
              util::CRC16::ComputeCRC((const uint8_t*)(frm) + 2, frmLen - 4);

          // SPDLOG_TRACE("{0} length:{1} crc:{2}", portName, frmLen, crc);
          if ((frm[frmLen - 2] == (char)(crc & 0xff)) &&
              (frm[frmLen - 1] == (char)((crc >> 8) & 0xff))) {
            if (spdlog::default_logger()->level() <= spdlog::level::trace) {
              std::array<char, 256> hex;

              std::memcpy(hex.data(), frm, frmLen);

              SPDLOG_TRACE(
                  "{0} {1:n}", portName,
                  spdlog::to_hex(std::begin(hex), std::begin(hex) + frmLen));
            }
            int zigAddr = ((int)(frm[0]) << 8) | frm[1];
            frm[2] = frm[1];
            if (zigAddr >= 0 && zigAddr < MaxStripNum) {
              std::unique_lock<mutex> lk(mtxReq);
              if (reqs[zigAddr] != nullptr) {
                if ((frm[3] != 0x20) && (frm[3] != 0x21) &&
                    (reqs[zigAddr]->FuncCode() == (frm[3] & 0x7F))) {
                  reqs[zigAddr]->Ack((char*)(frm) + 2, frmLen - 2);
                }
              }
              if (reqs2[zigAddr] != nullptr) {
                if ((frm[3] != 0x20) && (frm[3] != 0x21) &&
                    (reqs2[zigAddr]->FuncCode() == (frm[3] & 0x7F))) {
                  reqs2[zigAddr]->Ack((char*)(frm) + 2, frmLen - 2);
                }
              }
            }
            if ((frm[3] == 0x20) || (frm[3] == 0x21)) {
              char ackBuff[1];
              ackBuff[0] = 0;
              this->Ack(frm[1], frm[3], ackBuff, 1);
              std::shared_ptr<Response> resp =
                  std::make_shared<Response>((char*)(frm) + 2, frmLen - 2);
              AddResp(resp);
              std::shared_ptr<ZigbeeNode> zigNode =
                  std::make_shared<ZigbeeNode>(-1, (frm[0] << 8) | frm[1],
                                               "0000000000", "devName",
                                               portName);
              if (frm[3] == 0x21) {
                zigNode->SetLQI(frm[32]);
              }

              if (nodeCallback != nullptr) {
                nodeCallback(zigNode, -1);  // node heatbeat
              }
            } else if (frm[3] == 0x24) {  // request to disconnect
              std::shared_ptr<ZigbeeNode> zigNode =
                  std::make_shared<ZigbeeNode>(
                      -1, (frm[0] << 8) | frm[1], "0000000000", "devName",
                      portName);  // delete the node what ever

              if (nodeCallback != nullptr) {
                nodeCallback(zigNode, 0);  // node delete
              }
            }
            frmLen = 0;
            frmType = -1;
          } else {
            frmLen = 0;
            frmType = -1;
            exptLen = -1;
          }
        }
      } else if (frmType == 1) {
        if (frmLen >= 5) {
          int cmdIdx = frm[3] - 0xd0;
          int expLen = 0;
          if (cmdIdx >= 0 &&
              cmdIdx < sizeof(expect1Len) / sizeof(expect1Len[0])) {
            expLen = expect1Len[cmdIdx];
          }

          if (frmLen >= expLen) {
            if (spdlog::default_logger()->level() <= spdlog::level::trace) {
              std::array<char, 256> hex;

              std::memcpy(hex.data(), frm, frmLen);

              SPDLOG_TRACE(
                  "{0} {1:n}", portName,
                  spdlog::to_hex(std::begin(hex), std::begin(hex) + frmLen));
            }
            std::unique_lock<mutex> lk(mtxReq);
            if (cmdIdx >= 0 &&
                cmdIdx < sizeof(reqsZigbeeTemp) / sizeof(reqsZigbeeTemp[0])) {
              if (reqsZigbeeTemp[cmdIdx] != nullptr) {
                reqsZigbeeTemp[cmdIdx]->Ack(frm, frmLen);
              }
            }
            frmLen = 0;
            frmType = -1;
          }
        }
      } else if (frmType == 2) {
        if (frmLen >= 5) {
          int cmdIdx = frm[3] - 0xd0;
          int expLen = 0;
          if (cmdIdx >= 0 &&
              cmdIdx < sizeof(expect2Len) / sizeof(expect2Len[0])) {
            expLen = expect2Len[cmdIdx];
          }

          if (frmLen >= expLen) {
            if (spdlog::default_logger()->level() <= spdlog::level::trace) {
              std::array<char, 256> hex;

              std::memcpy(hex.data(), frm, frmLen);

              SPDLOG_TRACE(
                  "{0} {1:n}", portName,
                  spdlog::to_hex(std::begin(hex), std::begin(hex) + frmLen));
            }
            std::unique_lock<mutex> lk(mtxReq);
            if (cmdIdx >= 0 &&
                cmdIdx < sizeof(reqsZigbeePerm) / sizeof(reqsZigbeePerm[0])) {
              if (reqsZigbeePerm[cmdIdx] != nullptr) {
                reqsZigbeePerm[cmdIdx]->Ack(frm, frmLen);
              }
            }
            frmLen = 0;
            frmType = -1;
          }
        }
      }
    }
  }
}

void ZigbeeChannel::workLoop() {
  int baudList[] = {115200, 57600, 38400, 19200, 9600};
  int baudIndex = 0;
  bool paramOK = false;

  char args[128];
  auto& cfgZig = ConfigZigbee::GetInstance();
  for (;;) {
    if (running <= 0) {
      std::this_thread::sleep_for(10ms);
      continue;
    }

    switch (zigState) {
      case IDLE:
        tmStart = 0;
        zigState = ZigbeeParam;
        break;
      case ZigbeeParam: {
        tmStart = 0;
        serialPort->SetBaudRate(baudList[baudIndex]);

        args[0] = 0xd1;
        auto resp = QueryZigbee(2, args, 1);  //读取本地配置信息
        if (resp == nullptr) {
          baudIndex++;
          if (baudIndex >= sizeof(baudList) / sizeof(baudList[0])) {
            baudIndex = 0;
          }
          continue;
        }
        char argsDev[65];
        resp->GetBytes(4, argsDev,
                       65);  //本地配置信息为65 字节组成的DEV_INFO
                             //结构信息，详细参考AW516x_ZigBee_V--低成本.pdf
        memcpy((char*)(args) + 3, argsDev, 65);

        string devName = cfgZig.GetDevName(portName);
        for (int i = 0; i < 16; i++) {
          if (i < devName.length()) {
            args[3 + i] = devName[i];
          } else {
            args[3 + i] = 0;
          }
        }

        args[3 + 32] =
            cfgZig.GetZigbeeMode(portName);  //设备类型，默认0：终端设备
        args[3 + 33] = cfgZig.GetZigbeeChannel(portName);

        auto panID = cfgZig.GetZigbeePanID(portName);
        args[3 + 34] = (panID >> 8) & 0xff;
        args[3 + 35] = (panID >> 0) & 0xff;
        auto addr = cfgZig.GetZigbeeAddr(portName);
        args[3 + 36] = (addr >> 8) & 0xff;
        args[3 + 37] = (addr >> 0) & 0xff;
        args[3 + 46] = 0x20;  // dst addr 目标网络地址 0x2002
        args[3 + 47] = 0x02;
        args[3 + 57] = cfgZig.GetPowerLevel(portName);
        args[3 + 58] = cfgZig.GetTryNum(portName);
        args[3 + 59] = cfgZig.GetTryInterval(portName);

        int baudList[] = {2400, 4800, 9600, 19200, 38400, 57600, 115200};
        int baudrate = cfgZig.GetSerialRate(portName);
        int baudMod = 7;
        for (int i = 0; i < 7; i++) {
          if (baudrate == baudList[i]) {
            baudMod = i + 1;
            break;
          }
        }

        args[3 + 60] = baudMod;
        args[3 + 61] = 8;
        args[3 + 62] = 1;
        args[3 + 63] = 0;
        args[3 + 64] = 0;

        if (memcmp((char*)(args) + 3, argsDev, 65)) {  // local param dismatch
          // set local param
          args[0] = 0xd6;
          args[1] = argsDev[36];
          args[2] = argsDev[37];

          resp = QueryZigbee(2, args,
                             68);  //将config文件中的配置参数写入zigbee模块
          if (resp != nullptr) {
            args[0] = 0xD9;
            args[1] = argsDev[36];
            args[2] = argsDev[37];
            args[3] = 0x00;
            args[4] = 0x03;

            QueryZigbee(2, args, 5);  // reset
            std::this_thread::sleep_for(500ms);
          }
        } else {
          args[0] = 0xdc;  //包头显示源地址
          args[1] = (char)((addr >> 8) & 0xff);
          args[2] = (char)((addr >> 0) & 0xff);
          args[3] = 0x01;

          resp = QueryZigbee(2, args, 4);

          if (resp != nullptr) {
            args[0] = 0xdd;  //发送数据头包含目标地址
            args[1] = (char)((addr >> 8) & 0xff);
            args[2] = (char)((addr >> 0) & 0xff);
            args[3] = 0x01;
            resp = QueryZigbee(2, args, 4);

            if (resp != nullptr) {
              args[0] = 0xd9;
              args[1] = (char)((addr >> 8) & 0xff);
              args[2] = (char)((addr >> 0) & 0xff);
              args[3] = 0x00;
              args[4] = 0x03;

              QueryZigbee(2, args, 5);  // reset
              std::this_thread::sleep_for(500ms);
              zigState = ZigbeeWork;
              moduleState = 1;
            }
          }
        }
      } break;
      case ZigbeeWork: {
        tmStart = 0;
        auto resp = GetResp();
        if (resp != nullptr) {
          char buffer[2];
          resp->GetBytes(0, buffer, 2);
          int addr = buffer[0];
          if (addr >= 0 && addr < MaxStripNum) {
            if (auto tran = trans[addr].lock()) {
              tran->DO(resp);
            }
          }
        } else {
          if (auto tran = trans[workTranIndex].lock()) {
            tran->DO(nullptr);
          }
          workTranIndex++;
          if (workTranIndex >= MaxStripNum) {
            std::this_thread::sleep_for(10ms);
            workTranIndex = 0;
          }
        }
      }

      break;

      case ZigbeeSearch: {
        int search_time = cfgZig.GetRemoteAutoTime(portName) * 60;
        tmStart = std::time(nullptr);
        for (;;) {
          // change panID to 0x01
          SPDLOG_INFO("auto search:{0}-{1}", portName, "change PANID to 01");
          args[0] = 0xdb;
          args[1] = 00;
          args[2] = 01;
          auto resp = QueryZigbee(1, args, 3);
          time_t tmNow = std::time(nullptr);
          if (zigState != ZigbeeSearch ||
              std::abs(tmNow - tmStart) > search_time) {
            break;
          }
          if (resp == nullptr) {
            continue;
          }
          // switch to channel 26
          SPDLOG_INFO("auto search:{0}-{1}", portName, "change channel to 26");
          args[0] = 0xd1;
          args[1] = 26;

          resp = QueryZigbee(1, args, 2);
          tmNow = std::time(nullptr);
          if (zigState != ZigbeeSearch ||
              std::abs(tmNow - tmStart) > search_time) {
            break;
          }
          if (resp == nullptr) {
            continue;
          }

          std::this_thread::sleep_for(2s);
          SPDLOG_INFO("auto search:{0}-{1}", portName, "start search...");
          for (;;) {
            tmNow = std::time(nullptr);
            if (zigState != ZigbeeSearch ||
                std::abs(tmNow - tmStart) > search_time) {
              break;
            }
            args[0] = 0xd4;  // search code
            resp = QueryZigbee(2, args, 1, 3000);
            if (resp == nullptr) {
              continue;
            }
            break;
          }
          tmNow = std::time(nullptr);
          if (zigState != ZigbeeSearch ||
              std::abs(tmNow - tmStart) > search_time) {
            break;
          }
          char addrR[2];
          resp->GetBytes(10, addrR, 2);

          int lqi = -1;

          SPDLOG_INFO("auto search:{0}-{1}", portName, "get remote param");
          for (int i = 0; i < 5; i++) {
            args[0] = 0xd5;  //获取远程配置信息
            args[1] = addrR[0];
            args[2] = addrR[1];

            resp = QueryZigbee(2, args, 3, 2500);
            if (resp != nullptr) {
              break;
            }
            tmNow = std::time(nullptr);
            if (zigState != ZigbeeSearch ||
                std::abs(tmNow - tmStart) > search_time) {
              break;
            }
          }
          if (resp == nullptr) {
            continue;
          }
          resp->GetBytes(4, &args[0] + 3, 65);
          tmNow = std::time(nullptr);
          if (zigState != ZigbeeSearch ||
              std::abs(tmNow - tmStart) > search_time) {
            break;
          }

          SPDLOG_INFO("auto search:{0}-{1}", portName, "set remote param");
          string devName = nextZigbeeName + std::to_string(nextZigbeeId);
          for (int i = 0; i < 5; i++) {
            args[0] = 0xd6;
            // cfgZig.GetDevName(portName);
            for (int i = 0; i < 16; i++) {
              if (i < devName.length()) {
                args[3 + i] = devName[i];
              } else {
                args[3 + i] = 0;
              }
            }
            args[3 + 32] = cfgZig.GetZigbeeMode(portName);
            args[3 + 33] = cfgZig.GetZigbeeChannel(portName);

            auto panID = cfgZig.GetZigbeePanID(portName);
            args[3 + 34] = (panID >> 8) & 0xff;
            args[3 + 35] = (panID >> 0) & 0xff;
            auto addr = nextZigbeeAddr;
            args[3 + 36] = (addr >> 8) & 0xff;
            args[3 + 37] = (addr >> 0) & 0xff;

            addr = cfgZig.GetZigbeeAddr(portName);
            args[3 + 46] = (addr >> 8) & 0xff;  // dst addr
            args[3 + 47] = (addr >> 0) & 0xff;

            args[3 + 57] = cfgZig.GetPowerLevel(portName);
            args[3 + 58] = cfgZig.GetTryNum(portName);
            args[3 + 59] = cfgZig.GetTryInterval(portName);

            args[3 + 60] = 7;  // 115200
            args[3 + 61] = 8;
            args[3 + 62] = 1;
            args[3 + 63] = 0;
            args[3 + 64] = 0;

            resp = QueryZigbee(2, args, 68, 2500);  //修改配置
            if (resp != nullptr) {
              break;
            }
            tmNow = std::time(nullptr);
            if (zigState != ZigbeeSearch ||
                std::abs(tmNow - tmStart) > search_time) {
              break;
            }
          }
          tmNow = std::time(nullptr);
          if (zigState != ZigbeeSearch ||
              std::abs(tmNow - tmStart) > search_time) {
            break;
          }
          if (resp == nullptr) {
            continue;
          }

          SPDLOG_INFO("auto search:{0}-{1}", portName, "reset remote");
          std::this_thread::sleep_for(100ms);
          args[0] = 0xD9;
          args[3] = 0x00;
          args[4] = 0x03;

          QueryZigbee(2, args, 5);  // reset
          if (zigState != ZigbeeSearch ||
              std::abs(tmNow - tmStart) > search_time) {
            break;
          }
          // change panID to work panid
          SPDLOG_INFO("auto search:{0}-{1}", portName, "switch to work PANID");
          args[0] = 0xdb;
          auto wPANID =
              cfgZig.GetZigbeePanID(portName);  // switch to work PANID
          args[1] = (wPANID >> 8) & 0xff;
          args[2] = (wPANID >> 0) & 0xff;
          resp = QueryZigbee(1, args, 3);

          if (resp == nullptr) {
            continue;
          }

          SPDLOG_INFO("auto search:{0}-{1}", portName,
                      "switch to work channel");
          args[0] = 0xd1;
          args[1] =
              cfgZig.GetZigbeeChannel(portName);  // switch to work channel

          resp = QueryZigbee(1, args, 2);

          if (resp == nullptr) {
            continue;
          }

          std::this_thread::sleep_for(1500ms);

          if (zigState != ZigbeeSearch ||
              std::abs(tmNow - tmStart) > search_time) {
            break;
          }
          SPDLOG_INFO("auto search:{0}-{1}", portName, "join channel");
          // 09 00 3C 03 05 11 01 00 02 22
          args[0] = 0x09;
          auto heartbeat = cfgZig.GetRemoteHeartbeat(portName);
          args[1] = (heartbeat >> 8) & 0xff;
          args[2] = (heartbeat >> 0) & 0xff;
          args[3] = cfgZig.GetRemoteTryNum(portName);
          args[4] = cfgZig.GetRemoteCollectCycle(portName);
          int temp = cfgZig.GetRemoteTempThres(portName);
          int humi = cfgZig.GetRemoteHumiThres(portName);
          args[5] = (temp << 4) ^ humi;
          args[6] = 0x01;
          args[7] = 0x00;
          args[8] = 0x00;  // top lamp state :All off
          args[9] = 0x00;

          resp = Set(nextZigbeeAddr, 0x22, args, 10);
          if (resp == nullptr) {
            continue;
          }
          if (zigState != ZigbeeSearch ||
              std::abs(tmNow - tmStart) > search_time) {
            break;
          }
          // SPDLOG_INFO("auto search:{0}-{1}", portName, "query esn");

          // resp = Query(nextZigbeeAddr, 0x03, 0x200, 10);
          // if (resp == nullptr) {
          //   continue;
          // }
          char tmpSN[20];
          resp->GetBytes(13, tmpSN, 20);
          for (int k = 0; k < 10; k++) {
            char t = tmpSN[k * 2 + 1];
            tmpSN[k * 2 + 1] = tmpSN[k * 2];
            tmpSN[k * 2] = t;
          }
          for (int k = 0; k < 20; k++) {
            if (tmpSN[k] < 0x21 || tmpSN[k] > 0x7e) {
              tmpSN[k] = '0';
            }
          }
          auto esn = string(tmpSN, 20);

          char tmp2[20];
          resp->GetBytes(12, tmp2, 1);
          lqi = tmp2[0];
          SPDLOG_INFO("auto search:{0}-esn:{1},lqi:{2}", portName, esn, lqi);
          std::shared_ptr<ZigbeeNode> zigNode = std::make_shared<ZigbeeNode>(
              0, nextZigbeeAddr, esn, devName, portName);

          zigNode->SetLQI(lqi);
          {
            std::unique_lock<mutex> lk(mtxNodeList);
            nodeList.push_back(zigNode);
          }
          if (nodeCallback != nullptr) {
            nodeCallback(zigNode, 1);  // node add
          }
          // SPDLOG_INFO("auto search:{0}-{1}", portName, "start sample");
          // char settings[] = {0x00, 0x01};
          // auto req = SetAsync(nextZigbeeAddr, 0x10, 0x0010, 1, settings, 2);

          // resp = req->Wait(500);
          // if (resp == nullptr) {
          //   continue;
          // }
          nextZigbeeAddr++;
          nextZigbeeId++;
          if (nextZigbeeAddr >= 255) {  // addr >=255 finish search
            break;
          }

        }  // search finish

        for (int i = 0; i < 10; i++) {
          SPDLOG_INFO("auto search:{0}-{1}", portName,
                      "switch to work channel");
          args[0] = 0xd1;
          args[1] =
              cfgZig.GetZigbeeChannel(portName);  // switch to work channel

          auto resp = QueryZigbee(1, args, 2);

          if (resp == nullptr) {
            std::this_thread::sleep_for(1s);
            continue;
          }

          SPDLOG_INFO("auto search:{0}-{1}", portName, "switch to work panid");
          args[0] = 0xdb;
          auto wPANID =
              cfgZig.GetZigbeePanID(portName);  // switch to work channel
          args[1] = (wPANID >> 8) & 0xff;
          args[2] = (wPANID >> 0) & 0xff;
          resp = QueryZigbee(1, args, 3);

          if (resp == nullptr) {
            std::this_thread::sleep_for(1s);
            continue;
          }

          break;
        }
        if (zigState == ZigbeeSearch) {
          zigState = ZigbeeWork;
        }
      } break;
    }
  }
}

int ZigbeeChannel::ModuleState() { return moduleState; }
json ZigbeeChannel::JsonZigbee() {
  json js;
  js["error_msg"] = "OK";
  js["error_code"] = "00";
  int sMode = (zigState == ZigbeeSearch) ? 1 : 0;
  js["status"] = sMode;
  js["port"] = portName;
  if (sMode) {
    auto& cfgZig = ConfigZigbee::GetInstance();
    int search_time = cfgZig.GetRemoteAutoTime(portName) * 60;
    time_t tmNow = std::time(nullptr);
    if (tmStart < 100) {
      js["left_time"] = search_time;
    } else {
      js["left_time"] = search_time - std::abs(tmNow - tmStart);
    }

    auto jsNodes = json::array();
    {
      std::unique_lock<mutex> lk(mtxNodeList);
      for (auto node : nodeList) {
        jsNodes.push_back(node->ToJson());
      }
    }

    js["nodes"] = jsNodes;
  } else {
    js["left_time"] = 0;
  }
  return js;
}
int ZigbeeChannel::AutoSearch(int addr, string& devName, int id) {
  if (addr <= 0) {
    zigState = ZigbeeParam;
  } else {
    if (zigState != ZigbeeSearch) {
      std::unique_lock<mutex> lk(mtxNodeList);
      nodeList.clear();
      tmStart = 0;
      if (addr >= 1 & addr < 255) {
        zigState = ZigbeeSearch;

        nextZigbeeAddr = addr;
        nextZigbeeName = devName;
        nextZigbeeId = id;
      }
    }
  }

  return 0;
}

void ZigbeeChannel::AddCallback(int addr, weak_ptr<Transaction> tran) {
  if (addr >= 0 && addr < MaxStripNum) {
    trans[addr] = tran;
  }
}

int ZigbeeChannel::AddResp(shared_ptr<Response> r) {
  std::unique_lock<mutex> lk(mtxResp);
  if (lstResp.size() > 512) {
    lstResp.pop_front();
  }
  lstResp.push_back(r);

  // cvResp.notify_all();
  return 0;
}
shared_ptr<Response> ZigbeeChannel::GetResp() {
  std::unique_lock<mutex> lk(mtxResp);
  // cvResp.wait_for(lk, 500ms, [this] { return lstResp.empty() == false; });

  shared_ptr<Response> resp = nullptr;
  if (!lstResp.empty()) {
    resp = lstResp.front();
    lstResp.pop_front();
  }

  return resp;
}

}  // namespace transfer
}  // namespace xassets