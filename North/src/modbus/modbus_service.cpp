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
#include <unistd.h>
#include <fcntl.h>
#include "spdlog/fmt/bin_to_hex.h"
#include <Network.h>

using namespace std;
using defer = std::shared_ptr<void>;

namespace Xbat {
namespace XNorth {
// 04功能码支持的寄存器信息
const int GATEWAY_REG_START = 40000;          //网关寄存器开始地址
const int GROUP_REG_START = 40020;            //分组寄存器开始地址
const int GROUP_REG_END = 40212;              //分组寄存器结束地址
const int BAT_REG_START = 40400;              //电池寄存器开始地址
const int BAT_REG_END = 53200;                //电池寄存器结束地址
const int GROUP_THRESHOLD_REG_START = 60020;  //分组告警门限设置起始地址
const int GROUP_THRESHOLD_REG_END = 60500;    //分组告警门限设置结束地址
const int GROUP_R_TEST_REG_START = 60600;  //手动测试内阻起始地址
const int GROUP_R_TEST_REG_END = 60620;    //手动测试内阻结束地址

const int PER_BAT_REG_COUNT = 20;              //每个电池的信息，需要的寄存器个数
const int PER_GRP_REG_COUNT = 12;              //每个电池组的组信息，所需的寄存器个数
const int PER_GROUP_THRESHOLD_REG_COUNT = 30;  //每个组告警设置

//需要添加新的测点,启用亲的reg段,都是双闭区间
const int GATEWAY_ENHANCE_REG_START = 1;          //网关寄存器开始地址
const int GATEWAY_ENHANCE_REG_END = 17;
const int GROUP_ENHANCE_REG_START = 40;          //组寄存器开始地址
const int GROUP_ENHANCE_REG_END = 229;
const int GROUP_LIMIT_REG_START = 232;          //组统计寄存器开始地址
const int GROUP_LIMIT_REG_END = 360;
const int PER_GROUP_LIMIT_REG_COUNT = 8;
const int BAT_ENHANCE_REG_START = 400;              //电池寄存器开始地址
const int BAT_ENHANCE_REG_END = 17040;    //400 + 26*640
const int PER_ENHANCE_BAT_REG_COUNT = 26;

ModbusService::ModbusService(int port, int byteModel) {
  protocol_ = N_Modbus_TCP;
  byteModel_ = byteModel;
  ctx_ = nullptr;
  bThreadRunning_ = true;
  port_ = port;
  lastNorthTime_ = 0;
  checkWhiteList_ = 0;
}

ModbusService::ModbusService(int addr, std::string com, int baudrate, std::string dataFormat, int byteModel, bool special) {
  if(true == special) {
    protocol_ = N_Modbus_RTU_S;
  }else{
    protocol_ = N_Modbus_RTU;
  }
  byteModel_ = byteModel;
  ctx_ = nullptr;
  bThreadRunning_ = true;
  com_ = com;
  m_addr = addr;
  baudrate_ = baudrate;
  lastNorthTime_ = 0;
  checkWhiteList_ = 0;
  port_ = -1;
  thRecvHandle = 0;
}

ModbusService::~ModbusService() {}

int ModbusService::Start() {
  // tuple<float, float, float, int, int, bool, float> mData;
  // tuple<float, int, int> rData;
  // tuple<float, float, float, float> cData;

  // for (int batIdx = 0; batIdx < 2; batIdx++) {
  //   auto bat = GroupManager::GetInstance().FindBatteryByIdx(batIdx);
  //   if (bat) {
  //     mData = bat->GetMeasureData();
  //     rData = bat->GetRemainData();
  //     cData = bat->GetCalcData();
  //     SPDLOG_DEBUG("shm_test  bat_index:{0}  v:{1}  t:{2}  r:{3} ", batIdx, std::get<0>(mData),
  //                            std::get<1>(mData), std::get<2>(mData));
  //     SPDLOG_DEBUG("shm_test  bat_index:{0}  rv:{1}  rt:{2}  soh:{3}  vEq:{4}  rRate:{5}  rEq:{6}",
  //                     batIdx, std::get<0>(rData),std::get<1>(rData), std::get<2>(rData), std::get<0>(cData), std::get<2>(cData), std::get<3>(cData));
  //     }
  // }

  SPDLOG_INFO("{0} Start", protocol_.c_str());
  InitMobusRegister();
  if (protocol_ == N_Modbus_TCP) {
    socket_ = -1;
    auto data = Xbat::Util::Network::GetNetWork();
    string ipaddr= "0.0.0.0";
    // if(0 == access("/proc/net/can",F_OK)){
    //     if(1 == Xbat::Util::Network::GetBondStatus()){
    //       auto net_info = Xbat::Util::Network::GetNetWorkByName("bond0");
    //       ipaddr = Xbat::Util::Network::IpFormat(std::get<0>(net_info));
    //     }else{
    //       string act_eth = "eth0";
    //       int eth0_s = Xbat::Util::Network::GetStatusByName("eth0");
    //       if (0 == eth0_s) {
    //         act_eth = "eth1";
    //       }
    //       auto net_info = Xbat::Util::Network::GetNetWorkByName(act_eth);
    //       ipaddr = Xbat::Util::Network::IpFormat(std::get<0>(net_info));
    //     }
    // }

    SPDLOG_INFO("modbus service start ip{0}", ipaddr);

    ctx_ = modbus_new_tcp(ipaddr.c_str(), port_);
    socket_ = modbus_tcp_listen(ctx_, 3);
    if (socket_ < 0 || ctx_ == nullptr) {
      SPDLOG_ERROR("modbus_tcp_listen error, port:{0}", port_);
      return -1;
    }

    auto acpHandler = [&]() { this->TcpAccept(); };
    thread th(acpHandler);
    th.detach();
  } else if (protocol_ == N_Modbus_RTU || protocol_ == N_Modbus_RTU_S) {
    ctx_ = modbus_new_rtu(com_.c_str(), baudrate_, 'N', 8, 1);
    if(N_Modbus_RTU_S == protocol_) {
      ctx_->slave_mask = 0xf0;
    }
    modbus_set_slave(ctx_, m_addr);
    int rc = modbus_connect(ctx_);
    if (rc == -1) {
      SPDLOG_ERROR("Unable to open com {0}", com_.c_str());
      modbus_free(ctx_);
      return -2;
    }
    auto recHandler = [&](modbus_t *ctx) { this->ReceiveData(ctx, ""); };
    std::thread th(recHandler, ctx_);
    thRecvHandle = th.native_handle();
    th.detach();
  }

  SPDLOG_INFO("InitModbus successed, protocol:{0} thRecvHandle:{1}", protocol_.c_str(), thRecvHandle);
  return 0;
}

int ModbusService::Stop() {
  SPDLOG_DEBUG("-ModbusService stop.");
  bThreadRunning_ = false;
  //停止线程
  for (int i = 0; i < 50; i++) {
    std::this_thread::sleep_for(100ms);
    if (threadRunning_.load() <= 0) {
      break;
    }
  }
  //关闭socket
  if (protocol_ == N_Modbus_TCP) {
    if (socket_ >= -1) {
//      close(socket_);
      shutdown(socket_, SHUT_RDWR);
      socket_ = -1;
    }
  }

  //释放
  if (protocol_ == N_Modbus_RTU || protocol_ == N_Modbus_RTU_S) {
    modbus_close(ctx_);
    modbus_free(ctx_);
    ctx_ = nullptr;
    //保证上一个接收线程退出.
    if(thRecvHandle > 0){
      int rt = pthread_cancel(thRecvHandle);
      SPDLOG_TRACE("~ModbusService ReceiveData thread cancel ret:{0}  thRecvHandle:{1}", rt, thRecvHandle);
    }
  }

  SPDLOG_DEBUG("~ModbusService end.");

  return 0;
}

void ModbusService::InitMobusRegister() {
  auto addMetric = [&](string id, int regAddr, E_POIT_TYPE value_type, string value) {
    ModbusPoit mp;
    mp.resource_id = id;
    mp.type = value_type;
    mp.staticValue = value;

    metricMap_Code03_[regAddr] = mp;
  };

  //如果有csv文件，则根据文件配置寄存器
  string fPath = "/xbrother/app/xbat/Config/modbus.csv";
  if (access(fPath.c_str(), F_OK) == 0 && LoadCsv(fPath)) {
    SPDLOG_INFO("Load modbus.csv success.");
    return;
  }

  //默认配置寄存器 03功能码
  int addr = 1;
  //添加网关测点
  string gStr = to_string(XBAT_MAX_GROUP_NUM + 1);
  // addMetric("0_" + gStr + "_1_1_0", addr, E_FLOAT, "");
  // addr += 2;                                               //电池容量
  addMetric("0_" + gStr + "_1_1_0", addr++, E_FLOAT_L, "");
  addMetric("0_" + gStr + "_1_1_0", addr++, E_FLOAT_H, "");

  addMetric("0_" + gStr + "_1_2_0", addr++, E_INT16, "");  //剩余时间
  addMetric("0_" + gStr + "_2_1_0", addr++, E_INT16,
            "");  //电池巡检仪故障 0:正常 1:故障
  addMetric("0_" + gStr + "_2_2_0", addr++, E_INT16,
            "");  //继电器状态 0:断开 1:闭合
  // addMetric("0_" + gStr + "_1_3_0", addr, E_FLOAT, "");
  // addr += 2;  //环境温度1
  addMetric("0_" + gStr + "_1_3_0", addr++, E_FLOAT_L, "");
  addMetric("0_" + gStr + "_1_3_0", addr++, E_FLOAT_H, "");

  // addMetric("0_" + gStr + "_1_4_0", addr, E_FLOAT, "");
  // addr += 2;  //环境温度1
  addMetric("0_" + gStr + "_1_4_0", addr++, E_FLOAT_L, "");
  addMetric("0_" + gStr + "_1_4_0", addr++, E_FLOAT_H, "");

  //添加组测点
  for (int i = 1; i <= XBAT_MAX_GROUP_NUM; i++) {
    gStr = "0_" + to_string(i);
    addMetric(gStr, addr++, E_INT16, to_string(i));   //组号
    addMetric(gStr + "_1_0_1", addr++, E_INT16, "");  //内阻模块数量
    // addMetric(gStr + "_1_0_2", addr, E_FLOAT, "");
    // addr += 2;  //组电压
    addMetric(gStr + "_1_0_2", addr++, E_FLOAT_L, "");
    addMetric(gStr + "_1_0_2", addr++, E_FLOAT_H, "");
    // addMetric(gStr + "_1_0_3", addr, E_FLOAT, "");
    // addr += 2;  //组电流
    addMetric(gStr + "_1_0_3", addr++, E_FLOAT_L, "");
    addMetric(gStr + "_1_0_3", addr++, E_FLOAT_H, "");
    // addMetric(gStr + "_1_0_4", addr, E_FLOAT, "");
    // addr += 2;                                        //剩余容量
    addMetric(gStr + "_1_0_4", addr++, E_FLOAT_L, "");
    addMetric(gStr + "_1_0_4", addr++, E_FLOAT_H, "");
    addMetric(gStr + "_1_0_5", addr++, E_INT16, "");  //剩余时间
    addMetric(gStr + "_2_0_1", addr++, E_INT16,
              "");  //充电电流过高 0:正常 1:报警
    addMetric(gStr + "_2_0_2", addr++, E_INT16,
              "");                                    //放电电流过高 0:正常 1:报警
    addMetric(gStr + "_2_0_3", addr++, E_INT16, "");  //电压不均 0:正常 1:报警
    addMetric(gStr + "_2_0_4", addr++, E_INT16, "");  //内阻不均 0:正常 1:报警

    //添加电池模块测点
    for (int j = 1; j <= XBAT_MAX_BAT_NUM; j++) {
      // addMetric(gStr + "_1_" + to_string(j) + "_1", addr, E_FLOAT, "");
      // addr += 2;  //电压
      addMetric(gStr + "_1_" + to_string(j) + "_1", addr++, E_FLOAT_L, "");
      addMetric(gStr + "_1_" + to_string(j) + "_1", addr++, E_FLOAT_H, "");

      // addMetric(gStr + "_1_" + to_string(j) + "_2", addr, E_FLOAT, "");
      // addr += 2;  //内阻
      addMetric(gStr + "_1_" + to_string(j) + "_2", addr++, E_FLOAT_L, "");
      addMetric(gStr + "_1_" + to_string(j) + "_2", addr++, E_FLOAT_H, "");
      // addMetric(gStr + "_1_" + to_string(j) + "_3", addr, E_FLOAT, "");
      // addr += 2;  //温度
      // addMetric(gStr + "_1_" + to_string(j) + "_3", addr, E_FLOAT, "");
      // addr += 2;  //温度
      addMetric(gStr + "_1_" + to_string(j) + "_3", addr++, E_FLOAT_L, "");
      addMetric(gStr + "_1_" + to_string(j) + "_3", addr++, E_FLOAT_H, "");
    }
  }

  //追加组级统计测点，放在旧寄存器表尾部，避免改变历史寄存器地址。
  for (int i = 1; i <= XBAT_MAX_GROUP_NUM; i++) {
    gStr = "0_" + to_string(i);
    addMetric(gStr + "_1_0_6", addr++, E_INT16, "");   //单体电压最高的电池编号
    addMetric(gStr + "_1_0_7", addr++, E_INT16, "");   //单体电压最低的电池编号
    addMetric(gStr + "_1_0_8", addr++, E_INT16, "");   //电池温度最高的电池编号
    addMetric(gStr + "_1_0_9", addr++, E_INT16, "");   //电池温度最低的电池编号
    addMetric(gStr + "_1_0_10", addr++, E_INT16, "");  //电池内阻值最高电池编号
    addMetric(gStr + "_1_0_11", addr++, E_INT16, "");  //电池内阻值最低电池编号
    addMetric(gStr + "_1_0_12", addr++, E_INT16, "");  //组内电池电压均差值(mV)
    addMetric(gStr + "_1_0_13", addr++, E_INT16, "");  //组内电池电压极差值(mV)
  }

  //新增03功能码组告警寄存器，追加在已有V3.0扩展寄存器末尾，避免移动旧地址。
  for (int i = 1; i <= XBAT_MAX_GROUP_NUM; i++) {
    gStr = "0_" + to_string(i);
    addMetric(gStr + "_2_0_7", addr++, E_INT16, "");  //组告警，bit0-5同V3.1，bit6:组电流模块通讯状态，bit7:组电压模块通讯状态
  }

  //追加单节电池状态寄存器，放在已有V3.0寄存器表尾部，避免改变历史寄存器地址。
  for (int i = 1; i <= XBAT_MAX_GROUP_NUM; i++) {
    gStr = "0_" + to_string(i);
    for (int j = 1; j <= XBAT_MAX_BAT_NUM; j++) {
      addMetric(gStr + "_2_" + to_string(j) + "_1", addr++, E_INT16, "");  //第N节电压状态
      addMetric(gStr + "_2_" + to_string(j) + "_2", addr++, E_INT16, "");  //第N节温度状态
      addMetric(gStr + "_2_" + to_string(j) + "_7", addr++, E_INT16, "");  //第N节告警位打包寄存器
    }
  }
//
//    auto addCode04Metric = [&](string id, int regAddr, E_POIT_TYPE value_type, string value) {
//        ModbusPoit mp;
//        mp.resource_id = id;
//        mp.type = value_type;
//        mp.staticValue = value;
//
//        metricMap_Code04_[regAddr] = mp;
//    };
//
//    //默认配置寄存器 04功能码
//    //添加网关测点
//    addr = GATEWAY_REG_START;
//    gStr = to_string(XBAT_MAX_GROUP_NUM + 1);
//    addCode04Metric(gStr, addr++, E_INT16, "31"); //版本号
//    addr++;// 电池个数
//    addCode04Metric("0_" + gStr + "_1_1_0", addr, E_FLOAT, ""); //电池容量
//    addr += 2;
//    addCode04Metric("0_" + gStr + "_1_2_0", addr++, E_INT16, ""); //剩余时间
//    addCode04Metric("0_" + gStr + "_2_1_0", addr++, E_INT16, ""); //电池巡检仪故障 0:正常 1:故障
//    addCode04Metric("0_" + gStr + "_2_2_0", addr++, E_INT16, "");  //继电器状态 0:断开 1:闭合
//    addCode04Metric("0_" + gStr + "_1_3_0", addr, E_FLOAT, "");
//    addr += 2;  //环境温度1
//    addCode04Metric("0_" + gStr + "_1_4_0", addr, E_FLOAT, "");
//    addr += 2;  //环境温度1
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
    metricMap_Code03_[atoi(addr.c_str())] = mp;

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
  SPDLOG_INFO("ModbusService ReceiveData thread start, ip:{0} slave:{1}  slave_mask:{2}", ip.c_str(), mCtx.slave, mCtx.slave_mask);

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

    if (!bThreadRunning_) {
      break;
    }
    if (rc == -1 && errno != EMBBADCRC) {
      if (protocol_ == N_Modbus_TCP) {
        break;
      } else {
        this_thread::sleep_for(5ms);
        continue;
      }
    }
    // if (rc > 0 && spdlog::default_logger()->level() <= spdlog::level::trace) {
    //   std::array<char, 256> rh;
    //   std::memcpy(rh.data(), buff, rc);
    //   SPDLOG_TRACE("ModbusService ip={0} slave={1} slave_mask={2} rec data {3:n}", ip.c_str(), mCtx.slave, mCtx.slave_mask, spdlog::to_hex(std::begin(rh), std::begin(rh) + rc));
    // }

    if (rc > 0) lastNorthTime_ = std::time(nullptr);
    memset(rsp, 0, 260);
    //处理接收到的数据并返回
    int rLen = ModbusReply(buff, rc, rsp);
    if (rLen) {
      if (protocol_ == N_Modbus_RTU || protocol_ == N_Modbus_RTU_S) {
        write(mCtx.s, rsp, rLen);
      } else {
        send(mCtx.s, (const char *)rsp, rLen, MSG_NOSIGNAL);
      }
    }

    // if (rLen > 0 && spdlog::default_logger()->level() <= spdlog::level::trace) {
    //   std::array<char, 520> rh;
    //   std::memcpy(rh.data(), rsp, rLen);
    //   SPDLOG_TRACE("ModbusService ip={0} send data {1:n}", ip.c_str(),
    //                spdlog::to_hex(std::begin(rh), std::begin(rh) + rLen));
    // }
    //发送完毕后等5ms
    this_thread::sleep_for(5ms);
  }
  shutdown(mCtx.s, SHUT_RDWR);
  close(mCtx.s);
  SPDLOG_INFO("ModbusService ReceiveData thread stop, ip{0} slave:{1} slave_mask:{2}", ip.c_str(), mCtx.slave, mCtx.slave_mask);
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
  if(N_Modbus_RTU == protocol_ && MODBUS_BROADCAST_ADDRESS == slave){
    return 0;
  }
  if(N_Modbus_RTU_S == protocol_ && MODBUS_BROADCAST_ADDRESS == ( slave & 0x00f0)){
    return 0;
  }

    auto addRespInt16Data = [&](int iv, int &regIndex) {
        rsp[rsp_length++] = (iv >> 8) & 0xFF;
        rsp[rsp_length++] = iv & 0xFF;
        regIndex += 1;
    };

    auto addRespInt32Data = [&](uint32_t i32v, int &regIndex) {
        uint16_t ut[2];
        int len = sizeof(uint16_t) * 2;
        switch (byteModel_) {
            case 0:
                modbus_set_uint32_abcd(i32v, ut);
                break;
            case 1:
                modbus_set_uint32_badc(i32v, ut);
                break;
            case 2:
                modbus_set_uint32_cdab(i32v, ut);
                break;
            case 3:
            default:
                modbus_set_uint32_dcba(i32v, ut);
                break;
        }
        memcpy((void *)(rsp + rsp_length), ut, len);
        rsp_length += len;
        regIndex += 2;
    };

    auto addRespFloatData = [&](float fv, int &regIndex, E_POIT_TYPE fType = E_FLOAT) {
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
        if(E_FLOAT_L == fType){
          memcpy((void *)(rsp + rsp_length), ut, len/2);
          rsp_length += len/2;
          regIndex += 1;
        }else if(E_FLOAT_H == fType){
          memcpy((void *)(rsp + rsp_length), ut+1, len/2);
          rsp_length += len/2;
          regIndex += 1;
        }else{
          memcpy((void *)(rsp + rsp_length), ut, len);
          rsp_length += len;
          regIndex += 2;
        }
    };

  // SPDLOG_DEBUG("ModbusReply fun:{0}  address:{1}", function, address);
  /* Data are flushed on illegal number of values errors. */
  switch (function) {
    case MODBUS_FC_READ_HOLDING_REGISTERS: {
    //电信定制功能，slave的低4位表示组号，每组的addr固定，所以address要考虑组号偏移。
      int rut_s_group = 1;
      if(protocol_ == N_Modbus_RTU_S){
        rut_s_group = req[offset - 1] & 0x0f;
        address += (rut_s_group -1) * 1537;    //1537 reg count per group
        SPDLOG_TRACE("Modbus_RTU_S decode group:{0}  address:{1}", rut_s_group, address);
      }
      int nb = (req[offset + 3] << 8) + req[offset + 4];  //取寄存器数量
      if (nb < 1 || MODBUS_MAX_READ_REGISTERS < nb || 0 == rut_s_group) {
        rsp_length = responseException(&sft, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, rsp, TRUE);
      } else {
        rsp_length = ctx_->backend->build_response_basis(&sft, rsp);
        rsp[rsp_length++] = nb << 1;
        for (int i = address; i < address + nb;) {
          auto mp = metricMap_Code03_.find(i);
          if (mp != metricMap_Code03_.end()) {
            if (mp->second.staticValue.size() > 0) {  //表格中默认值
              addRespInt16Data(atoi(mp->second.staticValue.c_str()), i);
            } else {  //查找对应测点值
              auto mt = mMng.GetMetric(mp->second.resource_id);
              if (mt) {
                // SPDLOG_TRACE("modbus_rtu_test reg:{0}  res_id:{1}  val:{2}   type:{3}", i, mp->second.resource_id, mt->ValueTxt(), mp->second.type);
                if (E_FLOAT_L == mp->second.type) {
                  addRespFloatData(mt->ValueFloat(), i, E_FLOAT_L);
                }else if (E_FLOAT_H == mp->second.type) {
                  addRespFloatData(mt->ValueFloat(), i, E_FLOAT_H);
                }else {
                  addRespInt16Data(mt->ValueInt(), i);
                }
              } else {
                  addRespInt16Data(-9999, i);
              }
            }
          } else {
              addRespInt16Data(-9999, i);
          }
        }
      }
    } break;
    case MODBUS_FC_READ_INPUT_REGISTERS: {
      int nb = (req[offset + 3] << 8) + req[offset + 4];  //取寄存器数量
      if (nb < 1 || MODBUS_MAX_READ_REGISTERS < nb) {
        rsp_length = responseException(&sft, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, rsp, TRUE);
      } else {
        rsp_length = ctx_->backend->build_response_basis(&sft, rsp);
        rsp[rsp_length++] = nb << 1;
        //需要查找电池信息并回包
        int i16v = 0;  //作为标记告警信息的变量，初始化为0,标记过程使用或 | 运算
        int alarm = 0;
        int alarm_flag = 0;
        //电池测点地址范围
        if ((address >= GATEWAY_REG_START && address < GROUP_REG_START) ||
            (address >= GATEWAY_ENHANCE_REG_START && address <= GATEWAY_ENHANCE_REG_END)) {
          // SPDLOG_DEBUG("gateway read address:{0}  nb:{1} ", address, nb);

          auto &g3000 = Xbat::G3000Manager::GetInstance();
          auto env_d = g3000.GetEnvData();
          auto temp_threshold = g3000.GetTempThreshold();
          //获取剩余容量 剩余时间
          auto[capacity, iTime] = GroupManager::GetInstance().GetRemainVolumeAndTime();
          // SPDLOG_DEBUG("gateway  rTime:{0}  cap:{1} ", iTime, capacity);
          int regIdx = -1;
          for (int i = address; i < address + nb;) {
            regIdx = (i < GATEWAY_REG_START )? (i-GATEWAY_ENHANCE_REG_START) :(i - GATEWAY_REG_START);
            switch (regIdx) {
              case 0:  //版本号
                addRespInt16Data(31, i);
                break;
              case 1:  //电池个数
                addRespInt16Data(GroupManager::GetInstance().GetBatCount(), i);
                break;
              case 2:  //电池容量
                addRespFloatData(capacity, i);
                break;
              case 4:  //剩余时间
                {
                int iTimeSend = iTime;
                if(iTime < 0){
                  iTimeSend = 9999;
                }
                addRespInt16Data(iTimeSend, i);
                }
                break;
              case 5:  //电池巡检仪故障
                addRespInt16Data(AlarmManager::GetInstance().GetAlarmSize() > 0 ? 1 : 0, i);
                break;
              case 6:  //继电器状态
                addRespInt16Data(G3000Manager::GetInstance().GetRelayStatus(), i);
                break;
              case 7:  //环境温度1
                addRespFloatData(std::get<0>(env_d), i);
                break;
              case 9:  //环境温度2
                addRespFloatData(std::get<1>(env_d), i);
                break;
              case 11: //环境温度上限
                addRespFloatData(std::get<0>(temp_threshold), i);
                break;
              case 13: //环境温度下限
                addRespFloatData(std::get<1>(temp_threshold), i);
                break;
              case 15: //环境温度1告警状态
                addRespInt16Data(g3000.GetTempAlarmStatus(1), i);
                break;
              case 16: //环境温度2告警状态
                addRespInt16Data(g3000.GetTempAlarmStatus(2), i);
                break;
              default:
                rsp_length += 2;
                i += 1;  //当前寄存器错误，直接退出循环
                break;
            }
          }
        } else if ((address >= BAT_REG_START && address < BAT_REG_END) ||
                    (address >= BAT_ENHANCE_REG_START && address < BAT_ENHANCE_REG_END) ) {
          // SPDLOG_DEBUG("battery read address:{0}  nb:{1} ", address, nb);
          int curBat = -1;
          int bPort = -1;
          int bAddr = -1;
          tuple<float, float, float, int, int, bool, float> mData;
          tuple<float, int, int> rData;
          tuple<float, float, float, float> cData;
          int batIdx = 0;
          int regIdx = -1;
          for (int i = address; i < address + nb;) {
            batIdx = (i < BAT_REG_START)?((i - BAT_ENHANCE_REG_START) / PER_ENHANCE_BAT_REG_COUNT):((i - BAT_REG_START) / PER_BAT_REG_COUNT);
            if (curBat != batIdx) {
              auto bat = GroupManager::GetInstance().FindBatteryByIdx(batIdx);
              if (nullptr == bat) {
                mData = {-9999.0, -9999.0, -9999.0, 0, 0, 0, -9999.0};
                rData = {-9999.0, 0, 0};
                cData = {-9999.0, -9999.0, -9999.0, -9999.0};
                bPort = -1;
                bAddr = -1;
              } else {
                mData = bat->GetMeasureData();
                rData = bat->GetRemainData();
                cData = bat->GetCalcData();
                bPort = bat->GetPort();
                bAddr = bat->GetAddr();
                // SPDLOG_DEBUG("battery read  bat_index:{0}  v:{1}  t:{2}  r:{3} ", batIdx, std::get<0>(mData),
                //              std::get<1>(mData), std::get<2>(mData));
                // SPDLOG_DEBUG("battery read  bat_index:{0}  rv:{1}  rt:{2}  soh:{3}  vEq:{4}  rRate:{5}  rEq:{6}",
                //       batIdx, std::get<0>(rData),std::get<1>(rData), std::get<2>(rData), std::get<0>(cData), std::get<2>(cData), std::get<3>(cData));
              }

              curBat = batIdx;
            }
            regIdx = (i < BAT_REG_START)?(i - BAT_ENHANCE_REG_START - batIdx * PER_ENHANCE_BAT_REG_COUNT):(i - BAT_REG_START- batIdx * PER_BAT_REG_COUNT);
            switch (regIdx) {
              case 0:  //电压测量时间
              case 8:  //温度测量时间
                addRespInt32Data(std::get<3>(mData), i);
                break;
              case 2:  //电压
                addRespFloatData(std::get<0>(mData), i);
                break;
              case 4:  //内阻测量时间
                addRespInt32Data(std::get<4>(mData), i);
                break;
              case 6:  //内阻
                addRespFloatData(std::get<2>(mData), i);
                break;
              case 10:  //温度
                addRespFloatData(std::get<1>(mData), i);
                break;
              case 12:  //温度变化率
                addRespFloatData(std::get<6>(mData), i);
                break;
              case 14:  //剩余容量
                addRespFloatData(std::get<0>(rData), i);
                break;
              case 16:  // soh
                addRespInt16Data(std::get<2>(rData), i);
                break;
              case 17:  //电池电压状态
                //电压告警和并，0:电压正常
                i16v = 0;
                alarm = AlarmManager::GetInstance().GetAlarmSize(bPort, bAddr, ALARM_V_FC_TOO_LARGE);
                i16v = (0 == alarm) ? i16v : 1; //1:浮充电压过高告警
                alarm = AlarmManager::GetInstance().GetAlarmSize(bPort, bAddr, ALARM_V_FC_TOO_SMALL);
                i16v = (0 == alarm) ? i16v : 2; //2:浮充电压过低告警
                alarm = AlarmManager::GetInstance().GetAlarmSize(bPort, bAddr, ALARM_V_CHARGE_TOO_LARGE);
                i16v = (0 == alarm) ? i16v : 3; //3:充电电压过大告警
                alarm = AlarmManager::GetInstance().GetAlarmSize(bPort, bAddr, ALARM_V_DISCHARGE_TOO_SMALL);
                i16v = (0 == alarm) ? i16v : 4; //4:放电电压过小告警
                addRespInt16Data(i16v, i);
                break;
              case 18:  //电池温度状态
                i16v = 0;
                //温度上下限
                alarm = AlarmManager::GetInstance().GetAlarmSize(bPort, bAddr, ALARM_T_BATTERY_TOO_LARGE);
                i16v = (0 == alarm) ? i16v : 1; //1:电池温度过高告警
                alarm = AlarmManager::GetInstance().GetAlarmSize(bPort, bAddr, ALARM_T_BATTERY_TOO_SMALL);
                i16v = (0 == alarm) ? i16v : 2; //1:电池温度过低告警
                addRespInt16Data(i16v, i);
                break;
              case 19:  //电池其他告警状态
                i16v = 0;
                //温度变化率
                alarm = AlarmManager::GetInstance().GetAlarmSize(bPort, bAddr, ALARM_T_CHARGE_TOO_LARGE);
                alarm_flag = (0 == alarm) ? 0 : 1;
                i16v = i16v | alarm_flag;
                //内阻变化率
                alarm = AlarmManager::GetInstance().GetAlarmSize(bPort, bAddr, ALARM_R_CHANGE_TOO_LARGE);
                alarm_flag = (0 == alarm) ? 0 : 1;
                i16v = i16v | (alarm_flag << 1);
                //电压均衡度
                alarm = AlarmManager::GetInstance().GetAlarmSize(bPort, bAddr, ALARM_V_EQUILIBRIUM_TOO_LARGE);
                alarm_flag = (0 == alarm) ? 0 : 1;
                i16v = i16v | (alarm_flag << 2);
                //内阻均衡度
                alarm = AlarmManager::GetInstance().GetAlarmSize(bPort, bAddr, ALARM_R_EQUILIBRIUM_TOO_LARGE);
                alarm_flag = (0 == alarm) ? 0 : 1;
                i16v = i16v | (alarm_flag << 3);
                //电池通讯状态
                alarm = AlarmManager::GetInstance().GetAlarmSize(bPort, bAddr, ALARM_BAT_COMMUNICATION_EXCEPTION);
                alarm_flag = (0 == alarm) ? 0 : 1;
                i16v = i16v | (alarm_flag << 4);
                addRespInt16Data(i16v, i);
                break;
              case 20:  //电压均衡度
                if(i > BAT_REG_START){    //not enhance, act as default
                  rsp_length += 2;
                  i += 1;  //当前寄存器错误，直接退出循环
                }else{
                  addRespFloatData(std::get<0>(cData), i);
                }
                break;
              case 22:  //内阻变化率
                if(i > BAT_REG_START){    //not enhance, act as default
                  rsp_length += 2;
                  i += 1;  //当前寄存器错误，直接退出循环
                }else{
                  addRespFloatData(std::get<2>(cData), i);
                }
                break;
              case 24:  //内阻均衡度
                if(i > BAT_REG_START){    //not enhance, act as default
                  rsp_length += 2;
                  i += 1;  //当前寄存器错误，直接退出循环
                }else{
                  addRespFloatData(std::get<3>(cData), i);
                }
                break;
              default:
                rsp_length += 2;
                i += 1;  //当前寄存器错误，直接退出循环
                break;
            }
          }
        } else if ((address >= GROUP_REG_START && address < GROUP_REG_END) ||
                    (address >= GROUP_ENHANCE_REG_START && address <= GROUP_ENHANCE_REG_END)) {  //电池组
          int curGroup = -1;
          tuple<int, float, float, int, int, int> gData;
          tuple<int, float, float, int, int, int> gAlarm;
          int batStartIndex = 0;
          int gIdx = 0;
          int regIdx = -1;
          for (int i = address; i < address + nb;) {
            //  add - 组寄存器起始地址 / 组寄存器个数
            gIdx = (i < GROUP_REG_START) ? ((i - GROUP_ENHANCE_REG_START) / PER_GRP_REG_COUNT) :((i - GROUP_REG_START) / PER_GRP_REG_COUNT);
            if (curGroup != gIdx) {
              auto grp = GroupManager::GetInstance().GetGroup(gIdx);
              if (nullptr != grp) {
                //获取组相关数据（内阻模块数量，组电流，组电压，充放电状态，剩余容量，剩余时间）
                gData = grp->GetGroupData();
                //充电电流过高、放电电流过高、电压不均、内阻不均 组压上限 组压下限
                gAlarm = grp->GetAlarmData();
                batStartIndex = grp->GetStartBat();
              } else {
                gData = {0, -9999.0, -9999.0, 0, 0, 0};
                gAlarm = {0, 0, 0, 0, 0, 0};
                batStartIndex = 0;
              }
              curGroup = gIdx;
            }

            regIdx = (i < GROUP_REG_START)?( i - GROUP_ENHANCE_REG_START - gIdx * PER_GRP_REG_COUNT):( i - GROUP_REG_START - gIdx * PER_GRP_REG_COUNT);
            switch (regIdx) {
              case 0:  //分组开始电池号
                addRespInt16Data(batStartIndex, i);
                break;
              case 1:  //分组内的电池数量
                addRespInt16Data(std::get<0>(gData), i);
                break;
              case 2:  //组电压
                addRespFloatData(std::get<2>(gData), i);
                break;
              case 4:  //组电流
                addRespFloatData(std::get<1>(gData), i);
                break;
              case 6:  //分组剩余容量
                addRespFloatData(std::get<4>(gData), i);
                break;
              case 8:  //分组剩余时间
                {
                  int rtime = std::get<5>(gData);
                  if(rtime < 0){
                    rtime = 9999;
                  }
                  addRespInt16Data(rtime, i);
                }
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

                addRespInt16Data(i16v, i);
                break;
              case 10:  //分组充放电状态
                addRespInt16Data(std::get<3>(gData), i);
                break;
              default:
                rsp_length += 2;
                rsp[rsp_length++] = 0x00;
                i += 1;  //当前寄存器错误，直接退出循环
                break;
            }
          }
        } else if (address >= GROUP_LIMIT_REG_START && address < GROUP_LIMIT_REG_END) {
          int curGroup = -1;
          tuple<int, int, int, int, int, int, int, int> gLimit;
          int gIdx = 0;
          int regIdx = -1;
          for (int i = address; i < address + nb;) {
            gIdx = (i - GROUP_LIMIT_REG_START) / PER_GROUP_LIMIT_REG_COUNT;
            if (curGroup != gIdx) {
              auto grp = GroupManager::GetInstance().GetGroup(gIdx);
              if (nullptr != grp) {
                gLimit = grp->GetGroupLimitData();
              } else {
                gLimit = {-9999, -9999, -9999, -9999, -9999, -9999, -9999, -9999};
              }
              curGroup = gIdx;
            }

            regIdx = i - GROUP_LIMIT_REG_START - gIdx * PER_GROUP_LIMIT_REG_COUNT;
            switch (regIdx) {
              case 0:  //单体电压最高的电池编号
                addRespInt16Data(std::get<0>(gLimit), i);
                break;
              case 1:  //单体电压最低的电池编号
                addRespInt16Data(std::get<1>(gLimit), i);
                break;
              case 2:  //电池温度最高的电池编号
                addRespInt16Data(std::get<2>(gLimit), i);
                break;
              case 3:  //电池温度最低的电池编号
                addRespInt16Data(std::get<3>(gLimit), i);
                break;
              case 4:  //电池内阻值最高电池编号
                addRespInt16Data(std::get<4>(gLimit), i);
                break;
              case 5:  //电池内阻值最低电池编号
                addRespInt16Data(std::get<5>(gLimit), i);
                break;
              case 6:  //组内电池电压均差值(mV)
                addRespInt16Data(std::get<6>(gLimit), i);
                break;
              case 7:  //组内电池电压极差值(mV)
                addRespInt16Data(std::get<7>(gLimit), i);
                break;
              default:
                rsp_length += 2;
                i += 1;
                break;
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
              // SPDLOG_DEBUG(
              //     "group threshold read from config group_index:{0}  v_min:{1}  v_max:{2}  v_fc_min:{3}  v_fc_max:{4} ",
              //     gIdx, g_threshold.max_vol, g_threshold.min_vol, g_threshold.max_fc_vol, g_threshold.min_fc_vol);
              curGrp = gIdx;
            }

            int regIdx = i - GROUP_THRESHOLD_REG_START - gIdx * PER_GROUP_THRESHOLD_REG_COUNT;
            switch (regIdx) {
              case 0:  //组电压上限
                  addRespFloatData(g_threshold.max_vol, i);
                break;
              case 2:  //组电压下限
                  addRespFloatData(g_threshold.min_vol, i);
                break;
              case 4:  //浮充上限
                  addRespFloatData(g_threshold.max_fc_vol, i);
                break;
              case 6:  //浮充下限
                  addRespFloatData(g_threshold.min_fc_vol, i);
                break;
              case 8:  //均充电压上限
                  addRespFloatData(g_threshold.max_c_vol, i);
                break;
              case 10:  //放电电压下限
                  addRespFloatData(g_threshold.min_dc_vol, i);
                break;
              case 12:  //电压均衡度门限
                  addRespFloatData(g_threshold.max_equ_vol, i);
                break;
              case 14:  //温度上限
                  addRespFloatData(g_threshold.max_temp, i);
                break;
              case 16:  //温度下限
                  addRespFloatData(g_threshold.min_temp, i);
                break;
              case 18:  //充电电流上限
                  addRespFloatData(g_threshold.max_c_cur, i);
                break;
              case 20:  //放电电流上限
                  addRespFloatData(g_threshold.max_dc_cur, i);
                break;
              case 22:  //电阻变化率上限
                  addRespFloatData(g_threshold.max_rc_ir, i);
                break;
              case 24:  //内阻均衡度上限
                  addRespFloatData(g_threshold.max_equ_ir, i);
                break;
              case 26:  //温度变化率上限
                  addRespFloatData(g_threshold.max_t_change, i);
                break;
              default:
                rsp_length += 2;
                i += 1;  //当前寄存器错误，直接退出循环
                break;
            }
          }
        } else if (address >= GROUP_R_TEST_REG_START && address < GROUP_R_TEST_REG_END) {  //手动内阻测试
            for (int i = address; i < address + nb;) {
                addRespInt16Data(0, i);
            }
        }else {
          rsp_length = responseException(&sft, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, rsp, TRUE);
        }
      }
    } break;
    case MODBUS_FC_WRITE_SINGLE_REGISTER: {
        if (address < GROUP_R_TEST_REG_START && address >= GROUP_R_TEST_REG_END) {
            rsp_length = responseException(&sft, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, rsp, TRUE);
        } else {
            bool isOkey = false;
            int groupIndex = address - GROUP_R_TEST_REG_START;
            auto gPtr = GroupManager::GetInstance().GetGroup(groupIndex);
            if (gPtr != nullptr) {
                string errMsg = "";
                if (gPtr->MeasureAllR(1, errMsg) == 0) {
                    isOkey = true;
                }
            }
            if (isOkey) {
                memcpy(rsp, req, req_length);
                rsp_length = req_length;
            } else {
                rsp_length = responseException(&sft, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, rsp, TRUE);
            }
        }
    }
      break;
    case MODBUS_FC_WRITE_MULTIPLE_REGISTERS: {
      int nb = (req[offset + 3] << 8) + req[offset + 4];  //寄存器数量
      int data_count = req[offset + 5];  //写入的字节数

        auto getFloatData = [&](float &fv, int &index) {
            //  offset=fun 6= 2addr+2nb+1data_len
            int pos = offset + 6 + (index - address) * 2;
            uint16_t ut[2];
            memset((void *)ut, 0, 4);
            memcpy((void *)ut, req + pos, 4);

            switch (byteModel_) {
                case 0:
                    fv = modbus_get_float_abcd(ut);
                    break;
                case 1:
                    fv = modbus_get_float_badc(ut);
                    break;
                case 2:
                    fv = modbus_get_float_cdab(ut);
                    break;
                case 3:
                default:
                    fv = modbus_get_float_dcba(ut);
                    break;
            }
            index += 2;
        };

      if (nb < 1 || MODBUS_MAX_WRITE_REGISTERS < nb || data_count != nb * 2) {
        rsp_length = responseException(&sft, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, rsp, TRUE);
      } else if (address >= GROUP_THRESHOLD_REG_START && address < GROUP_THRESHOLD_REG_END) {
          map<int, Config::GroupThreshold> groupThreaholds;
          //获取所有下发的阈值信息
          for (int i = address; i < address + nb;) {
              int gIndex = (i - GROUP_THRESHOLD_REG_START) / PER_GROUP_THRESHOLD_REG_COUNT;
              if (groupThreaholds.count(gIndex) == 0) {
                  groupThreaholds[gIndex] = Config::ConfigGroup::GetInstance().GetGroupThreshold(gIndex);
              }
              int groupRegIdx = i - GROUP_THRESHOLD_REG_START - gIndex * PER_GROUP_THRESHOLD_REG_COUNT;
              switch (groupRegIdx) {
                  case 0:  //组电压上限
                      getFloatData(groupThreaholds[gIndex].max_vol, i);
                      break;
                  case 2:  //组电压下限
                      getFloatData(groupThreaholds[gIndex].min_vol, i);
                      break;
                  case 4:  //浮充电压上限
                      getFloatData(groupThreaholds[gIndex].max_fc_vol, i);
                      break;
                  case 6:  //浮充电压下限
                      getFloatData(groupThreaholds[gIndex].min_fc_vol, i);
                      break;
                  case 8:  //均充电压上限
                      getFloatData(groupThreaholds[gIndex].max_c_vol, i);
                      break;
                  case 10:  //放电电压下限
                      getFloatData(groupThreaholds[gIndex].min_dc_vol, i);
                      break;
                  case 12:  //电压均衡度门限
                      getFloatData(groupThreaholds[gIndex].max_equ_vol, i);
                      break;
                  case 14:  //电池温度上限
                      getFloatData(groupThreaholds[gIndex].max_temp, i);
                      break;
                  case 16:  //电池温度下限
                      getFloatData(groupThreaholds[gIndex].min_temp, i);
                      break;
                  case 18:  //充电电流上限
                      getFloatData(groupThreaholds[gIndex].max_c_cur, i);
                      break;
                  case 20:  //放电电流上限
                      getFloatData(groupThreaholds[gIndex].max_dc_cur, i);
                      break;
                  case 22:  //内阻变化率上限
                      getFloatData(groupThreaholds[gIndex].max_rc_ir, i);
                      break;
                  case 24:  //内阻均衡度上限
                      getFloatData(groupThreaholds[gIndex].max_equ_ir, i);
                      break;
                  case 26:  //温度变化率上限
                      getFloatData(groupThreaholds[gIndex].max_t_change, i);
                      break;
                  default:
                      i += 1;
                      break;
              }
          }

          bool isOkey = true;
          //校验阈值是否正确
          for (auto &iter : groupThreaholds) {
              if (iter.second.CheckGroupThreshold() == false) {
                  SPDLOG_WARN("ModbusService CheckGroupThreshold error, group:{0}", iter.first);
                  isOkey = false;
                  break;
              }
          }

          if (isOkey) {
              //设置阈值
              for (auto &iter : groupThreaholds) {
                  auto gPtr = GroupManager::GetInstance().GetGroup(iter.first);
                  if (gPtr != nullptr) {
                      gPtr->SetThreshold(iter.second);
                  }
              }
              rsp_length = ctx_->backend->build_response_basis(&sft, rsp);
              /* 4 to copy the address (2) and the no. of registers */
              memcpy(rsp + rsp_length, req + rsp_length, 4);
              rsp_length += 4;
          } else {
              rsp_length = responseException(&sft, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, rsp, TRUE);
          }
      } else if (address >= GATEWAY_REG_START && address < GROUP_REG_START) {
          auto [tempMax, tempMin] = Xbat::G3000Manager::GetInstance().GetTempThreshold();
          for (int i = address; i < address + nb;) {
              int regIdx = i - GATEWAY_REG_START;
              switch (regIdx) {
                  case 11: //环境温度上限
                      getFloatData(tempMax, i);
                      break;
                  case 13: //环境温度下限
                      getFloatData(tempMin, i);
                      break;
                  default:
                      i += 1;  //当前寄存器错误，直接退出循环
                      break;
              }
          }
          if (tempMax > -100 && tempMax < tempMin) {
              rsp_length = responseException(&sft, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, rsp, TRUE);
          } else {
              Xbat::G3000Manager::GetInstance().SetTempThreshold(tempMax, tempMin);
              rsp_length = ctx_->backend->build_response_basis(&sft, rsp);
              memcpy(rsp + rsp_length, req + rsp_length, 4);
              rsp_length += 4;
          }
      } else {
          rsp_length = responseException(&sft, MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS, rsp, TRUE);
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
