#pragma once

#include <Group.h>
#include <XbatDefine.h>

#include <cinatra/nlohmann_json.hpp>
#include <memory>
#include <Transfer/DCDCManager.h>

using json = nlohmann::json;
using namespace std;

namespace Xbat {
struct CheckParam{
  int group = 0;
  float i_discharge = 0.0;
  float vol_discharge = 0.0;
  float v_group_thr = 0.0;
  float v_bat_thr = 0.0;
  float t_bat_thr = 0.0;
  float time_discharge = 0.0;
};

// enum CapCheckStatus { FULL_CHARGE, DISCHARGE, CHARGE, CAP_PRE_CHECK, CAP_DISCHARGE, CHARGE_WAIT, CAP_CHARGE };
// const string CapCheckStatusName[7] = {"在线浮充","在线放电","在线充电","核容自检","核容放电","补充等待","核容充电"};
enum PreCheckStatus { PRE_SUCCESS };
const string PreCheckStatusName[7] = {"成功","检测中","在线充电","核容自检","核容放电","补充等待","核容充电"};

enum CapCheckFailed { NO_FAILED,BAT_V_AB, BAT_T_AV };
const string CapCheckFailedName[7] = {"在线浮充","在线放电","在线充电","核容自检","核容放电","补充等待","核容充电"};

// struct CapCheckInfo{
//   int group;
//   float r_k1;
//   float i_k1;
//   float v_d1;
//   float i_d1;
//   string k1_status;
//   string k2_k3_status;
//   CapCheckStatus status;
//   string check_status;
//   string alarm_k1;
//   string alarm_d1;
//   float volume;
//   float volume_dis;
//   float v_group;
//   float i_group;    //AI
//   float v_bus;
//   float v_bat_min;
//   float t_bat_max;
//   int64_t time_start;
//   int64_t time_stop;
//   float temp_inner;
//   float i_load; //group 的i电流
// };

struct KdCheckInfo{
  int group = 0;
  float i_discharge = 0.0;
  float vol_discharge = 0.0;
  float v_group_thr = 0.0;
  float v_bat_thr = 0.0;
  float t_bat_thr = 0.0;
  float time_discharge = 0.0;
};

class CheckCapRecode {
 public:
  CheckCapRecode(const char* buf, int& index);
  CheckCapRecode(int group, int64_t startT, int total,int success, int failure):
     group_(group), startTime_(startT), total_(total), success_(success), failure_(failure){};
  ~CheckCapRecode();
  int InfoToChar(char* buf);
  static int size();

 public:
  int group_;                   //组号
  int64_t startTime_ = 0;       //内阻测试开始时间
  int64_t end7Time_ = 0;       //内阻测试开始时间
  int total_ = 0;               //总模块数
  int success_ = 0;            //成功个数
  int failure_ = 0;            //失败个数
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
    // json GetCheckParamJson(const int gno);
    int SetParam(const CheckParam& param);
    CheckParam GetParam(int gno);
      //async add cget check status, net thread ,ke chongru
    bool PreCheck(int gno);
    void KdCheck();
    void CapCheck();
    void CheckStop();

    //对外提供kd测试开始的接口,开启新线程
    int StartKdCheck(int gno);
    int StartCheck(int gno);
    int StopCheck(int gno);
    PreCheckStatus GetKdChectInfo(int gno);

    Transfer::CapCheckInfo GetCheckInfo(int gno);
    int DevCheck();

    void RefreshCheckData();
    void SetDebugParam(const DebugParam &param);
    bool HasCapCheckDevice();
    int GetCapCheckGno();
    float GetIAi();

  private:
    Transfer::CapCheckStatus GetCheckStatus(int gno);
    int64_t time_start;
    int64_t time_stop;
    bool dcdc_status;
    CheckParam check_param[2];
    Transfer::CapCheckStatus check_status[2];
    // CapCheckInfo check_info;
    //当前核容分组
    int32_t group_no;
    CapCheckFailed cap_check_failed;
};

}  // namespace Xbat
//初始化流程：从配置文件中读取组的配置信息，创建组对象
