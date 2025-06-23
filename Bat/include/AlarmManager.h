#pragma once

#include <cinatra/nlohmann_json.hpp>
#include <list>
#include <map>
#include <mutex>
#include <atomic>
#include <thread>
using json = nlohmann::json;

namespace Xbat {
enum AlarmType {
  // 0x00，内阻告警
  ALARM_R_CHANGE_TOO_LARGE,       //内阻变化率过大 0
  ALARM_R_EQUILIBRIUM_TOO_LARGE,  //内阻均衡度过大 1

  //电压告警
  ALARM_V_FC_TOO_LARGE,           //浮充电压过大 2
  ALARM_V_FC_TOO_SMALL,           //浮充电压过小 3
  ALARM_V_CHARGE_TOO_LARGE,       //充电电压过大 4
  ALARM_V_DISCHARGE_TOO_SMALL,    //放电电压过小 5
  ALARM_V_EQUILIBRIUM_TOO_LARGE,  //电压均衡度过大 6
  ALARM_V_GROUP_TOO_LARGE,        //组电压过大 7
  ALARM_V_GROUP_TOO_SMALL,        //组电压过小 8

  //温度告警
  ALARM_T_BATTERY_TOO_LARGE,  //电池温度过高 9
  ALARM_T_BATTERY_TOO_SMALL,  //电池温度过低 10

  //电流告警
  ALARM_I_CHARGE_TOO_LARGE,     //充电电流过大 11
  ALARM_I_DISCHARGE_TOO_LARGE,  //放电电流过大 12

  //模块控制休眠、唤醒失败
  ALARM_SENSOR_SLEEP_FAIL,
  ALARM_SENSOR_AWAKEN_FAIL,

  /*---以下属于系统类告警----*/
  ALARM_T_ENV_TOO_LARGE,               //环境温度过高
  ALARM_T_ENV_TOO_SMALL,               //环境温度过低
  ALARM_BAT_COMMUNICATION_EXCEPTION,   //通讯失败
  ALARM_BAT_MEASURE_FAIL,              //采集失败
  ALARM_PORT_COMMUNICATION_EXCEPTION,  //端口通讯失败

  ALARM_T_CHARGE_TOO_LARGE,  //单节电池温度变化率过大
};

class AlarmInfo {
 public:
  AlarmInfo(const char* buf, int& index);
  AlarmInfo(int port, int addr, int group, int sIndex, AlarmType type,
            float value);
  ~AlarmInfo();
  char GetAlarmCmd();
  std::string GetContent(const std::string &lg = "zh-CN");
  std::tuple<std::string, std::string> GetAlarmData();  // LCD 显示使用
  std::string GetName(const std::string &lg);
  int GetSensorType();
  int GetInfoToChar(char* buf);
  std::tuple<std::string, std::string> GetAlarmModuleAndMsg();  // new LCD 显示使用

 public:
  int port_;             //端口号
  int addr_;             //传感器地址
  int group_;            //组号
  int sIndex_;           //组内索引
  int alarmTime_;        //告警时间
  int restoreTime_;      //恢复时间
  AlarmType alarmType_;  //告警类型
  float alarmValue_;
};

class AlarmManager {
 private:
  AlarmManager();

  ~AlarmManager();

  AlarmManager(const AlarmManager&) = delete;

  AlarmManager& operator=(const AlarmManager&) = delete;

 public:
  static AlarmManager& GetInstance();

  //获取实时告警数据，返回json
  json GetRealTimeAlarm(int group, int size, int num,const std::string& lg = "zh-CN");
  //获取实时数据，返回结构体，用于LED显示
  void GetRealTimeAlarm(int group, std::list<std::shared_ptr<AlarmInfo>>& alarmList);

  //return alarm_ptr and alarm_size
  std::tuple<std::shared_ptr<AlarmInfo>, int> GetSpecificRealTimeAlarm(int group, int n);
  //获取历史告警数据，返回json
  json GetHistoryAlarm(int group, int sTime, int eTime, int size, int num, const std::string& lg = "zh-CN");
  //导出历史告警数据
  void GetHistoryAlarm(int group, int sTime, int eTime, std::string filePath, const std::string &lg = "zh-CN");
  void DelHistoryAlarm();
  //获取实时告警数，用于判断网关是否处于告警状态和LED显示网关当前告警数量
  int GetAlarmSize() { return realAlarmList_.size(); };
  //获取指定告警类型的实时告警数量
  int GetAlarmSize(AlarmType type);
  //获取指定端口、地址码、告警类型的告警数量，用于判断当前模块是否有告警
  int GetAlarmSize(int port, int addr, AlarmType type);

  void AddAlarm(std::shared_ptr<AlarmInfo> alarm);  //添加告警
  void DelAlarm(int port, int addr);  //删除告警（删除组或编辑组时，已不存在的电池告警直接删除）
  void DelAlarm(int group);  //删除告警（删除组或编辑组时，已不存在的电池告警直接删除）
  void SaveAlarm();

  void ResAlarm(int group, AlarmType type);           //恢复告警
  void ResAlarm(int port, int addr, AlarmType type);  //恢复告警

  int GetAlarmTime();  //获取告警亮灯时长

  int SetAlarmTime(int time);  //设置告警亮灯时长

  int SetAlarmSensorLigth(int status);  //设置告警模块亮灯、灭灯

 private:
  void workLoop();

  static std::mutex mgrMutex_;

  int alarmLightTime_;  //告警亮灯时长

  std::mutex mtxRealAlarm_;
  std::list<std::shared_ptr<AlarmInfo>> realAlarmList_;

  std::mutex mtxHistoryAlarm_;
  std::list<std::shared_ptr<AlarmInfo>> historyAlarmList_;

  int saveAlarmTime_;  //定时存储告警数据时间间隔
  int lastSaveTime_;   //上一次存储时间
    std::atomic<bool> running_ = true;
    std::vector<std::thread> threads_;
};

}  // namespace Xbat