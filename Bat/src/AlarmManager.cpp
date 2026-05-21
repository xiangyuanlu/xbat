#include <AlarmManager.h>
#include <ConfigSystem.h>
#include <Transfer/XbusManager.h>
#include <UtilFile.h>
#include <UtilString.h>
#include <UtilTime.h>
#include <XbatDefine.h>
#include <spdlog/spdlog.h>
#include <ConfigLanguage.h>
#include <Exec.h>

#include <thread>

using namespace Xbat::Config;
using namespace Xbat::Transfer;
using namespace Xbat::Util;
using namespace std;
namespace Xbat {

bool sortAlarmTime(const std::shared_ptr<AlarmInfo>& alarm1,
                   const std::shared_ptr<AlarmInfo>& alarm2) {
  return alarm1->alarmTime_ > alarm2->alarmTime_;
}

bool sortRestoreTime(const std::shared_ptr<AlarmInfo>& alarm1,
                     const std::shared_ptr<AlarmInfo>& alarm2) {
  if (alarm1->restoreTime_ == alarm2->restoreTime_) {
    return alarm1->alarmTime_ > alarm2->alarmTime_;
  }
  return alarm1->restoreTime_ > alarm2->restoreTime_;
}

AlarmInfo::AlarmInfo(const char* buf, int& index) {
  port_ = (signed char)buf[index++];
  group_ = (signed char)buf[index++];
  unsigned char c1 = (unsigned)(buf[index++]);
  unsigned char c2 = (unsigned)(buf[index++]);
  addr_ = (c2 << 8) | c1;
  sIndex_ = buf[index++];
  alarmType_ = (AlarmType)buf[index++];

  memcpy(&alarmTime_, buf + index, sizeof(int));
  index += sizeof(int);

  memcpy(&restoreTime_, buf + index, sizeof(int));
  index += sizeof(int);

  memcpy(&alarmValue_, buf + index, sizeof(float));
  index += sizeof(float);
}

AlarmInfo::AlarmInfo(int port, int addr, int group, int sIndex, AlarmType type,
                     float value) {
  port_ = port;
  addr_ = addr;
  group_ = group;
  sIndex_ = sIndex;
  alarmType_ = type;
  alarmValue_ = value;
  alarmTime_ = UtilTime::GetSystemTimeCount();
  restoreTime_ = 0;
}

AlarmInfo::~AlarmInfo() {}

char AlarmInfo::GetAlarmCmd() {
  switch (alarmType_) {
    case ALARM_R_CHANGE_TOO_LARGE:
    case ALARM_R_EQUILIBRIUM_TOO_LARGE:
      return 0xA3;                     // Resistance > pre-setting level
    case ALARM_V_FC_TOO_LARGE:         //浮充电压过大
    case ALARM_V_CHARGE_TOO_LARGE:     //充电电压过大
      return 0xA1;                     // Voltage > high level
    case ALARM_V_FC_TOO_SMALL:         //浮充电压过小
    case ALARM_V_DISCHARGE_TOO_SMALL:  //放电电压过小
      return 0xA2;                     // Voltage < low level

      // 0x40 温度告警
    case ALARM_T_BATTERY_TOO_LARGE:
    case ALARM_T_CHARGE_TOO_LARGE:
      return 0xA4;  // Temperature > high level
    case ALARM_T_BATTERY_TOO_SMALL:
      return 0xA5;  // Temperature < low level
      // 0x60 电流告警
    case ALARM_I_CHARGE_TOO_LARGE:
    case ALARM_I_DISCHARGE_TOO_LARGE:
      return 0xA6;  // Current > high level
    case ALARM_SENSOR_SLEEP_FAIL:
    case ALARM_SENSOR_AWAKEN_FAIL:
    case ALARM_BAT_COMMUNICATION_EXCEPTION:
    case ALARM_BAT_MEASURE_FAIL:
    case ALARM_PORT_COMMUNICATION_EXCEPTION:
      return 0;
    default:
      return 0xA1;
  }
}

std::string AlarmInfo::GetContent(const std::string &lg) {
  string content = "";
  auto &language = ConfigLanguage::GetInstance();
  switch (alarmType_) {
    case ALARM_R_CHANGE_TOO_LARGE:
      //content = "内阻变化率过大,触发值:" + UtilString::FloatToString(alarmValue_, 1) + "%";
      content = language.Get(lg,"R_CHANGE_RATE_EX")+","+language.Get(lg,"TRIGGER_V_COLON") + UtilString::FloatToString(alarmValue_, 1) + "%";
      break;
    case ALARM_R_EQUILIBRIUM_TOO_LARGE:
      //content = "内阻均衡度过大,触发值:" + UtilString::FloatToString(alarmValue_, 2) + "mΩ";
      content = language.Get(lg,"R_IMBLANCE_EX")+","+language.Get(lg,"TRIGGER_V_COLON") + UtilString::FloatToString(alarmValue_, 2) + "mΩ";
      break;
    // 0x20 电压告警
    case ALARM_V_FC_TOO_LARGE:  //浮充电压过大
      //content = "浮充电压过大,触发值:" + UtilString::FloatToString(alarmValue_, 3) + "V";
      content = language.Get(lg,"V_FLOAT_EX")+","+language.Get(lg,"TRIGGER_V_COLON") + UtilString::FloatToString(alarmValue_, 3) + "V";
      break;
    case ALARM_V_FC_TOO_SMALL:  //浮充电压过小
      //content = "浮充电压过小,触发值:" + UtilString::FloatToString(alarmValue_, 3) + "V";
      content = language.Get(lg,"V_FLOAT_IN")+","+language.Get(lg,"TRIGGER_V_COLON") + UtilString::FloatToString(alarmValue_, 3) + "V";
      break;
    case ALARM_V_CHARGE_TOO_LARGE:  //充电电压过大
//      content = "充电电压过大,触发值:" + UtilString::FloatToString(alarmValue_, 3) + "V";
      content = language.Get(lg,"V_CHARGE_EX")+","+language.Get(lg,"TRIGGER_V_COLON") + UtilString::FloatToString(alarmValue_, 3) + "V";
      break;
    case ALARM_V_DISCHARGE_TOO_SMALL:  //放电电压过小
      content = language.Get(lg,"V_DISCHARGE_IN")+","+language.Get(lg,"TRIGGER_V_COLON") + UtilString::FloatToString(alarmValue_, 3) + "V";
      //content = "放电电压过小,触发值:" + UtilString::FloatToString(alarmValue_, 3) + "V";
      break;
    case ALARM_V_EQUILIBRIUM_TOO_LARGE:  //电压均衡度过大
      //content = "电压均衡度过大,触发值:" + UtilString::FloatToString(alarmValue_, 3) + "V";
      content = language.Get(lg,"V_IMBLANCE_EX")+","+language.Get(lg,"TRIGGER_V_COLON") + UtilString::FloatToString(alarmValue_, 3) + "V";
      break;
    case ALARM_V_GROUP_TOO_LARGE:  //组电压过大
      //content = "组电压过大,触发值:" + UtilString::FloatToString(alarmValue_, 3) + "V";
      content = language.Get(lg,"GV_EX")+ "," +language.Get(lg,"TRIGGER_V_COLON") + UtilString::FloatToString(alarmValue_, 3) + "V";
      break;
    case ALARM_V_GROUP_TOO_SMALL:  //组电压过小
      // content = "组电压过小,触发值:" + UtilString::FloatToString(alarmValue_, 3) + "V";
      content = language.Get(lg,"GV_IN")+","+language.Get(lg,"TRIGGER_V_COLON") + UtilString::FloatToString(alarmValue_, 3) + "V";
      break;

      // 0x40 温度告警
    case ALARM_T_BATTERY_TOO_LARGE:
      // content = "电池温度过高,触发值:" + UtilString::FloatToString(alarmValue_, 1) + "℃";
      content = language.Get(lg,"BAT_TEMP_H")+ "," +language.Get(lg,"TRIGGER_V_COLON") + UtilString::FloatToString(alarmValue_, 1) + "℃";
      break;
    case ALARM_T_BATTERY_TOO_SMALL:
      //content = "电池温度过低,触发值:" + UtilString::FloatToString(alarmValue_, 1) + "℃";
      content = language.Get(lg,"BAT_TEMP_L")+ ","  +language.Get(lg,"TRIGGER_V_COLON") + UtilString::FloatToString(alarmValue_, 1) + "℃";
      break;
    case ALARM_T_CHARGE_TOO_LARGE:
      // content = "电池温度变化率过高,触发值:" + UtilString::FloatToString(alarmValue_, 2) + "℃/S";
      content = language.Get(lg,"BAT_TEMP_CHANGE_RATE_H")+ "," +language.Get(lg,"TRIGGER_V_COLON") + UtilString::FloatToString(alarmValue_, 2) + "℃/S";
      break;
      // 0x60 电流告警
    case ALARM_I_CHARGE_TOO_LARGE:
      // content = "充电电流过大,触发值:" + UtilString::FloatToString(alarmValue_, 2) + "A";
      content = language.Get(lg,"I_CHARGE_EX")+ "," +language.Get(lg,"TRIGGER_V_COLON") + UtilString::FloatToString(alarmValue_, 2) + "A";
      break;
    case ALARM_I_DISCHARGE_TOO_LARGE:
      // content = "放电电流过大,触发值:" + UtilString::FloatToString(alarmValue_, 2) + "A";
      content = language.Get(lg,"I_DISCHARGE_EX")+ "," +language.Get(lg,"TRIGGER_V_COLON") + UtilString::FloatToString(alarmValue_, 2) + "A";
      break;
    case ALARM_SENSOR_SLEEP_FAIL:
      // content += "模块休眠失败";
      content += language.Get(lg,"MOD_SLEEP_F");
      break;
    case ALARM_SENSOR_AWAKEN_FAIL:
      // content += "模块唤醒失败";
      content += language.Get(lg,"MOD_WAKE_F");
      break;
      /*---以下属于系统类告警----*/
    case ALARM_T_ENV_TOO_LARGE:
      // content = "环境温度过高,触发值:" + UtilString::FloatToString(alarmValue_, 1) + "℃";
      content = language.Get(lg,"ENV_TEMP_H")+language.Get(lg,"TRIGGER_V_COLON") + UtilString::FloatToString(alarmValue_, 1) + "℃";
      break;
    case ALARM_T_ENV_TOO_SMALL:
      // content = "环境温度过低,触发值:" + UtilString::FloatToString(alarmValue_, 1) + "℃";
      content = language.Get(lg,"ENV_TEMP_L")+language.Get(lg,"TRIGGER_V_COLON") + UtilString::FloatToString(alarmValue_, 1) + "℃";
      break;
    case ALARM_BAT_COMMUNICATION_EXCEPTION:
      // content = "模块通讯异常";
      content = language.Get(lg,"MOD_COMM_F");
      break;
    case ALARM_BAT_MEASURE_FAIL:
      // content = "模块与传感器连接故障";
      content = language.Get(lg,"MOD_CONN_F");
      break;
    case ALARM_PORT_COMMUNICATION_EXCEPTION:
      // content = "XBUS" + to_string(port_ + 1) + ": 端口通讯异常";
      content = "XBUS" + to_string(port_ + 1) + ": " + language.Get(lg,"SERIAL_COMM_F");
      break;
    default:
      break;
  }
  return content;
}

std::tuple<std::string, std::string> AlarmInfo::GetAlarmData() {
  string sName = "";
  string sValue = "";
  auto &language = ConfigLanguage::GetInstance();
  switch (alarmType_) {
    case ALARM_R_CHANGE_TOO_LARGE:
      // sName = to_string(group_ + 1) + "-" + to_string(addr_) + "内阻内阻变化率过大";
      sName = to_string(group_ + 1) + "-" + to_string(addr_)  + language.Get("R_CHANGE_RATE_EX");
      sValue = UtilString::FloatToString(alarmValue_, 1) + "%";
      return {sName, sValue};
    case ALARM_R_EQUILIBRIUM_TOO_LARGE:
      // sName = to_string(group_ + 1) + "-" + to_string(addr_) + "内阻均衡度过大";
      sName = to_string(group_ + 1) + "-" + to_string(addr_) + language.Get("R_IMBLANCE_EX");
      sValue = UtilString::FloatToString(alarmValue_, 2) + "mΩ";
      return {sName, sValue};

      // 0x20 电压告警
    case ALARM_V_FC_TOO_LARGE:  //浮充电压过大
      // sName = to_string(group_ + 1) + "-" + to_string(addr_) + "浮充电压过大";
      sName = to_string(group_ + 1) + "-" + to_string(addr_) + language.Get("V_FLOAT_EX");
      sValue = UtilString::FloatToString(alarmValue_, 3) + "V";
      return {sName, sValue};
    case ALARM_V_FC_TOO_SMALL:  //浮充电压过小
      // sName = to_string(group_ + 1) + "-" + to_string(addr_) + "浮充电压过小";
      sName = to_string(group_ + 1) + "-" + to_string(addr_) + language.Get("V_FLOAT_IN");
      sValue = UtilString::FloatToString(alarmValue_, 3) + "V";
      return {sName, sValue};
    case ALARM_V_CHARGE_TOO_LARGE:  //充电电压过大
      // sName = to_string(group_ + 1) + "-" + to_string(addr_) + "充电电压过大";
      sName = to_string(group_ + 1) + "-" + to_string(addr_) + language.Get("V_CHARGE_EX");
      sValue = UtilString::FloatToString(alarmValue_, 3) + "V";
      return {sName, sValue};
    case ALARM_V_DISCHARGE_TOO_SMALL:  //放电电压过小
      // sName = to_string(group_ + 1) + "-" + to_string(addr_) + "放电电压过小";
      sName = to_string(group_ + 1) + "-" + to_string(addr_) + language.Get("V_DISCHARGE_EX");
      sValue = UtilString::FloatToString(alarmValue_, 3) + "V";
      return {sName, sValue};
    case ALARM_V_EQUILIBRIUM_TOO_LARGE:  //电压均衡度过大
      // sName = to_string(group_ + 1) + "-" + to_string(addr_) + "电压均衡度过大";
      sName = to_string(group_ + 1) + "-" + to_string(addr_) + language.Get("V_IMBLANCE_EX");
      sValue = UtilString::FloatToString(alarmValue_, 3) + "V";
      return {sName, sValue};
    case ALARM_V_GROUP_TOO_LARGE:  //组电压过大
      // sName = to_string(group_ + 1) + "组电压过大";
      sName = to_string(group_ + 1) + language.Get("GV_EX");
      sValue = UtilString::FloatToString(alarmValue_, 3) + "V";
      return {sName, sValue};
    case ALARM_V_GROUP_TOO_SMALL:  //组电压过小
      // sName = to_string(group_ + 1) + "组电压过小";
      sName = to_string(group_ + 1) + language.Get("GV_IN");
      sValue = UtilString::FloatToString(alarmValue_, 3) + "V";
      return {sName, sValue};

      // 0x40 温度告警
    case ALARM_T_BATTERY_TOO_LARGE:
      // sName = to_string(group_ + 1) + "-" + to_string(addr_) + "电池温度过高";
      sName = to_string(group_ + 1) + "-" + to_string(addr_) + language.Get("BAT_TEMP_H");
      sValue = UtilString::FloatToString(alarmValue_, 1) + "℃";
      return {sName, sValue};
    case ALARM_T_BATTERY_TOO_SMALL:
      // sName = to_string(group_ + 1) + "-" + to_string(addr_) + "电池温度过低";
      sName = to_string(group_ + 1) + "-" + to_string(addr_) + language.Get("BAT_TEMP_L");
      sValue = UtilString::FloatToString(alarmValue_, 1) + "℃";
      return {sName, sValue};
    case ALARM_T_CHARGE_TOO_LARGE:
      // sName = to_string(group_ + 1) + "-" + to_string(addr_) + "电池温度变化率过高";
      sName = to_string(group_ + 1) + "-" + to_string(addr_) + language.Get("BAT_TEMP_CHANGE_RATE_H");
      sValue = UtilString::FloatToString(alarmValue_, 2) + "℃/S";
      return {sName, sValue};

      // 0x60 电流告警
    case ALARM_I_CHARGE_TOO_LARGE:
      // sName = to_string(group_ + 1) + "充电电流过大";
      sName = to_string(group_ + 1) + language.Get("I_CHARGE_EX");
      sValue = UtilString::FloatToString(alarmValue_, 2) + "A";
      return {sName, sValue};
    case ALARM_I_DISCHARGE_TOO_LARGE:
      // sName = to_string(group_ + 1) + "放电电流过大";
      sName = to_string(group_ + 1) + language.Get("I_DISCHARGE_EX");
      sValue = UtilString::FloatToString(alarmValue_, 2) + "A";
      return {sName, sValue};

      /*---以下属于系统类告警----*/
    case ALARM_T_ENV_TOO_LARGE:
      // sName = "环境温度-" + to_string(sIndex_) + "环境温度过高";
      sName = language.Get("ENV_TEMP") + "-" + to_string(sIndex_) + language.Get("ENV_TEMP_H");
      sValue = UtilString::FloatToString(alarmValue_, 1) + "℃";
      return {sName, sValue};
    case ALARM_T_ENV_TOO_SMALL:
      // sName = "环境温度-" + to_string(sIndex_) + "环境温度过低";
      sName = language.Get("ENV_TEMP") + "-" + to_string(sIndex_) + language.Get("ENV_TEMP_L");
      sValue = UtilString::FloatToString(alarmValue_, 1) + "℃";
      return {sName, sValue};

    case ALARM_BAT_COMMUNICATION_EXCEPTION:
      if (addr_ > 0x9000) {
        // sName = to_string(group_ + 1) + "-" + to_string(addr_ - 0x9000) + "电压模块通讯异常";
        sName = to_string(group_ + 1) + "-" + to_string(addr_ - 0x9000) + language.Get("V") + language.Get("MOD_COMM_F");
      } else if (addr_ > 0x8000) {
        // sName = to_string(group_ + 1) + "-" + to_string(addr_ - 0x8000) + "电流模块通讯异常";
        sName = to_string(group_ + 1) + "-" + to_string(addr_ - 0x8000) + language.Get("I") + language.Get("MOD_COMM_F");
      } else {
        // sName = to_string(group_ + 1) + "-" + to_string(addr_) + "内阻模块通讯异常";
        sName = to_string(group_ + 1) + "-" + to_string(addr_) + language.Get("R") + language.Get("MOD_COMM_F");
      }
      return {sName, sValue};

    case ALARM_BAT_MEASURE_FAIL:
      if (addr_ > 0x9000) {
        // sName = to_string(group_ + 1) + "-" + to_string(addr_ - 0x9000) + "电压模块与传感器连接故障";
        sName = to_string(group_ + 1) + "-" + to_string(addr_ - 0x9000) + language.Get("V") + language.Get("MOD_CONN_F");
      } else if (addr_ > 0x8000) {
        // sName = to_string(group_ + 1) + "-" + to_string(addr_ - 0x8000) + "电流模块与传感器连接故障";
        sName = to_string(group_ + 1) + "-" + to_string(addr_ - 0x8000) + language.Get("I") + language.Get("MOD_CONN_F");
      } else {
        // sName = to_string(group_ + 1) + "-" + to_string(addr_) + "内阻模块与传感器连接故障";
        sName = to_string(group_ + 1) + "-" + to_string(addr_) + language.Get("R") + language.Get("MOD_CONN_F");
      }
      return {sName, sValue};
    case ALARM_PORT_COMMUNICATION_EXCEPTION:
      // sName = "端口" + to_string(port_ + 1) + "端口通讯异常";
      sName = language.Get("PORT") + to_string(port_ + 1) + language.Get("PORT") + language.Get("COMM_F");
      return {sName, sValue};
    default:
      break;
  }
  return {"", ""};
}

//used for lcd
std::tuple<std::string, std::string> AlarmInfo::GetAlarmModuleAndMsg() {
  std::string lang = "lcd";
  string sModule = to_string(group_ + 1) + "-" + GetName(lang);
  string sContent = "";
  auto &language = ConfigLanguage::GetInstance();

  switch (alarmType_) {
    case ALARM_R_CHANGE_TOO_LARGE:
      sContent = language.Get("R_CHANGE_RATE_EX");
      break;
    case ALARM_R_EQUILIBRIUM_TOO_LARGE:
      sContent = language.Get("R_IMBLANCE_EX");
      break;
      // 0x20 电压告警
    case ALARM_V_FC_TOO_LARGE:  //浮充电压过大
      sContent = language.Get("V_FLOAT_EX");
      break;
    case ALARM_V_FC_TOO_SMALL:  //浮充电压过小
      sContent = language.Get("V_FLOAT_IN");
      break;
    case ALARM_V_CHARGE_TOO_LARGE:  //充电电压过大
      sContent = language.Get("V_CHARGE_EX");
      break;
    case ALARM_V_DISCHARGE_TOO_SMALL:  //放电电压过小
      sContent = language.Get("V_DISCHARGE_EX");
      break;
    case ALARM_V_EQUILIBRIUM_TOO_LARGE:  //电压均衡度过大
      sContent = language.Get("V_IMBLANCE_EX");
      break;
    case ALARM_V_GROUP_TOO_LARGE:  //组电压过大
      sContent =  language.Get("GV_EX");
      break;
    case ALARM_V_GROUP_TOO_SMALL:  //组电压过小
      sContent = language.Get("GV_IN");
      break;
      // 0x40 温度告警
    case ALARM_T_BATTERY_TOO_LARGE:
      sContent = language.Get("BAT_TEMP_H");
      break;
    case ALARM_T_BATTERY_TOO_SMALL:
      sContent = language.Get("BAT_TEMP_L");
      break;
    case ALARM_T_CHARGE_TOO_LARGE:
      sContent = language.Get("BAT_TEMP_CHANGE_RATE_H");
      break;
      // 0x60 电流告警
    case ALARM_I_CHARGE_TOO_LARGE:
      sContent = language.Get("I_CHARGE_EX");
      break;
    case ALARM_I_DISCHARGE_TOO_LARGE:
      // sName = to_string(group_ + 1) + "放电电流过大";
      sContent = language.Get("I_DISCHARGE_EX");
      break;
      /*---以下属于系统类告警----*/
    case ALARM_T_ENV_TOO_LARGE:
      // sContent = to_string(sIndex_) + language.Get("ENV_TEMP_H");
      sContent = language.Get("ENV_TEMP_H");
      break;
    case ALARM_T_ENV_TOO_SMALL:
      sContent = language.Get("ENV_TEMP_L");
      break;
    case ALARM_BAT_COMMUNICATION_EXCEPTION:
      // if (addr_ > 0x9000) {
      //   sContent = language.Get("V") + language.Get("MOD_COMM_F");
      // } else if (addr_ > 0x8000) {
      //   sContent = language.Get("I") + language.Get("MOD_COMM_F");
      // } else {
      //   sContent = language.Get("R") + language.Get("MOD_COMM_F");
      // }
      sContent = language.Get("MOD_COMM_F");
      break;
    case ALARM_BAT_MEASURE_FAIL:
      // if (addr_ > 0x9000) {
      //   sContent = language.Get("V") + language.Get("MOD_CONN_F");
      // } else if (addr_ > 0x8000) {
      //   sContent = language.Get("I") + language.Get("MOD_CONN_F");
      // } else {
      //   sContent = language.Get("R") + language.Get("MOD_CONN_F");
      // }
      sContent = language.Get("MOD_CONN_F_SHORT");
      break;
    case ALARM_PORT_COMMUNICATION_EXCEPTION:
      sModule = "端口" + to_string(port_ + 1);
      sContent = language.Get("PORT") + language.Get("COMM_F");
      break;
    default:
      break;
  }

      return {sModule, sContent};
}


std::string AlarmInfo::GetName(const std::string &lg) {
  string name = "";
    auto &language = ConfigLanguage::GetInstance();
  if (addr_ > 0x9000) {
    // name = "电压" + to_string(addr_ - 0x9000);
    name = language.Get(lg,"V") + to_string(addr_ - 0x9000);
  } else if (addr_ > 0x8000) {
    // name = "电流" + to_string(addr_ - 0x8000);
    name = language.Get(lg,"I") + to_string(addr_ - 0x8000);
  } else if (addr_ > 0) {
    // name = "内阻" + to_string(sIndex_);
    name = language.Get(lg,"R") + to_string(sIndex_);
  }

  if (alarmType_ == ALARM_T_ENV_TOO_LARGE || alarmType_ == ALARM_T_ENV_TOO_SMALL) {
    // name = "环境温度-" + to_string(addr_);
    // name = language.Get(lg,"ENV_TEMP") + "-TRIGGER_V_COLON" + to_string(addr_);
    name = language.Get(lg,"ENV_TEMP") + to_string(addr_);
  } else if (alarmType_ == ALARM_PORT_COMMUNICATION_EXCEPTION) {
    name = "XBUS" + to_string(port_ + 1);
  }

  return name;
}

int AlarmInfo::GetSensorType() {
  if (addr_ > 0x9000) {
    return 2;
  } else if (addr_ > 0x8000) {
    return 1;
  }
  return 0;
}

int AlarmInfo::GetInfoToChar(char* buf) {
  int index = 0;
  buf[index++] = port_;
  buf[index++] = group_;
  buf[index++] = (addr_ >> 0) & 0xff;
  buf[index++] = (addr_ >> 8) & 0xff;
  buf[index++] = sIndex_;
  buf[index++] = alarmType_;
  memcpy(buf + index, &alarmTime_, sizeof(int));
  index += sizeof(int);

  memcpy(buf + index, &restoreTime_, sizeof(int));
  index += sizeof(int);

  memcpy(buf + index, &alarmValue_, sizeof(float));
  index += sizeof(float);
  return index;
}

AlarmManager::AlarmManager() {
  auto& config = ConfigSystem::GetInstance();
  alarmLightTime_ = config.GetAlarmLightTime();

  saveAlarmTime_ = config.GetAlarmSaveTime();
  lastSaveTime_ = UtilTime::GetSystemTimeCount();

  //从文件读取实时告警
  OSFile file;
  string realAlarmFile = config.GetAlarmFilePath() + "/RealAlarmData";
  file.OpenNormal(realAlarmFile.c_str(), false);
  if (file.IsOpen() && file.FileSize() > 0) {
    int dataLen = file.FileSize();
    char* buf = new char[dataLen];
    file.Read(buf, dataLen);
    int index = 0;
    while (index < dataLen) {
      auto alarm = make_shared<AlarmInfo>(buf, index);
      if (alarm->restoreTime_ > 0) {
        historyAlarmList_.push_back(alarm);
      } else {
        realAlarmList_.push_back(alarm);
      }
    }
    delete buf;
  }
  file.Close();  //先关闭，后删除文件。其余地方会根据OSFile 析构自动关闭句柄
  FileTool::RemoveFile(realAlarmFile.c_str());
  //启动线程
  thread trdWork(&AlarmManager::workLoop, this);
  threads_.push_back(std::move(trdWork));
}

AlarmManager::~AlarmManager() {
    running_ = false;
    for(auto &item: threads_){
        if(item.joinable()){
            item.join();
        }
    }

    threads_.clear();
    SPDLOG_INFO("G3000Manager exit success");
}

std::mutex AlarmManager::mgrMutex_;

AlarmManager& AlarmManager::GetInstance() {
  std::unique_lock<std::mutex> lock(mgrMutex_);
  static AlarmManager alarm;
  return alarm;
}

void AlarmManager::AddAlarm(std::shared_ptr<Xbat::AlarmInfo> alarm) {
  {
    std::unique_lock<mutex> lk(mtxRealAlarm_);
    for (auto a : realAlarmList_) {
      if (a->port_ == alarm->port_ && a->addr_ == alarm->addr_ &&
          a->alarmType_ == alarm->alarmType_ &&
          a->group_ == alarm->group_) {
        return;
      }
    }
    realAlarmList_.push_back(alarm);
    SaveAlarm();
  }

  auto xbus = XbusManager::GetInstance().GetXbus(alarm->port_);
  if (xbus && alarm->addr_ != 0) {
    auto sensor = xbus->GetSensor(alarm->addr_);
    if (sensor) {
      char cmd = alarm->GetAlarmCmd();
      if (cmd != 0) {
        sensor->SetAlarm(cmd);
      }
    }
  }
}

void AlarmManager::DelAlarm(int port, int addr) {
  {
    std::unique_lock<mutex> lk(mtxRealAlarm_);
    list<shared_ptr<AlarmInfo>>::iterator iter = realAlarmList_.begin();
    for (; iter != realAlarmList_.end();) {
      if ((*iter)->port_ == port && (*iter)->addr_ == addr) {
        realAlarmList_.erase(iter++);
      } else {
        ++iter;
      }
    }
  }

  //下发灭灯
  auto xbus = XbusManager::GetInstance().GetXbus(port);
  if (xbus && addr != 0) {
    auto sensor = xbus->GetSensor(addr);
    if (sensor) {
      auto [status, atime] = sensor->GetAlarmStatus();
      if (status != 0) {
        sensor->SetAlarm(0xB0, false);
      }
    }
  }
}

void AlarmManager::DelAlarm(int group) {
  list<shared_ptr<AlarmInfo>> delAlarm;
  list<shared_ptr<AlarmInfo>>::iterator iter;
  {
    std::unique_lock<mutex> lk(mtxRealAlarm_);
    iter = realAlarmList_.begin();
    for (; iter != realAlarmList_.end();) {
      if ((*iter)->group_ == group) {
        delAlarm.push_back(*iter);
        realAlarmList_.erase(iter++);
      } else {
        ++iter;
      }
    }
  }

  iter = delAlarm.begin();
  for (; iter != delAlarm.end(); iter++) {
    //下发灭灯
    auto xbus = XbusManager::GetInstance().GetXbus((*iter)->port_);
    if (xbus && (*iter)->addr_ != 0) {
      auto sensor = xbus->GetSensor((*iter)->addr_);
      if (sensor) {
        auto data = sensor->GetAlarmStatus();
        int stauts = std::get<0>(data);
        if (stauts != 0) {
          sensor->SetAlarm(0xB0, false);
          this_thread::sleep_for(10ms);
        }
      }
    }
  }

  lastSaveTime_ = 0;
}

void AlarmManager::SaveAlarm() { lastSaveTime_ = 0; }

void AlarmManager::ResAlarm(int group, Xbat::AlarmType type) {
  std::unique_lock<mutex> lk(mtxRealAlarm_);
  list<shared_ptr<AlarmInfo>>::iterator iter = realAlarmList_.begin();
  for (; iter != realAlarmList_.end();) {
    auto alarm = *iter;
    if (alarm->group_ == group && alarm->alarmType_ == type) {
      realAlarmList_.erase(iter++);
      alarm->restoreTime_ = UtilTime::GetSystemTimeCount();
      std::unique_lock<mutex> lk(mtxHistoryAlarm_);
      historyAlarmList_.push_back(alarm);
    } else {
      ++iter;
    }
  }
}

void AlarmManager::ResAlarm(int port, int addr, AlarmType type) {
  int isFindOtherAlarm = false;
  {
    std::unique_lock<mutex> lk(mtxRealAlarm_);
    list<shared_ptr<AlarmInfo>>::iterator iter = realAlarmList_.begin();
    for (; iter != realAlarmList_.end();) {
      auto alarm = *iter;
      if (alarm->port_ == port && alarm->addr_ == addr) {
        if (alarm->alarmType_ == type) {
          realAlarmList_.erase(iter++);
          alarm->restoreTime_ = UtilTime::GetSystemTimeCount();
          std::unique_lock<mutex> lk(mtxHistoryAlarm_);
          historyAlarmList_.push_back(alarm);
        } else {
          isFindOtherAlarm = true;  //存在相同模块的不同类型告警
          ++iter;
        }
      } else {
        ++iter;
      }
    }
  }

  if (!isFindOtherAlarm) {  //当模块中已经没有其他告警时，下发灭灯命令
    auto xbus = XbusManager::GetInstance().GetXbus(port);
    if (xbus && addr != 0) {
      auto sensor = xbus->GetSensor(addr);
      if (sensor) {
        auto data = sensor->GetAlarmStatus();
        int stauts = std::get<0>(data);
        if (stauts != 0) {
          SPDLOG_DEBUG("SetAlarm port:{0}, addr:{1}, 0xb0", port, addr);
          sensor->SetAlarm(0xB0);
        }
      }
    }
  }
}

int AlarmManager::GetAlarmTime() { return alarmLightTime_; }

int AlarmManager::SetAlarmTime(int time) {
  alarmLightTime_ = time;
  auto& config = ConfigSystem::GetInstance();
  config.SetAlarmLightTime(time);
  list<shared_ptr<AlarmInfo>> alarmList;
  {
    std::unique_lock<mutex> lk(mtxRealAlarm_);
    alarmList = realAlarmList_;
  }
  //设置告警时长后重新计时
  for (auto alarm : alarmList) {
    int port = alarm->port_;
    int addr = alarm->addr_;
    auto xbus = XbusManager::GetInstance().GetXbus(port);
    if (xbus) {
      auto sensor = xbus->GetSensor(addr);
      if (sensor) {
        auto data = sensor->GetAlarmStatus();
        int stauts = std::get<0>(data);
        if (stauts != 0) {
          sensor->UpdateAlarmLigthTime();
        }
      }
    }
  }
  return 0;
}

int AlarmManager::SetAlarmSensorLigth(int status) {
  SPDLOG_DEBUG("SetAlarmSensorLigth status:{0}", status);
  list<shared_ptr<AlarmInfo>> alarmList;
  {
    std::unique_lock<mutex> lk(mtxRealAlarm_);
    alarmList = realAlarmList_;
  }
  for (auto alarm : alarmList) {
    int port = alarm->port_;
    int addr = alarm->addr_;
    auto xbus = XbusManager::GetInstance().GetXbus(port);
    if (xbus && addr != 0) {
      auto sensor = xbus->GetSensor(addr);
      if (sensor) {
        sensor->UpdateAlarmLigthTime();
        if (status) {
          char cmd = alarm->GetAlarmCmd();
          if (cmd != 0) {
            sensor->SetAlarm(cmd);
          } else {
            SPDLOG_INFO("GetAlarmCmd error, type:{0}", alarm->alarmType_);
          }
        } else {
          sensor->SetAlarm(0xB0);
        }
        std::this_thread::sleep_for(
            std::chrono::milliseconds(10));  //命令之间间隔
      }
    }
  }
  return 0;
}

json AlarmManager::GetRealTimeAlarm(int group, int size, int num, const std::string & lg) {
  json jsData;
  json jsList = json::array();

  int iCount = 0;
  int start = (num - 1) * size;
  int end = num * size;
  std::unique_lock<mutex> lk(mtxRealAlarm_);
  realAlarmList_.sort(sortAlarmTime);
  for (auto alarm : realAlarmList_) {
    if (group != XBAT_MAX_GROUP_NUM &&
        group != alarm->group_) {  // 16:查询所有组、环境告警、端口通讯故障告警
                                   // 0~15：查询单个组
      continue;
    }
    iCount++;
    if (iCount <= start || iCount > end) {
      continue;
    }
    json js;
    js["id"] = iCount;
    js["sensor_address"] = alarm->sIndex_;
    js["alarm_content"] = alarm->GetContent(lg);
    js["alarm_status"] = alarm->restoreTime_ > 0 ? 0 : 1;
    js["alarm_time"] = alarm->alarmTime_;
    js["alarm_recover_time"] = alarm->restoreTime_;
    if (alarm->group_ >= 0) {
      js["group"] = alarm->group_;
    }
    if (alarm->port_ >= 0) {
      js["port"] = alarm->port_;
    }
    if (alarm->addr_ > 0) {
      js["sensor_type"] = alarm->GetSensorType();
      js["addr_num"] = alarm->GetName(lg);
    }
    jsList.push_back(js);
  }
  jsData["list"] = jsList;
  jsData["total"] = iCount;
  return jsData;
}

void AlarmManager::GetRealTimeAlarm(
    int group, std::list<std::shared_ptr<Xbat::AlarmInfo>>& alarmList) {
  std::unique_lock<mutex> lk(mtxRealAlarm_);
  realAlarmList_.sort(sortAlarmTime);
  for (auto alarm : realAlarmList_) {
    if (group == XBAT_MAX_GROUP_NUM || group == alarm->group_) {
    // if ( group == alarm->group_) {
      alarmList.push_back(alarm);
    }
  }
}

 std::tuple<std::shared_ptr<AlarmInfo>, int> AlarmManager::GetSpecificRealTimeAlarm(int group, int n){
  int count = 0;
  std::shared_ptr<AlarmInfo> ret = nullptr;

  std::unique_lock<mutex> lk(mtxRealAlarm_);
  realAlarmList_.sort(sortAlarmTime);
  for (auto alarm : realAlarmList_) {
    if (group == XBAT_MAX_GROUP_NUM || group == alarm->group_) {  // 16:查询网关的,与分组告警无关.
      if(count == n){
        ret = alarm;
      }
      count++;
    }
  }
  return {ret,count};
}

json AlarmManager::GetHistoryAlarm(int group, int sTime, int eTime, int size,
                                   int num, const std::string& lg) {
  json jsData;
  json jsList = json::array();

  list<shared_ptr<AlarmInfo>> history;

  //从本地获取告警记录
  {
    std::unique_lock<mutex> lk(mtxHistoryAlarm_);
    for (auto alarm : historyAlarmList_) {
      if (group != XBAT_MAX_GROUP_NUM &&
          group != alarm->group_) {  // 16:查询所有组、环境告警、端口通讯故障告警 0~15：查询单个组
        continue;
      }
      if ((sTime > 0 && alarm->alarmTime_ < sTime) ||
          (eTime > 0 && alarm->alarmTime_ > eTime)) {
        continue;
      }
      history.push_back(alarm);
    }
  }

  //从文件读取告警记录
  OSFile file;
  string historyAlarmFile = ConfigSystem::GetInstance().GetAlarmFilePath() + "/HistoryAlarm";
  file.OpenNormal(historyAlarmFile.c_str(), true);
  if (file.IsOpen() && file.FileSize() > 0) {
    int dataLen = file.FileSize();
    char buf[1000] = {0};
    int offset = 0;
    int bufOff = 0;
    while (true) {
      int len = 1000 - bufOff;
      if (dataLen - offset < len) {
        len = dataLen - offset;
      }
      file.Read(buf + bufOff, len, offset);
      offset += len;
      len += bufOff;
      bufOff = 0;
      int index = 0;
      int alarmLen = 0;
      while (index < len) {
        auto alarm = make_shared<AlarmInfo>(buf, index);
        if (alarmLen == 0) {
          alarmLen = index;
        }
        if (index > len) {
          bufOff = alarmLen - (index - len);
          memmove(buf, buf + (len - bufOff), bufOff);
          break;
        }
        if (group != XBAT_MAX_GROUP_NUM &&
            group != alarm->group_) {  // 16:查询所有组、环境告警、端口通讯故障告警 0~15：查询单个组
          continue;
        }
        if ((sTime > 0 && alarm->alarmTime_ < sTime) ||
            (eTime > 0 && alarm->alarmTime_ > eTime)) {
          continue;
        }
        history.push_back(alarm);
      }
      if (offset >= dataLen) {
        break;
      }
    }
  }

  history.sort(sortRestoreTime);

  int start = (num - 1) * size;
  int end = num * size;
  int index = 0;
  for (auto alarm : history) {
    index++;
    if (index <= start || index > end) {
      continue;
    }
    json js;
    js["id"] = index;
    js["port"] = alarm->port_;
    js["group"] = alarm->group_;
    js["addr_num"] = alarm->GetName(lg);
    js["alarm_content"] = alarm->GetContent(lg);
    js["alarm_status"] = alarm->restoreTime_ > 0 ? 0 : 1;
    js["alarm_time"] = alarm->alarmTime_;
    js["alarm_recover_time"] = alarm->restoreTime_;
    jsList.push_back(js);
  }
  jsData["list"] = jsList;
  jsData["total"] = history.size();
  return jsData;
}

void AlarmManager::GetHistoryAlarm(int group, int sTime, int eTime,
                                   std::string filePath, const std::string& lg) {
  list<shared_ptr<AlarmInfo>> history;
  //从文件读取告警记录
  OSFile file;
  string historyAlarmFile =
      ConfigSystem::GetInstance().GetAlarmFilePath() + "/HistoryAlarm";
  file.OpenNormal(historyAlarmFile.c_str(), false);
  auto &language = ConfigLanguage::GetInstance();
  if (file.IsOpen() && file.FileSize() > 0) {
    int dataLen = file.FileSize();
    char buf[32768] = {0};  // 32k
    int offset = 0;
    int bufOff = 0;
    while (true) {
      int len = 32768 - bufOff;
      if (dataLen - offset < len) {
        len = dataLen - offset;
      }
      file.Read(buf + bufOff, len, offset);
      offset += len;
      len += bufOff;
      bufOff = 0;
      int index = 0;
      int alarmLen = 0;
      while (index < len) {
        auto alarm = make_shared<AlarmInfo>(buf, index);
        if (alarmLen == 0) {  //计算一个告警所需长度
          alarmLen = index;
        }
        if (index > len) {
          bufOff = alarmLen - (index - len);
          memmove(buf, buf + (len - bufOff), bufOff);
          break;
        }
        if (group != XBAT_MAX_GROUP_NUM &&
            group != alarm->group_) {  // 16:查询所有组、环境告警、端口通讯故障告警 0~15：查询单个组
          continue;
        }
        if ((sTime > 0 && alarm->alarmTime_ < sTime) ||
            (eTime > 0 && alarm->alarmTime_ > eTime)) {
          continue;
        }
        history.push_back(alarm);
      }
      if (offset >= dataLen) {
        break;
      }
    }
  }

  //从本地获取告警记录
  {
    std::unique_lock<mutex> lk(mtxHistoryAlarm_);
    for (auto alarm : historyAlarmList_) {
      if (group != XBAT_MAX_GROUP_NUM &&
          group != alarm->group_) {  // 16:查询所有组、环境告警、端口通讯故障告警 0~15：查询单个组
        continue;
      }
      if ((sTime > 0 && alarm->alarmTime_ < sTime) ||
          (eTime > 0 && alarm->alarmTime_ > eTime)) {
        continue;
      }
      history.push_back(alarm);
    }
  }

  // string content = "序号,电池组号,模块地址编号,告警内容,告警时间,恢复时间,当前状态\n";
  string content = language.Get(lg,"ALARM_HEAD") ;
  int iCount = 0;
  history.sort(sortRestoreTime);
  for (auto alarm : history) {
    iCount++;
    string sGroup = "";
    if (alarm->group_ < XBAT_MAX_GROUP_NUM) {
      sGroup = to_string(alarm->group_ + 1);
    }
    string info = alarm->GetContent(lg);
    auto s = info.find(",");
    if (s != string::npos) {
      info.replace(s, 1, ".");
    }
    content += to_string(iCount) + "," + sGroup + "," + alarm->GetName(lg) + "," + info + ",";
    content += UtilTime::TimestampToString((time_t)alarm->alarmTime_, 0) + ",";
    content += UtilTime::TimestampToString((time_t)alarm->restoreTime_, 0) + ",";
    content += alarm->restoreTime_ > 0 ? language.Get(lg, "R_NORMAL") : language.Get(lg, "ACTIVE");
    content += "\n";

    if (content.size() > 65536) {  // 64k
      fstream out(filePath, ios::out | ios::binary | ios::app);
      if (out.is_open()) {
        out.write(content.c_str(), content.size());
        out.close();
        content.clear();
        content.shrink_to_fit();
      }
    }
  }
  if (content.size() > 0) {
    fstream out(filePath, ios::out | ios::binary | ios::app);
    if (out.is_open()) {
      out.write(content.c_str(), content.size());
      out.close();
      content = "";
    }
  }
}

void AlarmManager::DelHistoryAlarm(){
  //从本地获取告警记录
  {
    std::unique_lock<mutex> lk(mtxHistoryAlarm_);
    historyAlarmList_.clear();
  }
  std::string h_alarms = ConfigSystem::GetInstance().GetAlarmFilePath() + "/HistoryAlarm";
  std::string rm_h_alarm = "rm -rf " + h_alarms;
  Exec::Run(rm_h_alarm.c_str());
}

int AlarmManager::GetAlarmSize(Xbat::AlarmType type) {
  int iCount = 0;
  std::unique_lock<mutex> lk(mtxRealAlarm_);
  for (auto alarm : realAlarmList_) {
    if (alarm->alarmType_ == type) {
      iCount++;
    }
  }
  return iCount;
}

int AlarmManager::GetAlarmSize(int port, int addr, Xbat::AlarmType type) {
  int iCount = 0;
  std::unique_lock<mutex> lk(mtxRealAlarm_);
  for (auto alarm : realAlarmList_) {
    if (alarm->alarmType_ == type && alarm->port_ == port &&
        alarm->addr_ == addr) {
      iCount++;
    }
  }
  return iCount;
}

void AlarmManager::workLoop() {
  std::this_thread::sleep_for(2000ms);
  while (running_) {
    std::this_thread::sleep_for(500ms);

    //处理告警灭灯
    list<shared_ptr<AlarmInfo>> alarmList;
    {
      std::unique_lock<mutex> lk(mtxRealAlarm_);
      alarmList = realAlarmList_;
    }
    for (auto alarm : alarmList) {
      char cmd = alarm->GetAlarmCmd();
      if (cmd == 0) {  //不需要灭灯的告警类型
        continue;
      }
      int port = alarm->port_;
      int addr = alarm->addr_;
      auto xbus = XbusManager::GetInstance().GetXbus(port);
      if (xbus) {
        auto sensor = xbus->GetSensor(addr);
        if (sensor) {
          auto [stauts, aTime] = sensor->GetAlarmStatus();
          if (stauts != 0 &&
              UtilTime::GetSystemTimeCount() - aTime > alarmLightTime_ * 60) {
            SPDLOG_DEBUG("SetAlarm port:{0}, addr:{1}, 0xb0", port, addr);
            sensor->SetAlarm(
                0xB0);  //模块处于亮灯状态，且超过告警亮灯时长，清除告警
          }
        }
      }
    }

    //定时将告警存储到文件
    if (UtilTime::GetSystemTimeCount() - lastSaveTime_ > saveAlarmTime_) {
      lastSaveTime_ = UtilTime::GetSystemTimeCount();
      char* buf = nullptr;
      int len = 0;
      for (auto alarm : alarmList) {
        if (buf == nullptr) {
          char temp[128];
          int size = alarm->GetInfoToChar(temp);
          buf = new char[alarmList.size() * size + 1];
        }
        if (buf) {
          len += alarm->GetInfoToChar(buf + len);
        }
      }
      auto& cfg = ConfigSystem::GetInstance();
      string realAlarmFile = cfg.GetAlarmFilePath();
      if (!FileTool::PathExists(realAlarmFile.c_str())) {
        FileTool::MakeParentPath(realAlarmFile.c_str());
      }
      if (buf != nullptr) {
        realAlarmFile += "/RealAlarmData";
        fstream out(realAlarmFile, ios::out | ios::binary);
        if (out.is_open()) {
          out.write(buf, len);
          out.close();
        }
        delete []buf;
        buf = nullptr;
      }

      len = 0;

      {
        std::unique_lock<mutex> lk(mtxHistoryAlarm_);
        for (auto alarm : historyAlarmList_) {
          if (buf == nullptr) {
            char temp[128];
            int size = alarm->GetInfoToChar(temp);
            buf = new char[historyAlarmList_.size() * size + 1];
          }
          if (buf) {
            len += alarm->GetInfoToChar(buf + len);
          }
        }
        historyAlarmList_.clear();
      }

      if (buf != nullptr) {
        string historyAlarmFile = cfg.GetAlarmFilePath() + "/HistoryAlarm";
        fstream out(historyAlarmFile, ios::out | ios::binary | ios::app);
        if (out.is_open()) {
          out.write(buf, len);
          out.close();
        }
        delete []buf;
        buf = nullptr;
      }
    }
  }
}

}  // namespace Xbat
