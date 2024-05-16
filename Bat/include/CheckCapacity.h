#pragma once

#include <Group.h>
#include <XbatDefine.h>

#include <cinatra/nlohmann_json.hpp>
#include <memory>

using json = nlohmann::json;
using namespace std;

namespace Xbat {

struct CheckParam{
  int group;
  float dischage_i;
  int stop_cap;
  float stop_bat_v;
  float stop_time_len;
  float stop_group_v;
  float stop_bat_t;
};

struct CheckStatus{
  int group;
  float dcdc_temp;
  float k1_r;
  float k1_i;
  float d1_v;
  float d1_i;
  bool k1_status;
  ChargeStatus status;
  bool k1_alarm;
  bool d1_alarm;
  float bat_cap;
  float discharge_cap;
  float v_main;
  float bat_v_min;
  float bat_t_max;
  int64_t time_start;
  int64_t time_stop;

};

class CheckCapacity {
  public:
    static CheckCapacity &GetInstance();

  private:
    CheckCapacity();
    ~CheckCapacity();
    CheckCapacity(const CheckCapacity &) = delete;
    CheckCapacity &operator=(const CheckCapacity &) = delete;

  public:
    int DevCheck();
    int PreCheck(std::shared_ptr<CheckParam> param);
    int StartCheck(std::shared_ptr<CheckParam> param);
    int StopCheck(int group);
    CheckStatus GetCheckStatus(int group);

  private:
    int64_t time_start;
    int64_t time_stop;
    bool dcdc_status;
//  mutex mtxGroups_;
};
}  // namespace Xbat
//初始化流程：从配置文件中读取组的配置信息，创建组对象
