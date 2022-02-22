#include "modbus_service.h"

#include <AlarmManager.h>
#include <ConfigGroup.h>
#include <ConfigSystem.h>
#include <G3000Manager.h>
#include <GroupManager.h>
#include <Monitor/MetricManager.h>
#include <XbatDefine.h>
#include <arpa/inet.h>
#include <csvparser.h>
#include <netdb.h>
#include <spdlog/spdlog.h>
#include <sys/socket.h>

#include <thread>

#include "spdlog/fmt/bin_to_hex.h"

using namespace std;
using defer = std::shared_ptr<void>;

namespace Xbat {
namespace XNorth {
// 04功能码支持的寄存器信息
const int GATEWAY_REG_START = 40000;          //网关寄存器开始地址
const int GROUP_REG_START = 40020;            //分组寄存器开始地址
const int GROUP_REG_END = 40212;              //分组寄存器结束地址
const int BAT_REG_START = 40400;              //电池寄存器开始地址
const int BAT_REG_END = 51520;                //电池寄存器结束地址
const int GROUP_THRESHOLD_REG_START = 60020;  //告警门限设置起始地址
const int GROUP_THRESHOLD_REG_END = 60500;    //告警门限设置结束地址

const int PER_BAT_REG_COUNT = 18;              //每个电池的信息，需要的寄存器个数
const int PER_GRP_REG_COUNT = 12;              //每个电池组的组信息，所需的寄存器个数
const int PER_GROUP_THRESHOLD_REG_COUNT = 30;  //每个组告警设置

ModbusService::ModbusService(int port, int byteModel) {
  protocol_ = N_Modbus_TCP;
  byteModel_ = byteModel;
  ctx_ = nullptr;
  bThreadRunning_ = true;
  port_ = port;
  lastNorthTime_ = 0;
  checkWhiteList_ = 0;
}

ModbusService::ModbusService(int addr, std::string com, int baudrate, std::string dataFormat, int byteModel) {
  protocol_ = N_Modbus_RTU;
  byteModel_ = byteModel;
  ctx_ = nullptr;
  bThreadRunning_ = true;
  com_ = com;
  m_addr = addr;
  baudrate_ = baudrate;
  lastNorthTime_ = 0;
  checkWhiteList_ = 0;
  port_ = -1;
}

ModbusService::~ModbusService() {}

int ModbusService::Start() {
  SPDLOG_ERROR("{0} Start", protocol_.c_str());
  InitMobusRegister();
  if (protocol_ == N_Modbus_TCP) {
    socket_ = -1;
    ctx_ = modbus_new_tcp("0.0.0.0", port_);
    socket_ = modbus_tcp_listen(ctx_, 3);
    if (socket_ < 0 || ctx_ == nullptr) {
      SPDLOG_ERROR("modbus_tcp_listen error, port:{0}", port_);
      return -1;
    }

    auto acpHandler = [&]() { this->TcpAccept(); };
    thread th(acpHandler);
    th.detach();
  } else if (protocol_ == N_Modbus_RTU) {
    ctx_ = modbus_new_rtu(com_.c_str(), baudrate_, 'N', 8, 1);
    modbus_set_slave(ctx_, m_addr);
    int rc = modbus_connect(ctx_);
    if (rc == -1) {
      SPDLOG_ERROR("Unable to open com {0}", com_.c_str());
      modbus_free(ctx_);
      return -2;
    }
    auto recHandler = [&](modbus_t *ctx) { this->ReceiveData(ctx, ""); };
    std::thread th(recHandler, ctx_);
    th.detach();
  }

  SPDLOG_INFO("InitModbus successed, protocol:{0} ", protocol_.c_str());
  return 0;
}

int ModbusService::Stop() {
  SPDLOG_ERROR("~ModbusService start.");
  bThreadRunning_ = false;
  //停止线程
  for (int i = 0; i < 30; i++) {
    std::this_thread::sleep_for(100ms);
    if (threadRunning_.load() <= 0) {
      break;
    }
  }
  //关闭socket
  if (protocol_ == N_Modbus_TCP) {
    if (socket_ != -1) {
      close(socket_);
    }
  }

  //释放
  if (protocol_ == N_Modbus_RTU) {
    modbus_close(ctx_);
  }

  modbus_free(ctx_);

  ctx_ = nullptr;
  SPDLOG_ERROR("~ModbusService end.");

  return 0;
}

void ModbusService::InitMobusRegister() {
  auto addMetric = [&](string id, int addr, E_POIT_TYPE value_type, string value) {
    ModbusPoit mp;
    mp.resource_id = id;
    mp.type = value_type;
    mp.staticValue = value;

    metricMap_[addr] = mp;
  };

  string fPath = "/xbrother/app/xbat/Config/modbus.csv";
  if (access(fPath.c_str(), F_OK) == 0 && LoadCsv(fPath)) {
    SPDLOG_INFO("Load modbus.csv success.");
    return;
  }

  int addr = 1;
  //添加网关测点
  string gStr = to_string(XBAT_MAX_GROUP_NUM + 1);
  addMetric("0_" + gStr + "_1_1_0", addr, E_FLOAT, "");
  addr += 2;                                               //电池容量
  addMetric("0_" + gStr + "_1_2_0", addr++, E_INT16, "");  //剩余时间
  addMetric("0_" + gStr + "_2_1_0", addr++, E_INT16,
            "");  //电池巡检仪故障 0:正常 1:故障
  addMetric("0_" + gStr + "_2_2_0", addr++, E_INT16,
            "");  //继电器状态 0:断开 1:闭合
  addMetric("0_" + gStr + "_1_3_0", addr, E_FLOAT, "");
  addr += 2;  //环境温度1
  addMetric("0_" + gStr + "_1_4_0", addr, E_FLOAT, "");
  addr += 2;  //环境温度1

  //添加组测点
  for (int i = 1; i <= XBAT_MAX_GROUP_NUM; i++) {
    gStr = "0_" + to_string(i);
    addMetric(gStr, addr++, E_INT16, to_string(i));   //组号
    addMetric(gStr + "_1_0_1", addr++, E_INT16, "");  //内阻模块数量
    addMetric(gStr + "_1_0_2", addr, E_FLOAT, "");
    addr += 2;  //组电压
    addMetric(gStr + "_1_0_3", addr, E_FLOAT, "");
    addr += 2;  //组电流
    addMetric(gStr + "_1_0_4", addr, E_FLOAT, "");
    addr += 2;                                        //剩余容量
    addMetric(gStr + "_1_0_5", addr++, E_INT16, "");  //剩余时间
    addMetric(gStr + "_2_0_1", addr++, E_INT16,
              "");  //充电电流过高 0:正常 1:报警
    addMetric(gStr + "_2_0_2", addr++, E_INT16,
              "");                                    //放电电流过高 0:正常 1:报警
    addMetric(gStr + "_2_0_3", addr++, E_INT16, "");  //电压不均 0:正常 1:报警
    addMetric(gStr + "_2_0_4", addr++, E_INT16, "");  //内阻不均 0:正常 1:报警

    //添加电池模块测点
    for (int j = 1; j <= XBAT_MAX_BAT_NUM; j++) {
      addMetric(gStr + "_1_" + to_string(j) + "_1", addr, E_FLOAT, "");
      addr += 2;  //电压
      addMetric(gStr + "_1_" + to_string(j) + "_2", addr, E_FLOAT, "");
      addr += 2;  //内阻
      addMetric(gStr + "_1_" + to_string(j) + "_3", addr, E_FLOAT, "");
      addr += 2;  //温度
    }
  }
}

bool ModbusService::LoadCsv(string fpath) {
  std::vector<string> vctResult;
  CsvParser *csvparser = CsvParser_new(fpath.c_str(), ",", 1);
  if (csvparser == nullptr) {
    return false;
  }
  const CsvRow *header = CsvParser_getHeader(csvparser);
  if (header == NULL) {
    SPDLOG_ERROR("LoadCsv error:{0}", CsvParser_getErrorMessage(csvparser));
    CsvParser_destroy(csvparser);
    return false;
  }

  CsvParser_getFields(header);
  CsvRow *row;
  while ((row = CsvParser_getRow(csvparser))) {
    const char **rowFields = CsvParser_getFields(row);  //测点ID,寄存器号,数据类型,默认值
    if (rowFields == nullptr) {
      CsvParser_destroy_row(row);
      break;
    }
    auto checkData = [&](const char *c, string &s) {
      if (c == nullptr) {
        return false;
      }
      s = c;
      return true;
    };

    //添加单节电池状态表
    string resource_id = "";
    if (!checkData(rowFields[0], resource_id)) break;
    if (resource_id.size() == 0) {
      CsvParser_destroy_row(row);
      continue;
    }

    string addr = "";
    if (!checkData(rowFields[1], addr)) break;
    string value_type = "";
    if (!checkData(rowFields[2], value_type)) break;
    string poit_value = "";
    if (!checkData(rowFields[3], poit_value)) break;

    ModbusPoit mp;
    mp.resource_id = resource_id;
    if (value_type == "float") {
      mp.type = E_FLOAT;
    } else {
      mp.type = E_INT16;
    }
    mp.staticValue = poit_value;
    metricMap_[atoi(addr.c_str())] = mp;

    CsvParser_destroy_row(row);
  }
  CsvParser_destroy(csvparser);
  return true;
}

void ModbusService::TcpAccept() {
  threadRunning_++;
  defer _(nullptr, std::bind([&] { threadRunning_--; }));
  while (bThreadRunning_) {
    if (ctx_ == nullptr) {
      break;
    }

    int s = modbus_tcp_accept(ctx_, &socket_);
    if (!bThreadRunning_) {
      break;
    }
    if (s != -1) {
      //获取对方ip，检查是否符合白名单
      struct sockaddr client;
      string ip = "";
      socklen_t len = sizeof(client);
      if (getpeername(s, (sockaddr *)&client, &len) == 0) {
        struct sockaddr_in *sin = (struct sockaddr_in *)(&client);
        char addr_buff[INET_ADDRSTRLEN] = {0};
        void *temp = &(sin->sin_addr);
        if (inet_ntop(AF_INET, temp, addr_buff, INET_ADDRSTRLEN) != nullptr) {
          ip = addr_buff;
        }
      }

      if (ip != "" && Xbat::Config::ConfigSystem::GetInstance().CheckHostIp(ip) == 0) {
        auto recHandler = [&](modbus_t *ctx, string sip) { this->ReceiveData(ctx, sip); };
        thread th(recHandler, ctx_, ip);
        th.detach();
      } else {
        shutdown(s, SHUT_RDWR);
        close(s);  //注意查看句柄释放
      }
    }
    this_thread::sleep_for(50ms);
  }
}

void ModbusService::ReceiveData(modbus_t *ctx, string ip) {
  threadRunning_++;
  defer _(nullptr, std::bind([&] { threadRunning_--; }));

  modbus_t mCtx = *ctx;
  SPDLOG_INFO("ModbusService ReceiveData thread start, s={0}", mCtx.s);

  int rc;
  uint8_t buff[260];
  uint8_t rsp[260];

  while (bThreadRunning_) {
    if (port_ > 0 && checkWhiteList_ < threadRunning_ - 1 && ip != "") {  // TODO
      if (Xbat::Config::ConfigSystem::GetInstance().CheckHostIp(ip) != 0) {
        break;
      }
    }
    do {
      rc = modbus_receive(&mCtx, buff);
      /* Filtered queries return 0 */
    } while (rc == 0 && bThreadRunning_);
    lastNorthTime_ = std::time(nullptr);

    if (!bThreadRunning_) {
      break;
    }
    if (rc == -1 && errno != EMBBADCRC) {
      if (protocol_ == N_Modbus_TCP) {
        break;
      } else {
        continue;
      }
    }
    if (rc > 0 && spdlog::default_logger()->level() <= spdlog::level::trace) {
      std::array<char, 256> rh;
      std::memcpy(rh.data(), buff, rc);
      SPDLOG_TRACE("ModbusService s={0} rec data {1:n}", mCtx.s, spdlog::to_hex(std::begin(rh), std::begin(rh) + rc));
    }

    //处理接收到的数据并返回
    int rLen = ModbusReply(buff, rc, rsp);
    if (rLen) {
      if (protocol_ == N_Modbus_RTU) {
        write(mCtx.s, rsp, rLen);
      } else {
        send(mCtx.s, (const char *)rsp, rLen, MSG_NOSIGNAL);
      }
    }

    if (rLen > 0 && spdlog::default_logger()->level() <= spdlog::level::trace) {
      std::array<char, 520> rh;
      std::memcpy(rh.data(), rsp, rLen);
      SPDLOG_TRACE("ModbusService s={0} send data {1:n}", mCtx.s,
                   spdlog::to_hex(std::begin(rh), std::begin(rh) + rLen));
    }
    //发送完毕后等5ms
    this_thread::sleep_for(5ms);
  }
  shutdown(mCtx.s, SHUT_RDWR);
  close(mCtx.s);
  SPDLOG_INFO("ModbusService ReceiveData thread end, s={0}", mCtx.s);
}

int ModbusService::ModbusReply(const uint8_t *req, int req_length, uint8_t *rsp) {
  if (ctx_ == nullptr) {
    return 0;
  }
  auto &mMng = MetricManager::GetInstance();
  int rsp_length = 0;
  sft_t sft;

  int offset = modbus_get_header_length(ctx_);
  int slave = req[offset - 1];
  int function = req[offset];
  uint16_t address = (req[offset + 1] << 8) + req[offset + 2];

  sft.slave = slave;
  sft.function = function;
  sft.t_id = ctx_->backend->prepare_response_tid(req, &req_length);

  if (protocol_ == N_Modbus_RTU && slave == MODBUS_BROADCAST_ADDRESS) {
    return 0;  //广播且不是本地址数据，不做处理
  }
  SPDLOG_DEBUG("ModbusReply fun:{0}  address:{1}", function, address);
  /* Data are flushed on illegal number of values errors. */
  switch (function) {
    case MODBUS_FC_READ_HOLDING_REGISTERS: {
      const char *const name = function == 0x04 ? "read_input_registers" : "read_registers";
      int nb = (req[offset + 3] << 8) + req[offset + 4];  //取寄存器数量
      if (nb < 1 || MODBUS_MAX_READ_REGISTERS < nb) {
        rsp_length = responseException(&sft, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, rsp, TRUE);
      } else {
        rsp_length = ctx_->backend->build_response_basis(&sft, rsp);
        rsp[rsp_length++] = nb << 1;
        for (int i = address; i < address + nb;) {
          bool isFloat = false;
          int iv = -9999;
          float fv = INIT_DATA_VALUE;
          auto mp = metricMap_.find(i);
          if (mp != metricMap_.end()) {
            if (mp->second.staticValue.size() > 0) {  //表格中默认值
              iv = atoi(mp->second.staticValue.c_str());
            } else {  //查找对应测点值
              auto mt = mMng.GetMetric(mp->second.resource_id);
              if (mt) {
                if (mp->second.type == E_FLOAT) {
                  fv = mt->ValueFloat();
                  isFloat = true;
                } else {
                  iv = mt->ValueInt();
                }
              }
            }
          }

          if (isFloat) {
            uint16_t ut[2];
            int len = sizeof(uint16_t) * 2;
            switch (byteModel_) {
              case 0:
                modbus_set_float_abcd(fv, ut);
                break;
              case 1:
                modbus_set_float_badc(fv, ut);
                break;
              case 2:
                modbus_set_float_cdab(fv, ut);
                break;
              case 3:
              default:
                modbus_set_float_dcba(fv, ut);
                break;
            }
            memcpy((void *)(rsp + rsp_length), ut, len);
            rsp_length += len;
            i += 2;
          } else {
            rsp[rsp_length++] = iv >> 8;
            rsp[rsp_length++] = iv & 0xFF;
            i++;
          }
        }
      }
    } break;
    case MODBUS_FC_READ_INPUT_REGISTERS: {
      const char *const name = function == 0x04 ? "read_input_registers" : "read_registers";
      int nb = (req[offset + 3] << 8) + req[offset + 4];  //取寄存器数量
      if (nb < 1 || MODBUS_MAX_READ_REGISTERS < nb) {
        rsp_length = responseException(&sft, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, rsp, TRUE);
      } else {
        rsp_length = ctx_->backend->build_response_basis(&sft, rsp);
        rsp[rsp_length++] = nb << 1;
        //需要查找电池信息并回包
        float fv = INIT_DATA_VALUE;
        int i16v = 0;  //作为标记告警信息的变量，初始化为0,标记过程使用或 | 运算
        int i32v = -INIT_DATA_VALUE;
        bool isFloat = false;
        bool isI16 = false;
        bool isI32 = false;
        bool isSave = false;

        int alarm = 0;
        int alarm_flag = 0;
        int bPort = 0;
        int bAddr = 0;
        //电池测点地址范围
        if (address >= GATEWAY_REG_START && address < GROUP_REG_START) {
          SPDLOG_DEBUG("gateway read address:{0}  nb:{1} ", address, nb);

          auto env_d = Xbat::G3000Manager::GetInstance().GetEnvData();
          //获取剩余容量，代码来自 G3000Manager
          float capacity = -99999.0f;
          int bat_count = 0;
          for (int groupIndex = 0; groupIndex < XBAT_MAX_GROUP_NUM; groupIndex++) {
            auto group = GroupManager::GetInstance().GetGroup(groupIndex);
            if (group != nullptr) {
              auto data = group->GetGroupData();
              int remainVolume = std::get<4>(data);
              SPDLOG_DEBUG("gateway read remainV:{0}  ", remainVolume);
              bat_count += std::get<0>(data);
              if (remainVolume >= 0) {
                if (capacity < 0 || capacity > remainVolume) {
                  capacity = remainVolume;
                }
              }
            }
          }
          //剩余时间
          int iTime = -9999;
          for (int groupIndex = 0; groupIndex < XBAT_MAX_GROUP_NUM; groupIndex++) {
            auto group = GroupManager::GetInstance().GetGroup(groupIndex);
            if (group != nullptr) {
              auto data = group->GetGroupData();
              auto status = std::get<3>(data);
              int remainTime = std::get<5>(data);

              if (status == GROUP_DISCHARGE && remainTime >= 0 && (iTime < 0 || iTime > remainTime)) {
                iTime = remainTime;
              }
            }
          }
          SPDLOG_DEBUG("gateway bat_count:{0}  rTime:{1}  cap:{2} ", bat_count, iTime, capacity);

          for (int i = address; i < address + nb;) {
            int regIdx = i - GATEWAY_REG_START;
            SPDLOG_DEBUG("gateway read address:{0}  regIdx:{1} ", i, regIdx);

            switch (regIdx) {
              case 0:  //版本号
                i16v = 31;
                isI16 = true;
                i += 1;
                break;
              case 1:  //电池容量
                fv = capacity;
                isFloat = true;
                i += 2;
                break;
              case 3:  //电池个数
                i16v = bat_count;
                isI16 = true;
                i += 1;
                break;
              case 4:  //剩余时间
                i16v = iTime;
                isI16 = true;
                i += 1;
                break;
              case 5:  //电池巡检仪故障
                i16v = AlarmManager::GetInstance().GetAlarmSize() > 0 ? 1 : 0;
                ;
                isI16 = true;
                i += 1;
                break;
              case 6:  //继电器状态
                i16v = G3000Manager::GetInstance().GetRelayStatus();
                isI16 = true;
                i += 1;
                break;
              case 7:  //环境温度1
                fv = std::get<0>(env_d);
                i += 2;
                isFloat = true;
                break;
              case 9:  //环境温度2
                fv = std::get<1>(env_d);
                i += 2;
                isFloat = true;
                break;
              default:
                isSave = true;
                i += 1;  //当前寄存器错误，直接退出循环
                break;
            }
            if (isSave) {
              rsp[rsp_length++] = 0x00;
              rsp[rsp_length++] = 0x00;
              isSave = false;
            }
            if (true == isI32) {
              rsp[rsp_length++] = (i32v >> 24) & 0xFF;
              rsp[rsp_length++] = (i32v >> 16) & 0xFF;
              rsp[rsp_length++] = (i32v >> 8) & 0xFF;
              rsp[rsp_length++] = i32v & 0xFF;
              isI32 = false;
            }
            if (true == isI16) {
              rsp[rsp_length++] = (i16v >> 8) & 0xFF;
              rsp[rsp_length++] = i16v & 0xFF;
              isI16 = false;
            }
            if (isFloat) {
              uint16_t ut[2];
              int len = sizeof(uint16_t) * 2;
              switch (byteModel_) {
                case 0:
                  modbus_set_float_abcd(fv, ut);
                  break;
                case 1:
                  modbus_set_float_badc(fv, ut);
                  break;
                case 2:
                  modbus_set_float_cdab(fv, ut);
                  break;
                case 3:
                default:
                  modbus_set_float_dcba(fv, ut);
                  break;
              }
              memcpy((void *)(rsp + rsp_length), ut, len);
              rsp_length += len;
              isFloat = false;
            }
          }
        } else if (address >= BAT_REG_START && address < BAT_REG_END) {
          SPDLOG_DEBUG("battery read address:{0}  nb:{1} ", address, nb);
          int curBat = -1;
          int bPort = -1;
          int bAddr = -1;
          tuple<float, float, float, int, int, bool> mData;
          tuple<float, int, int> rData;
          tuple<float, float, float, int, int, bool> mDataInit(-9999.0, -9999.0, -9999.0, 0, 0, 0);
          tuple<float, int, int> rDataInit(-9999.0, 0, 0);
          int batStartIndex = 0;
          for (int i = address; i < address + nb;) {
            int batIdx = (i - BAT_REG_START) / PER_BAT_REG_COUNT;
            if (curBat != batIdx) {
              auto bat = GroupManager::GetInstance().FindBatteryByIdx(batIdx);
              if (nullptr == bat) {
                mData = mDataInit;
                rData = rDataInit;
                bPort = -1;
                bAddr = -1;
              } else {
                mData = bat->GetMeasureData();
                rData = bat->GetRemainData();
                bPort = bat->GetPort();
                bAddr = bat->GetAddr();
                SPDLOG_DEBUG("battery read  bat_index:{0}  v:{1}  t:{2}  r:{3} ", batIdx, std::get<0>(mData),
                             std::get<1>(mData), std::get<2>(mData));
                SPDLOG_DEBUG("battery read  bat_index:{0}  rv:{1}  rt:{2}  soh:{3} ", batIdx, std::get<0>(rData),
                             std::get<1>(rData), std::get<2>(rData));
              }

              curBat = batIdx;
            }

            int regIdx = i - BAT_REG_START - batIdx * PER_BAT_REG_COUNT;
            SPDLOG_DEBUG("battery read address:{0}  bat_index:{1} regIdx:{2} ", i, batIdx, regIdx);
            switch (regIdx) {
              case 0:  //电压测量时间
              case 8:  //温度测量时间
                i32v = std::get<3>(mData);
                isI32 = true;
                i += 2;
                break;
              case 2:  //电压
                fv = std::get<0>(mData);
                i += 2;
                isFloat = true;
                break;
              case 4:  //内阻测量时间
                fv = std::get<4>(mData);
                i += 2;
                isFloat = true;
                break;
              case 6:  //内阻
                fv = std::get<2>(mData);
                i += 2;
                isFloat = true;
                break;
              case 10:  //温度
                fv = std::get<1>(mData);
                i += 2;
                isFloat = true;
                break;
              case 12:  //剩余容量
                fv = std::get<0>(rData);
                i += 2;
                isFloat = true;
                break;
              case 14:  // soh
                i16v = std::get<2>(rData);
                i += 1;
                isI16 = true;
                break;
              case 15:  //电池告警状态
                i16v = 0;
                alarm = 0;
                //电压告警和并，0 1 2 3 4
                //浮充电压上下限
                alarm = AlarmManager::GetInstance().GetAlarmSize(bPort, bAddr, ALARM_V_FC_TOO_LARGE);
                alarm_flag = (0 == alarm) ? 0 : 1;
                i16v = i16v | alarm_flag;
                alarm = AlarmManager::GetInstance().GetAlarmSize(bPort, bAddr, ALARM_V_FC_TOO_SMALL);
                alarm_flag = (0 == alarm) ? 0 : 1;
                i16v = i16v | (alarm_flag << 1);
                //均充电压上限，置3
                alarm = AlarmManager::GetInstance().GetAlarmSize(bPort, bAddr, ALARM_V_CHARGE_TOO_LARGE);
                alarm_flag = (0 == alarm) ? 0 : 1;
                i16v = i16v | alarm_flag;
                i16v = i16v | (alarm_flag << 1);
                //放电电压下限，置4
                alarm = AlarmManager::GetInstance().GetAlarmSize(bPort, bAddr, ALARM_V_DISCHARGE_TOO_SMALL);
                alarm_flag = (0 == alarm) ? 0 : 1;
                i16v = i16v | (alarm_flag << 2);
                //温度上下限
                alarm = AlarmManager::GetInstance().GetAlarmSize(bPort, bAddr, ALARM_T_BATTERY_TOO_LARGE);
                alarm_flag = (0 == alarm) ? 0 : 1;
                i16v = i16v | (alarm_flag << 3);
                alarm = AlarmManager::GetInstance().GetAlarmSize(bPort, bAddr, ALARM_T_BATTERY_TOO_SMALL);
                alarm_flag = (0 == alarm) ? 0 : 1;
                i16v = i16v | (alarm_flag << 4);
                //温度变化率
                alarm = AlarmManager::GetInstance().GetAlarmSize(bPort, bAddr, ALARM_T_CHARGE_TOO_LARGE);
                alarm_flag = (0 == alarm) ? 0 : 1;
                i16v = i16v | (alarm_flag << 6);
                //内阻变化率
                alarm = AlarmManager::GetInstance().GetAlarmSize(bPort, bAddr, ALARM_R_CHANGE_TOO_LARGE);
                alarm_flag = (0 == alarm) ? 0 : 1;
                i16v = i16v | (alarm_flag << 7);
                //电压均衡度
                alarm = AlarmManager::GetInstance().GetAlarmSize(bPort, bAddr, ALARM_V_EQUILIBRIUM_TOO_LARGE);
                alarm_flag = (0 == alarm) ? 0 : 1;
                i16v = i16v | (alarm_flag << 8);
                //内阻均衡度
                alarm = AlarmManager::GetInstance().GetAlarmSize(bPort, bAddr, ALARM_R_EQUILIBRIUM_TOO_LARGE);
                alarm_flag = (0 == alarm) ? 0 : 1;
                i16v = i16v | (alarm_flag << 9);
                i += 1;
                isI16 = true;
                break;
              default:
                isSave = true;
                i += 1;  //当前寄存器错误，直接退出循环
                break;
            }
            if (isSave) {
              rsp[rsp_length++] = 0x00;
              rsp[rsp_length++] = 0x00;
              isSave = false;
            }
            if (true == isI32) {
              rsp[rsp_length++] = (i32v >> 24) & 0xFF;
              rsp[rsp_length++] = (i32v >> 16) & 0xFF;
              rsp[rsp_length++] = (i32v >> 8) & 0xFF;
              rsp[rsp_length++] = i32v & 0xFF;
              isI32 = false;
            }
            if (true == isI16) {
              rsp[rsp_length++] = (i16v >> 8) & 0xFF;
              rsp[rsp_length++] = i16v & 0xFF;
              isI16 = false;
            }
            if (isFloat) {
              uint16_t ut[2];
              int len = sizeof(uint16_t) * 2;
              switch (byteModel_) {
                case 0:
                  modbus_set_float_abcd(fv, ut);
                  break;
                case 1:
                  modbus_set_float_badc(fv, ut);
                  break;
                case 2:
                  modbus_set_float_cdab(fv, ut);
                  break;
                case 3:
                default:
                  modbus_set_float_dcba(fv, ut);
                  break;
              }
              memcpy((void *)(rsp + rsp_length), ut, len);
              rsp_length += len;
              isFloat = false;
            }
          }
        } else if (address >= GROUP_REG_START && address < GROUP_REG_END) {  //电池组
          int curGroup = -1;
          tuple<int, float, float, int, int, int> gData;
          tuple<int, float, float, int, int, int> gAlarm;
          tuple<int, float, float, int, int, int> gDataInit(0, -9999.0, -9999.0, 0, 0, 0);
          tuple<int, float, float, int, int, int> gAlarmInit(0, 0, 0, 0, 0, 0);
          int batStartIndex = 0;
          for (int i = address; i < address + nb;) {
            //  add - 组寄存器起始地址 / 组寄存器个数
            int gIdx = (i - GROUP_REG_START) / PER_GRP_REG_COUNT;

            if (curGroup != gIdx) {
              auto grp = GroupManager::GetInstance().GetGroup(gIdx);
              if (nullptr != grp) {
                //获取组相关数据（内阻模块数量，组电流，组电压，充放电状态，剩余容量，剩余时间）
                gData = grp->GetGroupData();
                //充电电流过高、放电电流过高、电压不均、内阻不均 组压上限 组压下限
                gAlarm = grp->GetAlarmData();
                batStartIndex = grp->GetStartBat();
              } else {
                gData = gDataInit;
                gAlarm = gAlarmInit;
                batStartIndex = 0;
              }
              curGroup = gIdx;
            }

            int regIdx = i - GROUP_REG_START - gIdx * PER_GRP_REG_COUNT;
            SPDLOG_DEBUG("group read group_index:{0}  regIdx:{1} ", gIdx, regIdx);
            switch (regIdx) {
              case 0:  //分组开始电池号，暂不u处理
                i16v = batStartIndex;
                isI16 = true;
                i += 1;
                break;
              case 1:  //分组内的电池数量
                i16v = std::get<0>(gData);
                isI16 = true;
                i += 1;
                break;
              case 2:  //组电压
                fv = std::get<2>(gData);
                isFloat = true;
                i += 2;
                break;
              case 4:  //组电流
                fv = std::get<1>(gData);
                i += 2;
                isFloat = true;
                break;
              case 6:  //分组剩余容量
                i32v = std::get<4>(gData);
                i += 2;
                isI32 = true;
                break;
              case 8:  //分组剩余时间
                i16v = std::get<5>(gData);
                i += 1;
                isI16 = true;
                break;
              case 9:  //分组告警状态
                i16v = 0;
                //电压上限 电压下限 充电电流高 放电电流高 电压不均 内组不均
                alarm = std::get<4>(gAlarm);
                alarm_flag = (0 == alarm) ? 0 : 1;
                i16v = i16v | alarm_flag;

                alarm = std::get<5>(gAlarm);
                alarm_flag = (0 == alarm) ? 0 : 1;
                i16v = i16v | (alarm_flag << 1);

                alarm = std::get<0>(gAlarm);
                alarm_flag = (0 == alarm) ? 0 : 1;
                i16v = i16v | (alarm_flag << 2);

                alarm = std::get<1>(gAlarm);
                alarm_flag = (0 == alarm) ? 0 : 1;
                i16v = i16v | (alarm_flag << 3);

                alarm = std::get<2>(gAlarm);
                alarm_flag = (0 == alarm) ? 0 : 1;
                i16v = i16v | (alarm_flag << 4);

                alarm = std::get<3>(gAlarm);
                alarm_flag = (0 == alarm) ? 0 : 1;
                i16v = i16v | (alarm_flag << 5);

                i += 1;
                isI16 = true;
                break;
              default:
                isSave = true;
                i += 1;  //当前寄存器错误，直接退出循环
                break;
            }
            if (isSave) {
              rsp[rsp_length++] = 0x00;
              rsp[rsp_length++] = 0x00;
              isSave = false;
            }
            if (true == isI32) {
              rsp[rsp_length++] = (i32v >> 24) & 0xFF;
              rsp[rsp_length++] = (i32v >> 16) & 0xFF;
              rsp[rsp_length++] = (i32v >> 8) & 0xFF;
              rsp[rsp_length++] = i32v & 0xFF;
              isI32 = false;
            }
            if (true == isI16) {
              rsp[rsp_length++] = (i16v >> 8) & 0xFF;
              rsp[rsp_length++] = i16v & 0xFF;
              isI16 = false;
            }
            if (isFloat) {
              uint16_t ut[2];
              int len = sizeof(uint16_t) * 2;
              switch (byteModel_) {
                case 0:
                  modbus_set_float_abcd(fv, ut);
                  break;
                case 1:
                  modbus_set_float_badc(fv, ut);
                  break;
                case 2:
                  modbus_set_float_cdab(fv, ut);
                  break;
                case 3:
                default:
                  modbus_set_float_dcba(fv, ut);
                  break;
              }
              memcpy((void *)(rsp + rsp_length), ut, len);
              rsp_length += len;
              isFloat = false;
            }
          }
        } else if (address >= GROUP_THRESHOLD_REG_START && address < GROUP_THRESHOLD_REG_END) {
          int curGrp = -1;
          Xbat::Config::GroupThreshold g_threshold;

          for (int i = address; i < address + nb;) {
            //  add - 组寄存器起始地址 / 组寄存器个数，从0开始
            int gIdx = (i - GROUP_THRESHOLD_REG_START) / PER_GROUP_THRESHOLD_REG_COUNT;
            if (curGrp != gIdx) {
              g_threshold = Xbat::Config::ConfigGroup::GetInstance().GetGroupThreshold(gIdx);
              SPDLOG_DEBUG(
                  "group threshold read from config group_index:{0}  v_min:{1}  v_max:{2}  v_fc_min:{3}  v_fc_max{4} ",
                  gIdx, g_threshold.max_vol, g_threshold.min_vol, g_threshold.max_fc_vol, g_threshold.min_fc_vol);
              curGrp = gIdx;
            }

            int regIdx = i - GROUP_THRESHOLD_REG_START - gIdx * PER_GROUP_THRESHOLD_REG_COUNT;
            switch (regIdx) {
              case 0:  //组电压上限
                fv = g_threshold.max_vol;
                i += 2;
                break;
              case 2:  //组电压下限
                fv = g_threshold.min_vol;
                i += 2;
                break;
              case 4:  //浮充上限
                fv = g_threshold.max_fc_vol;
                i += 2;
                break;
              case 6:  //浮充下限
                fv = g_threshold.min_fc_vol;
                i += 2;
                break;
              case 8:  //均充电压上限
                fv = g_threshold.max_c_vol;
                i += 2;
                break;
              case 10:  //放电电压下限
                fv = g_threshold.min_dc_vol;
                i += 2;
                break;
              case 12:  //电压均衡度门限
                fv = g_threshold.max_equ_vol;
                i += 2;
                break;
              case 14:  //温度上限
                fv = g_threshold.max_temp;
                i += 2;
                break;
              case 16:  //温度下限
                fv = g_threshold.min_temp;
                i += 2;
                break;
              case 18:  //充电电流上限
                fv = g_threshold.max_c_cur;
                i += 2;
                break;
              case 20:  //放电电流上限
                fv = g_threshold.max_dc_cur;
                i += 2;
                break;
              case 22:  //电阻变化率上限
                fv = g_threshold.max_rc_ir;
                i += 2;
                break;
              case 24:  //内阻均衡度上限
                fv = g_threshold.max_equ_ir;
                i += 2;
                break;
              case 26:  //温度变化率上限
                fv = g_threshold.max_t_change;
                i += 2;
                break;
              default:
                isSave = true;
                i += 1;  //当前寄存器错误，直接退出循环
                break;
            }
            if (isSave) {
              rsp[rsp_length++] = 0x00;
              rsp[rsp_length++] = 0x00;
              isSave = false;
            } else {
              SPDLOG_DEBUG("group config read float:{0} ", fv);
              uint16_t ut[2];
              int len = sizeof(uint16_t) * 2;
              switch (byteModel_) {
                case 0:
                  modbus_set_float_abcd(fv, ut);
                  break;
                case 1:
                  modbus_set_float_badc(fv, ut);
                  break;
                case 2:
                  modbus_set_float_cdab(fv, ut);
                  break;
                case 3:
                default:
                  modbus_set_float_dcba(fv, ut);
                  break;
              }
              memcpy((void *)(rsp + rsp_length), ut, len);
              rsp_length += len;
            }
          }
        }
      }
    } break;
    case MODBUS_FC_WRITE_SINGLE_REGISTER:
      break;
    case MODBUS_FC_WRITE_MULTIPLE_REGISTERS: {
      const char *const name = "write_multiple_registers";
      int nb = (req[offset + 3] << 8) + req[offset + 4];  //取寄存器数量
      if (nb < 1 || MODBUS_MAX_READ_REGISTERS < nb) {
        rsp_length = responseException(&sft, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, rsp, TRUE);
      } else {
        rsp_length = ctx_->backend->build_response_basis(&sft, rsp);
        // addr
        rsp[rsp_length++] = req[offset + 1];
        rsp[rsp_length++] = req[offset + 2];
        // reg_count
        rsp[rsp_length++] = req[offset + 3];
        rsp[rsp_length++] = req[offset + 4];
        //写组告警门限
        if (address >= GROUP_THRESHOLD_REG_START && address < GROUP_THRESHOLD_REG_END) {
          float val_f = 0.0;
          uint16_t ut[2];
          int pos = 0;

          int data_count = req[offset + 5];  //写入的字节数
          //数据长度不能超过寄存器的2倍
          int real_count = (data_count <= MODBUS_MAX_READ_REGISTERS * 2) ? data_count : MODBUS_MAX_READ_REGISTERS * 2;
          SPDLOG_DEBUG("threshold write data_count:{0}  real_count:{1}  nb:{2}", real_count, real_count, nb);

          if (real_count < nb * 2) {
            SPDLOG_ERROR("data is not enough for reg, reg count:{0}  data count:{1}", nb, real_count);
            break;
          }

          int gIdx = (address - GROUP_THRESHOLD_REG_START) / PER_GROUP_THRESHOLD_REG_COUNT;
          auto g_threshold = Xbat::Config::ConfigGroup::GetInstance().GetGroupThreshold(gIdx);
          int last_gIdx = gIdx;
          SPDLOG_DEBUG("threshold write gIdx:{0}", gIdx, real_count);

          for (int i = address; i < address + nb;) {
            gIdx = (i - GROUP_THRESHOLD_REG_START) / PER_GROUP_THRESHOLD_REG_COUNT;

            //积累了一个完整的组，则调用设置函数
            if (last_gIdx != gIdx) {
              last_gIdx = gIdx;
              SPDLOG_DEBUG("threshold write before set gId:{0}  max_v", gIdx, g_threshold.max_vol);
              auto rc = Xbat::Config::ConfigGroup::GetInstance().SetGroupThreshold(gIdx, g_threshold);
              g_threshold = Xbat::Config::ConfigGroup::GetInstance().GetGroupThreshold(gIdx);
            }
            //  offset=fun 6= 2addr+2nb+1data_len
            pos = offset + 6 + (i - address) * 2;
            memset((void *)ut, 0, 4);
            // req最大长度为260
            if (pos < 260) {
              memcpy((void *)ut, req + pos, 4);
            }

            switch (byteModel_) {
              case 0:
                val_f = modbus_get_float_abcd(ut);
                break;
              case 1:
                val_f = modbus_get_float_badc(ut);
                break;
              case 2:
                val_f = modbus_get_float_cdab(ut);
                break;
              case 3:
              default:
                val_f = modbus_get_float_dcba(ut);
                break;
            }
            int regIdx = i - GROUP_THRESHOLD_REG_START - gIdx * PER_GROUP_THRESHOLD_REG_COUNT;
            SPDLOG_DEBUG("group threshold write group_index:{0}  reg_index:{1}  value:{2}", gIdx, regIdx, val_f);
            switch (regIdx) {
              case 0:  //组电压上限
                g_threshold.max_vol = val_f;
                i += 2;
                break;
              case 2:  //组电压下限
                g_threshold.min_vol = val_f;
                i += 2;
                break;
              case 4:  //浮充上限
                g_threshold.max_fc_vol = val_f;
                i += 2;
                break;
              case 6:  //浮充下限
                g_threshold.min_fc_vol = val_f;
                i += 2;
                break;
              case 8:  //均充电压上限
                g_threshold.max_c_vol = val_f;
                i += 2;
                break;
              case 10:  //放电电压下限
                g_threshold.min_dc_vol = val_f;
                i += 2;
                break;
              case 12:  //电压均衡度门限
                g_threshold.max_equ_vol = val_f;
                i += 2;
                break;
              case 14:  //温度上限
                g_threshold.max_temp = val_f;
                i += 2;
                break;
              case 16:  //温度下限
                g_threshold.min_temp = val_f;
                i += 2;
                break;
              case 18:  //充电电流上限
                g_threshold.max_c_cur = val_f;
                i += 2;
                break;
              case 20:  //放电电流上限
                g_threshold.max_dc_cur = val_f;
                i += 2;
                break;
              case 22:  //电阻变化率上限
                g_threshold.max_rc_ir = val_f;
                i += 2;
                break;
              case 24:  //内阻均衡度上限
                g_threshold.max_equ_ir = val_f;
                i += 2;
                break;
              case 26:  //温度变化率上限
                g_threshold.max_t_change = val_f;
                i += 2;
                break;
              default:
                i += 1;
                break;
            }
            SPDLOG_DEBUG("threshold write after switch gId:{0}  max_v:{1}", gIdx, g_threshold.max_vol);
          }
          SPDLOG_DEBUG("threshold write after if before set gId:{0}  max_v:{1}", gIdx, g_threshold.max_vol);
          auto rc = Xbat::Config::ConfigGroup::GetInstance().SetGroupThreshold(gIdx, g_threshold);
        }
      }
    } break;
    default:
      break;
  }
  rsp_length = ctx_->backend->send_msg_pre(rsp, rsp_length);
  return rsp_length;
}
int ModbusService::responseException(sft_t *sft, int exception_code, uint8_t *rsp, unsigned int to_flush) {
  int rsp_length;

  /* Flush if required */
  if (to_flush) {
    //_sleep_response_timeout(ctx);
    // modbus_flush(ctx);
  }

  /* Build exception response */
  sft->function = sft->function + 0x80;
  rsp_length = ctx_->backend->build_response_basis(sft, rsp);
  rsp[rsp_length++] = exception_code;

  return rsp_length;
}

int ModbusService::GetLastNorthTime() { return lastNorthTime_; }

void ModbusService::CheckIPWhiteList() { checkWhiteList_ = 0; }
}  // namespace XNorth
}  // namespace Xbat