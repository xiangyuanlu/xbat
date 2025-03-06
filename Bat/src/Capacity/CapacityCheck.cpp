#include "Capacity/CapacityCheck.h"
#include "Capacity/DcManager.h"
#include "Capacity/RecordManager.h"
#include "fmt/format.h"
#include <ConfigGlobal.h>
#include <ConfigGpio.h>
#include <math.h>
#include <UtilString.h>
#include <OpenXLSX.hpp>
#include <unistd.h>
#include "NorthManager.h"
#include <ConfigNorth.h>

using json = nlohmann::json;
using namespace std;

namespace Xbat {
namespace Capacity {


static const string PARAM_GROUP_ID = "1_0_1";
static const string PARAM_GROUP_NAME = "1_0_1";

// enum CapCheckStates {IDLE, STOP, PRE_CHECK, K1K2, D1, FULL_CHARGE, DISCHARGE, CHARGE, CAP_PRE_CHECK, CAP_DISCHARGE, CHARGE_WAIT, CAP_CHARGE };
// unordered_map<CapCheckStates, shared_ptr<StateBiz>,EnumClassHash > states_;

CapacityCheck::CapacityCheck(){
  auto idle = std::make_shared<StateIdle>();
  states_[CapCheckStates::STOP] = idle;
  states_[CapCheckStates::IDLE] = idle;
  auto kk = std::make_shared<StateK>();
  states_[CapCheckStates::K1K2] = kk;
  auto d1 = std::make_shared<StateD1>();
  states_[CapCheckStates::D1] = d1;
  auto fdis = std::make_shared<StateFrontDischarge>();
  states_[CapCheckStates::CAP_PRE_DISCHARGE] = fdis;
  auto dis = std::make_shared<StateDischarge>();
  states_[CapCheckStates::CAP_DISCHARGE] = dis;
  auto charge = std::make_shared<StateCharge>();
  states_[CapCheckStates::CAP_CHARGE] = charge;
  auto charge_small = std::make_shared<StateChargeSmall>();
  states_[CapCheckStates::CHARGE_SMALL] = charge_small;
  auto charge_const_i = std::make_shared<StateChargeConstI>();
  states_[CapCheckStates::CHARGE_CONST_I] = charge_const_i;
  auto charge_const_v = std::make_shared<StateChargeConstV>();
  states_[CapCheckStates::CHARGE_CONST_V] = charge_const_v;
  thread workThread(&CapacityCheck::workLoop, this);
  thread ebThread(&CapacityCheck::EmergencyButton, this);
  // thread teleThread(&CapacityCheck::InitAllTelemetry, this);
  thread initStateThread(&CapacityCheck::InitState, this);

  threads_.push_back(std::move(ebThread));
  threads_.push_back(std::move(workThread));
  threads_.push_back(std::move(initStateThread));

  // DcManager& dc_mgr = DcManager::GetInstance();
  valuePushMax_ = Config::ConfigGlobal::GetInstance().GetValuePushMax();
  // InitTelemetry();
  InitParam();
  RecordManager::GetInstance();
  state_cur_ = states_[CapCheckStates::IDLE];
}

CapacityCheck::~CapacityCheck(){
    running_ = false;
    for(auto &item: threads_){
        if(item.joinable()){
            item.join();
        }
    }

    threads_.clear();
    SPDLOG_INFO("DcManager exit success");
}

CapacityCheck &CapacityCheck::GetInstance() {
    static CapacityCheck mng;
    return mng;
}

void CapacityCheck::InitGroup1Telemetry(){

  std::this_thread::sleep_for(15000ms);
  GroupManager& grp_mgr = GroupManager::GetInstance();
  auto[aa,bb] = DcManager::GetInstance().GetDcCount();
  if(0 == aa&& 0 == bb){
    return;
  }
    string pid = "0_" + to_string( XBAT_MAX_GROUP_NUM+2);
    //name begin from group-1, but id begin from 18
    auto telem = std::make_shared<Telemetry>("project_root", pid, "Bat-Capacity_1",
            [&]() -> shared_ptr<Metric> {
                return make_shared<Metric>(1);
    });

    telem->SetBordType("2.4.9.1.1.3.17");
    mpTelemetry_[pid] = telem;
    MetricManager::GetInstance().AddTelemetry(telem);

    AddTelemetry(pid, "2_1001_0", "组1系统工作状态", "int", "", [&]() -> shared_ptr<Metric> {
      int sts = GetCheckInfo(0).charge_status;
      if (sts < ChargeStatus::CAP_CHECK){
        auto group = GroupManager::GetInstance().GetGroup(0);
        if (nullptr != group ){
          sts = group->GetGroupChargeStatus();
        }
      }
      return make_shared<Metric>(sts, 1);
    });

    // AddTelemetry(pid, "2_1001_0", "组1系统工作状态", "int", "", [&]() -> shared_ptr<Metric> {
    //   return make_shared<Metric>(check_info_[0].charge_status, 1);
    // });

    AddTelemetry(pid, "2_1002_0", "组1K1开关状态", "int", "", [&]() -> shared_ptr<Metric> {
      int s = 0;
      int charge_s = check_info_[0].charge_status;
      int check_s = check_info_[0].check_status;
      if(charge_s < 6){
        s = 1;
        if(Capacity::CapCheckStates::K1K2 != check_s && CAP_CHECK == charge_s){
            s = 0;
        }
      }
      return make_shared<Metric>(s, 1);
    });

    AddTelemetry(pid, "2_1003_0", "组1K2,K3开关状态", "int", "", [&]() -> shared_ptr<Metric> {
      int s = 0;
      int charge_s = check_info_[0].charge_status;
      int check_s = check_info_[0].check_status;
      if(ChargeStatus::CAP_CHECK  == charge_s || ChargeStatus::CAP_DISCHARGE  == charge_s || ChargeStatus::CAP_CHARGE  == charge_s){
        s = 1;
      }
      return make_shared<Metric>(s, 1);
    });

    AddTelemetry(pid, "1_1001_0", "组1K1触点电阻", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].r_k1, 1);
    });
    AddTelemetry(pid, "1_1002_0", "组1K1触点测试电流", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].i_k1, 1);
    });
    AddTelemetry(pid, "1_1003_0", "组1D1导通压降", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].v_d1, 1);
    });
    AddTelemetry(pid, "1_1004_0", "组1D1导通测试电流", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].i_d1, 1);
    });
    AddTelemetry(pid, "1_1005_0", "组1装置内部温度", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].temp_inner, 1);
    });
    AddTelemetry(pid, "1_1005_0", "组1装置内部温度", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].temp_inner, 1);
    });
      AddTelemetry(pid, "1_10011_0", "组1组电压", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].v_group, 1);
    });
      AddTelemetry(pid, "1_10012_0", "组1组电流", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].i_group, 1);
    });
      AddTelemetry(pid, "1_10013_0", "组1在线端电压", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].v_bus, 1);
    });
    AddTelemetry(pid, "2_1004_0", "组1操作指令返回结果", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].rc_act, 1);
    });
    AddTelemetry(pid, "2_5_0", "核容装置序列号", "string", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(sn, 1);
    });
    AddTelemetry(pid, "2_1006_0", "核容装置验签返回值", "string", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(key_check_, 1);
    });
    AddTelemetry(pid, "2_7_0", "核容装置UkeyID", "string", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(id_ukey_, 1);
    });
    AddTelemetry(pid, "3_8_0", "设置sign校验值", "string", "",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(sign, 1); },
                 [&](string args) -> int {
                     sign = args;
                     return 0;
    });

    AddTelemetry(pid, "3_11_0", "组1核容开始时间", "string", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(std::to_string(check_info_[0].time_start), 1);
    });
    AddTelemetry(pid, "1_10014_0", "组1核容结束时间", "string", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(std::to_string(check_info_[0].time_stop), 1);
    });

    AddTelemetry(pid, "1_10011_0", "组1组电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(float(check_info_[0].v_group), 1);
    });

    AddTelemetry(pid, "1_10012_0", "组1组电流", "float", "A", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(float(check_info_[0].i_group), 1);
    });
    AddTelemetry(pid, "1_10013_0", "组1在线端电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(float(check_info_[0].v_bus), 1);
    });
    AddTelemetry(pid, "1_10015_0", "组1SOC", "float", "", [&]() -> shared_ptr<Metric> {
      int soc = 99;
      auto group = GroupManager::GetInstance().GetGroup(0);
      if(nullptr != group){
        auto[bat_size, grp_i, grp_v, ch_status, remain_vol, remain_tm] = group->GetGroupData();
        soc = remain_vol;
      }
      return make_shared<Metric>(float(soc), 1);
    });

    AddTelemetry(pid, "1_10016_0", "组1SOH", "float", "", [&]() -> shared_ptr<Metric> {
      // int soh = 99;
      // auto group = GroupManager::GetInstance().GetGroup(0);
      // if(nullptr != group){
      //   auto[bat_size, grp_i, grp_v, ch_status, remain_vol, remain_tm] = group->GetGroupData();
      //   soh = remain_tm;
      // }
      return make_shared<Metric>(float(check_info_[0].soh), 1);
    });
    AddTelemetry(pid, "1_10017_0", "组1负载电流", "float", "A", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(float(check_info_[0].i_load), 1);
    });

    AddTelemetry("orphan", "task_id", "核容task_id", "string", "",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(task_id, 1); },
                 [&](string args) -> int {
                     task_id = args;
                     return 0;
    });
    AddTelemetry(pid, "2_1008_0", "组1接触器K1告警", "string", "", [&]() -> shared_ptr<Metric> {
      int s = (check_info_[0].alarm_k1 == "正常") ? 0:1;
      if(check_info_[0].alarm_k1 == "-"){
        s = -99999;
      }
      return make_shared<Metric>(s, 1);
    });
    AddTelemetry(pid, "2_1009_0", "组1核容装置通讯告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].alarm_comm, 1);
    });
    AddTelemetry(pid, "2_10010_0", "组1核容装置过温告警", "string", "", [&]() -> shared_ptr<Metric> {
      int alarm = check_info_[0].temp_inner > 85 ? 1:0;
      return make_shared<Metric>(alarm, 1);
    });
    AddTelemetry(pid, "2_10011_0", "组1二极管D1告警", "int", "", [&]() -> shared_ptr<Metric> {
      int s = (check_info_[0].alarm_d1 == "正常") ? 0:1;
      if(check_info_[0].alarm_d1 == "-"){
        s = -99999;
      }
      return make_shared<Metric>(s, 1);
    });
    AddTelemetry(pid, "2_10012_0", "组1第1个干节点告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(0, 1);
    });
    AddTelemetry(pid, "2_10013_0", "组1第2个干节点告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(0, 1);
    });
    AddTelemetry(pid, "2_10014_0", "组1核容装置总告警", "int", "", [&]() -> shared_ptr<Metric> {
      int s = (check_info_[0].check_failed == CapCheckFailed::NO_FAILED) ? 0:1;
      return make_shared<Metric>(s, 1);
    });
    AddTelemetry(pid, "2_10015_0", "组1核容装终止原因", "int", "", [&]() -> shared_ptr<Metric> {
      int s = check_info_[0].check_failed;
      return make_shared<Metric>(s, 1);
    });
    AddTelemetry(pid, "1_1006_0", "组1核容装终止时已放电容量", "float", "Ah", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].volume_dis /3600 , 1);
    });

    AddTelemetry(pid, "1_1007_0", "组1核容装终止时已放电时间", "float", "h", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(float(check_info_[0].tm_dis), 1);
    });
    AddTelemetry(pid, "1_1008_0", "组1核容装终止组电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].v_group, 1);
    });
    AddTelemetry(pid, "1_1009_0", "组1核容装终止时蓄电池组端电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].v_bus, 1);
    });
    AddTelemetry(pid, "1_10010_0", "组1核容装终止时核容电流", "float", "A", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].i_group, 1);
    });
    AddTelemetry(pid, "1_11999_0", "组1电池额定容量", "float", "Ah", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].volume, 1);
    });
    AddTelemetry(pid, "2_1016_0", "组1核容装电池组电压告警", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(0, 1);
    });

    AddTelemetry(pid, "3_1001_0", "组1放电电流设置", "float", "A ",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(check_param_[0].i_discharge, 1); },
                 [&](string args) -> int {
                     check_param_[0].i_discharge = atof(args.c_str());
                     return 0;
    });
    AddTelemetry(pid, "3_1002_0", "组1放电时长设置", "float", "h",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(check_param_[0].time_discharge, 1); },
                 [&](string args) -> int {
                     check_param_[0].time_discharge = atof(args.c_str());
                     return 0;
    });
    AddTelemetry(pid, "3_1003_0", "组1放电容量设置", "float", "h",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(check_param_[0].vol_discharge, 1); },
                 [&](string args) -> int {
                     check_param_[0].vol_discharge = atof(args.c_str());
                     return 0;
    });
    AddTelemetry(pid, "3_1004_0", "组1蓄电池放电终止个数", "int", "",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(1, 1); },
                 [&](string args) -> int {
                     int n  = atoi(args.c_str());
                     return 0;
    });

    AddTelemetry(pid, "3_1005_0", "组1蓄电池组放电终止电压", "float", "",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(check_param_[0].v_group_thr, 1); },
                 [&](string args) -> int {
                      check_param_[0].v_group_thr = atof(args.c_str());
                     return 0;
    });


    AddTelemetry(pid, "3_1006_0", "组1蓄电池组单体终止电压", "float", "",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(check_param_[0].v_bat_thr, 1); },
                 [&](string args) -> int {
                      check_param_[0].v_bat_thr = atof(args.c_str());
                     return 0;
    });
    AddTelemetry(pid, "3_1007_0", "组1蓄电池组单体终止温度", "float", "℃",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(check_param_[0].t_bat_thr, 1); },
                 [&](string args) -> int {
                      check_param_[0].t_bat_thr = atof(args.c_str());
                     return 0;
    });
    AddTelemetry(pid, "3_1009_0", "组1核容测试开关", "int", "",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(1, 1); },
                 [&](string args) -> int {
                   int sw = atoi(args.c_str());
                   if(1 == sw){
                     auto &nConfig = Config::ConfigNorth::GetInstance();
                     auto[ip, port, name] = nConfig.GetMqttInfo();
                     string ip_r = ip.empty() ?  "192.168.0.1":ip;
                     CapCheck(0, ip_r);
                   }else if(0 == sw){
                     StopCheck(0,4);
                   }
                  return 0;
    });
    AddTelemetry(pid, "3_1010_0", "组1K/D测试开关", "int", "",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(1, 1); },
                 [&](string args) -> int {
                   int sw = atoi(args.c_str());
                   if(1 == sw){
                     KdCheck(0);
                   }else if(0 == sw){
                     StopCheck(0, 4);
                   }
                  return 0;
    });

    AddTelemetry(pid, "1_10198_0", "单体最低电压", "float", "V", [&]() -> shared_ptr<Metric> {
      float v = FLOAT_MIN;
      auto group = GroupManager::GetInstance().GetGroup(0);
      if (nullptr != group ){
        auto[std_cap, gi, gv, v_min, t_max, v_level, t_level, r_rate_max, t_min, r_max] = group->GetDataForCapCheck();
        v = v_min;
      }
      return make_shared<Metric>(v, 1);
    });
    AddTelemetry(pid, "1_10197_0", "单体最高温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      float v = FLOAT_MIN;
      auto group = GroupManager::GetInstance().GetGroup(0);
      if (nullptr != group ){
        auto[std_cap, gi, gv, v_min, t_max, v_level, t_level, r_rate_max, t_min, r_max] = group->GetDataForCapCheck();
        v = t_max;
      }
      return make_shared<Metric>(v, 1);
    });
    AddTelemetry(pid, "1_10196_0", "终止时单体电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].v_bat_stop_min, 1);
    });

    AddTelemetry(pid, "1_1011_1", "组1第1节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[0].v, 1);
    });
    AddTelemetry(pid, "1_1012_1", "组1第1节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[0].t, 1);
    });
    AddTelemetry(pid, "2_1011_1", "组1第1节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[0].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1012_1", "组1第1节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[0].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1013_1", "组1第1节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[0].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1014_1", "组1第1节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[0].alarm_volume, 1);
    });
  //////
    AddTelemetry(pid, "1_1021_2", "组1第2节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[1].v, 1);
    });
    AddTelemetry(pid, "1_1022_2", "组1第2节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[1].t, 1);
    });
    AddTelemetry(pid, "2_1021_2", "组1第2节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[1].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1022_2", "组1第2节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[1].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1023_2", "组1第2节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[1].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1024_2", "组1第2节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[1].alarm_volume, 1);
    });
///////
    AddTelemetry(pid, "1_1031_3", "组1第3节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[2].v, 1);
    });
    AddTelemetry(pid, "1_1032_3", "组1第3节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[2].t, 1);
    });
    AddTelemetry(pid, "2_1031_3", "组1第3节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[2].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1032_3", "组1第3节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[2].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1033_3", "组1第3节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[2].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1034_3", "组1第3节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[2].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_1041_4", "组1第4节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[3].v, 1);
    });
    AddTelemetry(pid, "1_1042_4", "组1第4节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[3].t, 1);
    });
    AddTelemetry(pid, "2_1041_4", "组1第4节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[3].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1042_4", "组1第4节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[3].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1043_4", "组1第4节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[3].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1044_4", "组1第4节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[3].alarm_volume, 1);
    });
//////
    AddTelemetry(pid, "1_1051_5", "组1第5节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[4].v, 1);
    });
    AddTelemetry(pid, "1_1052_5", "组1第5节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[4].t, 1);
    });
    AddTelemetry(pid, "2_1051_5", "组1第5节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[4].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1052_5", "组1第5节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[4].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1053_5", "组1第5节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[4].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1054_5", "组1第5节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[4].alarm_volume, 1);
    });
//////
    AddTelemetry(pid, "1_1061_6", "组1第6节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[5].v, 1);
    });
    AddTelemetry(pid, "1_1062_6", "组1第6节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[5].t, 1);
    });
    AddTelemetry(pid, "2_1061_6", "组1第6节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[5].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1062_6", "组1第6节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[5].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1063_6", "组1第6节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[5].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1064_6", "组1第6节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[5].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_1071_7", "组1第7节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[6].v, 1);
    });
    AddTelemetry(pid, "1_1072_7", "组1第7节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[6].t, 1);
    });
    AddTelemetry(pid, "2_1071_7", "组1第7节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[6].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1072_7", "组1第7节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[6].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1073_7", "组1第7节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[6].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1074_7", "组1第7节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[6].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_1081_8", "组1第8节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[7].v, 1);
    });
    AddTelemetry(pid, "1_1082_8", "组1第8节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[7].t, 1);
    });
    AddTelemetry(pid, "2_1081_8", "组1第8节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[7].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1082_8", "组1第8节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[7].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1083_8", "组1第8节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[7].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1084_8", "组1第8节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[7].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_1091_9", "组1第9节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[8].v, 1);
    });
    AddTelemetry(pid, "1_1092_9", "组1第9节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[8].t, 1);
    });
    AddTelemetry(pid, "2_1091_9", "组1第9节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[8].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1092_9", "组1第9节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[8].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1093_9", "组1第9节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[8].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1094_9", "组1第9节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[8].alarm_volume, 1);
    });

//10 --- 19
    AddTelemetry(pid, "1_1101_10", "组1第10节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[9].v, 1);
    });
    AddTelemetry(pid, "1_1102_10", "组1第10节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[9].t, 1);
    });
    AddTelemetry(pid, "2_1101_10", "组1第10节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[9].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1102_10", "组1第10节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[9].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1103_10", "组1第10节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[9].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1104_10", "组1第10节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[9].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_1111_11", "组1第11节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[10].v, 1);
    });
    AddTelemetry(pid, "1_1112_11", "组1第11节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[10].t, 1);
    });
    AddTelemetry(pid, "2_1111_11", "组1第11节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[10].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1112_11", "组1第11节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[10].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1113_11", "组1第11节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[10].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1114_11", "组1第11节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[10].alarm_volume, 1);
    });
  //////
    AddTelemetry(pid, "1_1121_12", "组1第12节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[11].v, 1);
    });
    AddTelemetry(pid, "1_1122_12", "组1第12节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[11].t, 1);
    });
    AddTelemetry(pid, "2_1121_12", "组1第12节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[11].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1122_12", "组1第12节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[11].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1123_12", "组1第12节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[11].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1124_12", "组1第12节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[11].alarm_volume, 1);
    });
///////
    AddTelemetry(pid, "1_1131_13", "组1第13节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[12].v, 1);
    });
    AddTelemetry(pid, "1_1132_13", "组1第13节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[12].t, 1);
    });
    AddTelemetry(pid, "2_1131_13", "组1第13节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[12].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1132_13", "组1第13节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[12].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1133_13", "组1第13节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[12].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1134_13", "组1第13节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[12].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_1141_14", "组1第14节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[13].v, 1);
    });
    AddTelemetry(pid, "1_1142_14", "组1第14节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[13].t, 1);
    });
    AddTelemetry(pid, "2_1141_14", "组1第14节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[13].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1142_14", "组1第14节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[13].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1143_14", "组1第14节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[13].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1144_14", "组1第14节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[13].alarm_volume, 1);
    });
//////
    AddTelemetry(pid, "1_1151_15", "组1第15节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[14].v, 1);
    });
    AddTelemetry(pid, "1_1152_15", "组1第15节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[14].t, 1);
    });
    AddTelemetry(pid, "2_1151_15", "组1第15节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[14].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1152_15", "组1第15节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[14].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1153_15", "组1第15节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[14].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1154_15", "组1第15节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[14].alarm_volume, 1);
    });
//////
    AddTelemetry(pid, "1_1161_16", "组1第16节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[15].v, 1);
    });
    AddTelemetry(pid, "1_1162_16", "组1第16节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[15].t, 1);
    });
    AddTelemetry(pid, "2_1161_16", "组1第16节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[15].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1162_16", "组1第16节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[15].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1163_16", "组1第16节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[15].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1164_16", "组1第16节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[15].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_1171_17", "组1第17节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[16].v, 1);
    });
    AddTelemetry(pid, "1_1172_17", "组1第17节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[16].t, 1);
    });
    AddTelemetry(pid, "2_1171_17", "组1第17节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[16].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1172_17", "组1第17节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[16].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1173_17", "组1第17节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[16].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1174_17", "组1第17节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[16].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_1181_18", "组1第18节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[17].v, 1);
    });
    AddTelemetry(pid, "1_1182_18", "组1第18节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[17].t, 1);
    });
    AddTelemetry(pid, "2_1181_18", "组1第18节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[17].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1182_18", "组1第18节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[17].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1183_18", "组1第18节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[17].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1184_18", "组1第18节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[17].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_1191_19", "组1第19节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[18].v, 1);
    });
    AddTelemetry(pid, "1_1192_19", "组1第19节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[18].t, 1);
    });
    AddTelemetry(pid, "2_1191_19", "组1第19节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[18].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1192_19", "组1第19节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[18].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1193_19", "组1第19节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[18].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1194_19", "组1第19节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[18].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_1201_20", "组1第20节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[19].v, 1);
    });
    AddTelemetry(pid, "1_1202_20", "组1第20节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[19].t, 1);
    });
    AddTelemetry(pid, "2_1201_20", "组1第20节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[19].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1202_20", "组1第20节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[19].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1203_20", "组1第20节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[19].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1204_20", "组1第20节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[19].alarm_volume, 1);
    });
  
    AddTelemetry(pid, "1_1211_21", "组1第21节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[20].v, 1);
    });
    AddTelemetry(pid, "1_1212_21", "组1第21节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[20].t, 1);
    });
    AddTelemetry(pid, "2_1211_21", "组1第21节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[20].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1212_21", "组1第21节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[20].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1213_21", "组1第21节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[20].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1214_21", "组1第21节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[20].alarm_volume, 1);
    });
  //////
    AddTelemetry(pid, "1_1221_22", "组1第22节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[21].v, 1);
    });
    AddTelemetry(pid, "1_1222_22", "组1第22节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[21].t, 1);
    });
    AddTelemetry(pid, "2_1221_22", "组1第22节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[21].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1222_22", "组1第22节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[21].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1223_22", "组1第22节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[21].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1224_22", "组1第22节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[21].alarm_volume, 1);
    });
///////
    AddTelemetry(pid, "1_1231_23", "组1第23节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[22].v, 1);
    });
    AddTelemetry(pid, "1_1232_23", "组1第23节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[22].t, 1);
    });
    AddTelemetry(pid, "2_1231_23", "组1第23节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[22].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1232_23", "组1第23节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[22].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1233_23", "组1第23节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[22].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1234_23", "组1第23节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[22].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_1241_24", "组1第24节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[23].v, 1);
    });
    AddTelemetry(pid, "1_1242_24", "组1第24节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[23].t, 1);
    });
    AddTelemetry(pid, "2_1241_24", "组1第24节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[23].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1242_24", "组1第24节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[23].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1243_24", "组1第24节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[23].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1244_24", "组1第24节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[23].alarm_volume, 1);
    });
}

void CapacityCheck::InitGroup2Telemetry(){
  std::this_thread::sleep_for(15000ms);
  GroupManager& grp_mgr = GroupManager::GetInstance();
  auto[aa,bb] = DcManager::GetInstance().GetDcCount();
  if(0 == aa&& 0 == bb){
    return;
  }

    string pid = "0_" + to_string( XBAT_MAX_GROUP_NUM+2);
//************************组2
    AddTelemetry(pid, "2_2001_0", "组2系统工作状态", "int", "", [&]() -> shared_ptr<Metric> {
      auto group = GroupManager::GetInstance().GetGroup(0);
      int sts = 0;
      if (nullptr != group ){
        sts = group->GetGroupChargeStatus();
      }
      return make_shared<Metric>(sts, 1);
    });

    // AddTelemetry(pid, "2_2001_0", "组2系统工作状态", "int", "", [&]() -> shared_ptr<Metric> {
    //   return make_shared<Metric>(check_info_[1].charge_status, 1);
    // });

    AddTelemetry(pid, "2_2002_0", "组2K1开关状态", "int", "", [&]() -> shared_ptr<Metric> {
      int s = 0;
      int charge_s = check_info_[1].charge_status;
      int check_s = check_info_[1].check_status;
      if(charge_s < 6){
        s = 1;
        if(Capacity::CapCheckStates::K1K2 != check_s && CAP_CHECK == charge_s){
            s = 0;
        }
      }
      return make_shared<Metric>(s, 1);
    });

    AddTelemetry(pid, "2_2003_0", "组2K2,K3开关状态", "int", "", [&]() -> shared_ptr<Metric> {
        int s = 0;
      int charge_s = check_info_[1].charge_status;
      int check_s = check_info_[1].check_status;
      if(ChargeStatus::CAP_CHECK  == charge_s || ChargeStatus::CAP_DISCHARGE  == charge_s || ChargeStatus::CAP_CHARGE  == charge_s){
        s = 1;
      }
      return make_shared<Metric>(s, 1);
    });

    AddTelemetry(pid, "1_2001_0", "组2K1触点电阻", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].r_k1, 1);
    });
    AddTelemetry(pid, "1_2002_0", "组2K1触点测试电流", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].i_k1, 1);
    });
    AddTelemetry(pid, "1_2003_0", "组2D1导通压降", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].v_d1, 1);
    });
    AddTelemetry(pid, "1_2004_0", "组2D1导通测试电流", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].i_d1, 1);
    });
    AddTelemetry(pid, "1_2005_0", "组2装置内部温度", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].temp_inner, 1);
    });
    AddTelemetry(pid, "3_1011_0", "组2核容开始时间", "string", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(std::to_string(check_info_[1].time_start), 1);
    });
    AddTelemetry(pid, "1_10018_0", "组2核容结束时间", "string", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(std::to_string(check_info_[1].time_stop), 1);
    });
      AddTelemetry(pid, "1_20011_0", "组2组电压", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].v_group, 1);
    });
      AddTelemetry(pid, "1_20012_0", "组2组电流", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].i_group, 1);
    });
      AddTelemetry(pid, "1_20013_0", "组2在线端电压", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].v_bus, 1);
    });
    AddTelemetry(pid, "2_2004_0", "组2操作指令返回结果", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].rc_act, 1);
    });
    AddTelemetry(pid, "2_2006_0", "组2核容装置验签返回值", "string", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(key_check_, 1);
    });
    AddTelemetry(pid, "2_2008_0", "组2接触器K1告警", "string", "", [&]() -> shared_ptr<Metric> {
      int s = (check_info_[1].alarm_k1 == "正常") ? 0:1;
      if(check_info_[0].alarm_k1 == "-"){
        s = -99999;
      }
      return make_shared<Metric>(s, 1);
    });
    AddTelemetry(pid, "2_2009_0", "组2核容装置通讯告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].alarm_comm, 1);
    });
    AddTelemetry(pid, "2_20010_0", "组2核容装置过温告警", "string", "", [&]() -> shared_ptr<Metric> {
      int alarm = check_info_[1].temp_inner > 85 ? 1:0;
      return make_shared<Metric>(alarm, 1);
    });
    AddTelemetry(pid, "2_20011_0", "组2二极管D1告警", "int", "", [&]() -> shared_ptr<Metric> {
      int s = (check_info_[1].alarm_d1 == "正常") ? 0:1;
      if(check_info_[0].alarm_d1 == "-"){
        s = -99999;
      }
      return make_shared<Metric>(s, 1);
    });
    AddTelemetry(pid, "2_20012_0", "组2第1个干节点告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(0, 1);
    });
    AddTelemetry(pid, "2_20013_0", "组2第2个干节点告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(0, 1);
    });
    AddTelemetry(pid, "2_20014_0", "组2核容装置总告警", "int", "", [&]() -> shared_ptr<Metric> {
      int s = (check_info_[1].check_failed == CapCheckFailed::NO_FAILED) ? 0:1;
      return make_shared<Metric>(s, 1);
    });
    AddTelemetry(pid, "2_20015_0", "组2核容装终止原因", "int", "", [&]() -> shared_ptr<Metric> {
      int s = check_info_[1].check_failed;
      return make_shared<Metric>(s, 1);
    });
    AddTelemetry(pid, "1_2006_0", "组2核容装终止时已放电容量", "float", "Ah", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].volume_dis / 3600, 1);
    });

    AddTelemetry(pid, "1_2007_0", "组2核容装终止时已放电时间", "float", "h", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(float(check_info_[1].tm_dis), 1);
    });
    AddTelemetry(pid, "1_2008_0", "组2核容装终止组电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].v_group, 1);
    });
    AddTelemetry(pid, "1_2009_0", "组2核容装终止时蓄电池组端电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].v_bus, 1);
    });
    AddTelemetry(pid, "1_20010_0", "组2核容装终止时核容电流", "float", "A", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].i_group, 1);
    });
    AddTelemetry(pid, "1_22999_0", "组2电池额定容量", "float", "Ah", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].volume, 1);
    });
    AddTelemetry(pid, "2_2016_0", "组2核容装电池组电压告警", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(0, 1);
    });

    AddTelemetry(pid, "3_2001_0", "组2放电电流设置", "float", "A ",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(check_param_[0].i_discharge, 1); },
                 [&](string args) -> int {
                     check_param_[1].i_discharge = atof(args.c_str());
                     return 0;
    });
    AddTelemetry(pid, "3_2002_0", "组2放电时长设置", "float", "h",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(check_param_[1].time_discharge, 1); },
                 [&](string args) -> int {
                     check_param_[1].time_discharge = atof(args.c_str());
                     return 0;
    });
    AddTelemetry(pid, "3_2003_0", "组2放电容量设置", "float", "h",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(check_param_[1].vol_discharge, 1); },
                 [&](string args) -> int {
                     check_param_[1].vol_discharge = atof(args.c_str());
                     return 0;
    });
    AddTelemetry(pid, "3_2004_0", "组2蓄电池放电终止个数", "int", "",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(1, 1); },
                 [&](string args) -> int {
                     int n  = atoi(args.c_str());
                     return 0;
    });

    AddTelemetry(pid, "3_2005_0", "组2蓄电池组放电终止电压", "float", "",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(check_param_[1].v_group_thr, 1); },
                 [&](string args) -> int {
                      check_param_[1].v_group_thr = atof(args.c_str());
                     return 0;
    });


    AddTelemetry(pid, "3_2006_0", "组2蓄电池组单体终止电压", "float", "",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(check_param_[1].v_bat_thr, 1); },
                 [&](string args) -> int {
                      check_param_[1].v_bat_thr = atof(args.c_str());
                     return 0;
    });
    AddTelemetry(pid, "3_2007_0", "组2蓄电池组单体终止温度", "float", "℃",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(check_param_[1].t_bat_thr, 1); },
                 [&](string args) -> int {
                      check_param_[1].t_bat_thr = atof(args.c_str());
                     return 0;
    });
    AddTelemetry(pid, "3_2009_0", "组2核容测试开关", "int", "",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(1, 1); },
                 [&](string args) -> int {
                   int sw = atoi(args.c_str());
                   if(1 == sw){
                     auto &nConfig = Config::ConfigNorth::GetInstance();
                     auto[ip, port, name] = nConfig.GetMqttInfo();
                     string ip_r = ip.empty() ?  "192.168.0.1":ip;
                    CapCheck(1, ip_r);
                   }else if(0 == sw){
                     StopCheck(1, 4);
                   }
                  return 0;
    });
    AddTelemetry(pid, "3_2010_0", "组2K/D测试开关", "int", "",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(1, 1); },
                 [&](string args) -> int {
                   int sw = atoi(args.c_str());
                   if(1 == sw){
                     KdCheck(1);
                   }else if(0 == sw){
                     StopCheck(1, 4);
                   }
                  return 0;
    });

    AddTelemetry(pid, "1_20198_0", "单体最低电压", "float", "V", [&]() -> shared_ptr<Metric> {
      float v = FLOAT_MIN;
      auto group = GroupManager::GetInstance().GetGroup(1);
      if (nullptr != group ){
        auto[std_cap, gi, gv, v_min, t_max, v_level, t_level, r_rate_max, t_min, r_max] = group->GetDataForCapCheck();
        v = v_min;
      }
      return make_shared<Metric>(v, 1);
    });
    AddTelemetry(pid, "1_20197_0", "单体最高温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      float v = FLOAT_MIN;
      auto group = GroupManager::GetInstance().GetGroup(1);
      if (nullptr != group ){
        auto[std_cap, gi, gv, v_min, t_max, v_level, t_level, r_rate_max, t_min, r_max] = group->GetDataForCapCheck();
        v = t_max;
      }
      return make_shared<Metric>(v, 1);
    });
    AddTelemetry(pid, "1_20196_0", "终止时单体电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].v_bat_stop_min, 1);
    });

    AddTelemetry(pid, "1_2011_1", "组2第1节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[0].v, 1);
    });
    AddTelemetry(pid, "1_2012_1", "组2第1节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[0].t, 1);
    });
    AddTelemetry(pid, "2_2011_1", "组2第1节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[0].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2012_1", "组2第1节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[0].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2013_1", "组2第1节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[0].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2014_1", "组2第1节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[0].alarm_volume, 1);
    });
  //////
    AddTelemetry(pid, "1_2021_2", "组2第2节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[1].v, 1);
    });
    AddTelemetry(pid, "1_2022_2", "组2第2节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[1].t, 1);
    });
    AddTelemetry(pid, "2_2021_2", "组2第2节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[1].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2022_2", "组2第2节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[1].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2023_2", "组2第2节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[1].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2024_2", "组2第2节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[1].alarm_volume, 1);
    });
///////
    AddTelemetry(pid, "1_2031_3", "组2第3节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[2].v, 1);
    });
    AddTelemetry(pid, "1_2032_3", "组2第3节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[2].t, 1);
    });
    AddTelemetry(pid, "2_2031_3", "组2第3节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[2].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2032_3", "组2第3节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[2].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2033_3", "组2第3节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[2].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2034_3", "组2第3节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[2].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_2041_4", "组2第4节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[3].v, 1);
    });
    AddTelemetry(pid, "1_2042_4", "组2第4节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[3].t, 1);
    });
    AddTelemetry(pid, "2_2041_4", "组2第4节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[3].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2042_4", "组2第4节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[3].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2043_4", "组2第4节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[3].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2044_4", "组2第4节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[3].alarm_volume, 1);
    });
//////
    AddTelemetry(pid, "1_2051_5", "组2第5节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[4].v, 1);
    });
    AddTelemetry(pid, "1_2052_5", "组2第5节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[4].t, 1);
    });
    AddTelemetry(pid, "2_2051_5", "组2第5节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[4].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2052_5", "组2第5节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[4].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2053_5", "组2第5节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[4].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2054_5", "组2第5节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[4].alarm_volume, 1);
    });
//////
    AddTelemetry(pid, "1_2061_6", "组2第6节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[5].v, 1);
    });
    AddTelemetry(pid, "1_2062_6", "组2第6节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[5].t, 1);
    });
    AddTelemetry(pid, "2_2061_6", "组2第6节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[5].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2062_6", "组2第6节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[5].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2063_6", "组2第6节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[5].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2064_6", "组2第6节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[5].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_2071_7", "组2第7节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[6].v, 1);
    });
    AddTelemetry(pid, "1_2072_7", "组2第7节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[6].t, 1);
    });
    AddTelemetry(pid, "2_2071_7", "组2第7节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[6].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2072_7", "组2第7节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[6].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2073_7", "组2第7节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[6].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2074_7", "组2第7节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[6].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_2081_8", "组2第8节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[7].v, 1);
    });
    AddTelemetry(pid, "1_2082_8", "组2第8节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[7].t, 1);
    });
    AddTelemetry(pid, "2_2081_8", "组2第8节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[7].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2082_8", "组2第8节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[7].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2083_8", "组2第8节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[7].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2084_8", "组2第8节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[7].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_2091_9", "组2第9节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[8].v, 1);
    });
    AddTelemetry(pid, "1_2092_9", "组2第9节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[8].t, 1);
    });
    AddTelemetry(pid, "2_2091_9", "组2第9节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[8].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2092_9", "组2第9节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[8].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2093_9", "组2第9节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[8].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2094_9", "组2第9节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[8].alarm_volume, 1);
    });

//10 --- 19
    AddTelemetry(pid, "1_2101_10", "组2第10节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[9].v, 1);
    });
    AddTelemetry(pid, "1_2102_10", "组2第10节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[9].t, 1);
    });
    AddTelemetry(pid, "2_2101_10", "组2第10节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[9].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2102_10", "组2第10节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[9].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2103_10", "组2第10节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[9].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2104_10", "组2第10节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[9].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_2111_11", "组2第11节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[10].v, 1);
    });
    AddTelemetry(pid, "1_2112_11", "组2第11节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[10].t, 1);
    });
    AddTelemetry(pid, "2_2111_11", "组2第11节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[10].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2112_11", "组2第11节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[10].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2113_11", "组2第11节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[10].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2114_11", "组2第11节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[10].alarm_volume, 1);
    });
  //////
    AddTelemetry(pid, "1_2121_12", "组2第12节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[11].v, 1);
    });
    AddTelemetry(pid, "1_2122_12", "组2第12节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[11].t, 1);
    });
    AddTelemetry(pid, "2_2121_12", "组2第12节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[11].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2122_12", "组2第12节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[11].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2123_12", "组2第12节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[11].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2124_12", "组2第12节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[11].alarm_volume, 1);
    });
///////
    AddTelemetry(pid, "1_2131_13", "组2第13节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[12].v, 1);
    });
    AddTelemetry(pid, "1_2132_13", "组2第13节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[12].t, 1);
    });
    AddTelemetry(pid, "2_2131_13", "组2第13节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[12].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2132_13", "组2第13节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[12].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2133_13", "组2第13节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[12].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2134_13", "组2第13节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[12].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_2141_14", "组2第14节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[13].v, 1);
    });
    AddTelemetry(pid, "1_2142_14", "组2第14节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[13].t, 1);
    });
    AddTelemetry(pid, "2_2141_14", "组2第14节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[13].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2142_14", "组2第14节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[13].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2143_14", "组2第14节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[13].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2144_14", "组2第14节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[13].alarm_volume, 1);
    });
//////
    AddTelemetry(pid, "1_2151_15", "组2第15节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[14].v, 1);
    });
    AddTelemetry(pid, "1_2152_15", "组2第15节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[14].t, 1);
    });
    AddTelemetry(pid, "2_2151_15", "组2第15节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[14].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2152_15", "组2第15节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[14].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2153_15", "组2第15节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[14].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2154_15", "组2第15节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[14].alarm_volume, 1);
    });
//////
    AddTelemetry(pid, "1_2161_16", "组2第16节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[15].v, 1);
    });
    AddTelemetry(pid, "1_2162_16", "组2第16节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[15].t, 1);
    });
    AddTelemetry(pid, "2_2161_16", "组2第16节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[15].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2162_16", "组2第16节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[15].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2163_16", "组2第16节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[15].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2164_16", "组2第16节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[15].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_2171_17", "组2第17节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[16].v, 1);
    });
    AddTelemetry(pid, "1_2172_17", "组2第17节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[16].t, 1);
    });
    AddTelemetry(pid, "2_2171_17", "组2第17节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[16].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2172_17", "组2第17节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[16].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2173_17", "组2第17节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[16].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2174_17", "组2第17节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[16].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_2181_18", "组2第18节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[17].v, 1);
    });
    AddTelemetry(pid, "1_2182_18", "组2第18节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[17].t, 1);
    });
    AddTelemetry(pid, "2_2181_18", "组2第18节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[17].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2182_18", "组2第18节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[17].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2183_18", "组2第18节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[17].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2184_18", "组2第18节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[17].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_2191_19", "组2第19节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[18].v, 1);
    });
    AddTelemetry(pid, "1_2192_19", "组2第19节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[18].t, 1);
    });
    AddTelemetry(pid, "2_2191_19", "组2第19节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[18].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2192_19", "组2第19节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[18].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2193_19", "组2第19节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[18].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2194_19", "组2第19节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[18].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_2201_20", "组2第20节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[19].v, 1);
    });
    AddTelemetry(pid, "1_2202_20", "组2第20节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[19].t, 1);
    });
    AddTelemetry(pid, "2_2201_20", "组2第20节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[19].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2202_20", "组2第20节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[19].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2203_20", "组2第20节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[19].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2204_20", "组2第20节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[19].alarm_volume, 1);
    });
    AddTelemetry(pid, "1_2211_21", "组2第21节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[20].v, 1);
    });
    AddTelemetry(pid, "1_2212_21", "组2第21节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[20].t, 1);
    });
    AddTelemetry(pid, "2_2211_21", "组2第21节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[20].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2212_21", "组2第21节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[20].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2213_21", "组2第21节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[20].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2214_21", "组2第21节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[20].alarm_volume, 1);
    });
  //////
    AddTelemetry(pid, "1_2221_22", "组2第22节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[21].v, 1);
    });
    AddTelemetry(pid, "1_2222_22", "组2第22节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[21].t, 1);
    });
    AddTelemetry(pid, "2_2221_22", "组2第22节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[21].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2222_22", "组2第22节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[21].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2223_22", "组2第22节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[21].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2224_22", "组2第22节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[21].alarm_volume, 1);
    });
///////
    AddTelemetry(pid, "1_2231_23", "组2第23节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[22].v, 1);
    });
    AddTelemetry(pid, "1_2232_23", "组2第23节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[22].t, 1);
    });
    AddTelemetry(pid, "2_2231_23", "组2第23节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[22].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2232_23", "组2第23节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[22].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2233_23", "组2第23节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[22].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2234_23", "组2第23节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[22].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_2241_24", "组2第24节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[23].v, 1);
    });
    AddTelemetry(pid, "1_2242_24", "组2第24节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[23].t, 1);
    });
    AddTelemetry(pid, "2_2241_24", "组2第24节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[23].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2242_24", "组2第24节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[23].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2243_24", "组2第24节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[23].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2244_24", "组2第24节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[23].alarm_volume, 1);
    });
}

void CapacityCheck::InitTelemetry(){
  // InitGroup1Telemetry();
  // InitGroup2Telemetry();
}

// void CapacityCheck::InitTelemetry()
void CapacityCheck::InitTelemetryV1() {
    string pid = "0_" + to_string( XBAT_MAX_GROUP_NUM+2);
    //name begin from group-1, but id begin from 18
    auto telem = std::make_shared<Telemetry>("project_root", pid, "Bat-Capacity_1",
            [&]() -> shared_ptr<Metric> {
                return make_shared<Metric>(1);
    });

    telem->SetBordType("2.4.9.1.1.3.17");
    mpTelemetry_[pid] = telem;
    MetricManager::GetInstance().AddTelemetry(telem);

    AddTelemetry(pid, "2_1001_0", "组1系统工作状态", "int", "", [&]() -> shared_ptr<Metric> {
      auto group = GroupManager::GetInstance().GetGroup(0);
      int sts = 0;
      if (nullptr != group ){
        sts = group->GetGroupChargeStatus();
      }
      return make_shared<Metric>(sts, 1);
    });

    AddTelemetry(pid, "2_1002_0", "组1K1开关状态", "int", "", [&]() -> shared_ptr<Metric> {
      int s = 0;
      int charge_s = check_info_[0].charge_status;
      int check_s = check_info_[0].check_status;
      if(charge_s < 6){
        s = 1;
        if(Capacity::CapCheckStates::K1K2 != check_s && CAP_CHECK == charge_s){
            s = 0;
        }
      }
      return make_shared<Metric>(s, 1);
    });

    AddTelemetry(pid, "2_1003_0", "组1K2,K3开关状态", "int", "", [&]() -> shared_ptr<Metric> {
      int s = 0;
      int charge_s = check_info_[0].charge_status;
      int check_s = check_info_[0].check_status;
      if(ChargeStatus::CAP_CHECK  == charge_s || ChargeStatus::CAP_DISCHARGE  == charge_s || ChargeStatus::CAP_CHARGE  == charge_s){
        s = 1;
      }
      return make_shared<Metric>(s, 1);
    });

    AddTelemetry(pid, "1_1001_0", "组1K1触点电阻", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].r_k1, 1);
    });
    AddTelemetry(pid, "1_1002_0", "组1K1触点测试电流", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].i_k1, 1);
    });
    AddTelemetry(pid, "1_1003_0", "组1D1导通压降", "float", "", [&]() -> shared_ptr<Metric> {
      // SPDLOG_ERROR("++++++ vd1_vd1 :{0}", check_info_[0].v_d1);
      return make_shared<Metric>(check_info_[0].v_d1, 1);
    });
    AddTelemetry(pid, "1_1004_0", "组1D1导通测试电流", "float", "", [&]() -> shared_ptr<Metric> {
      // SPDLOG_ERROR("++++++ id1_id1 :{0}", check_info_[0].i_d1);
      return make_shared<Metric>(check_info_[0].i_d1, 1);
    });
    AddTelemetry(pid, "1_1005_0", "组1装置内部温度", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].temp_inner, 1);
    });
    AddTelemetry(pid, "1_1005_0", "组1装置内部温度", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].temp_inner, 1);
    });
      AddTelemetry(pid, "1_10011_0", "组1组电压", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].v_group, 1);
    });
      AddTelemetry(pid, "1_10012_0", "组1组电流", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].i_group, 1);
    });
      AddTelemetry(pid, "1_10013_0", "组1在线端电压", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].v_bus, 1);
    });
    AddTelemetry(pid, "2_1004_0", "组1操作指令返回结果", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].rc_act, 1);
    });
    AddTelemetry(pid, "2_5_0", "核容装置序列号", "string", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(sn, 1);
    });
    AddTelemetry(pid, "2_1006_0", "核容装置验签返回值", "string", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(key_check_, 1);
    });
    AddTelemetry(pid, "2_7_0", "核容装置UkeyID", "string", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(id_ukey_, 1);
    });
    AddTelemetry(pid, "3_8_0", "设置sign校验值", "string", "",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(sign, 1); },
                 [&](string args) -> int {
                     sign = args;
                     return 0;
    });
    AddTelemetry("orphan", "task_id", "核容task_id", "string", "",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(task_id, 1); },
                 [&](string args) -> int {
                     task_id = args;
                     return 0;
    });
    AddTelemetry(pid, "2_1008_0", "组1接触器K1告警", "string", "", [&]() -> shared_ptr<Metric> {
      int s = (check_info_[0].alarm_k1 == "正常") ? 0:1;
      return make_shared<Metric>(s, 1);
    });
    AddTelemetry(pid, "2_1009_0", "组1核容装置通讯告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].alarm_comm, 1);
    });
    AddTelemetry(pid, "2_10010_0", "组1核容装置过温告警", "string", "", [&]() -> shared_ptr<Metric> {
      int alarm = check_info_[0].temp_inner > 85 ? 1:0;
      return make_shared<Metric>(alarm, 1);
    });
    AddTelemetry(pid, "2_10011_0", "组1二极管D1告警", "int", "", [&]() -> shared_ptr<Metric> {
      int s = (check_info_[0].alarm_d1 == "正常") ? 0:1;
      return make_shared<Metric>(s, 1);
    });
    AddTelemetry(pid, "2_10012_0", "组1第1个干节点告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(0, 1);
    });
    AddTelemetry(pid, "2_10013_0", "组1第2个干节点告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(0, 1);
    });
    AddTelemetry(pid, "2_10014_0", "组1核容装置总告警", "int", "", [&]() -> shared_ptr<Metric> {
      int s = (check_info_[0].check_failed == CapCheckFailed::NO_FAILED) ? 0:1;
      return make_shared<Metric>(s, 1);
    });
    AddTelemetry(pid, "2_10015_0", "组1核容装终止原因", "int", "", [&]() -> shared_ptr<Metric> {
      int s = check_info_[0].check_failed;
      return make_shared<Metric>(s, 1);
    });
    AddTelemetry(pid, "1_1006_0", "组1核容装终止时已放电容量", "float", "Ah", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].volume_dis / 3600, 1);
    });

    AddTelemetry(pid, "1_1007_0", "组1核容装终止时已放电时间", "float", "h", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(float(check_info_[0].tm_dis), 1);
    });
    AddTelemetry(pid, "1_1008_0", "组1核容装终止组电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].v_group, 1);
    });
    AddTelemetry(pid, "1_1009_0", "组1核容装终止时蓄电池组端电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].v_bus, 1);
    });
    AddTelemetry(pid, "1_10010_0", "组1核容装终止时核容电流", "float", "A", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].i_group, 1);
    });
    AddTelemetry(pid, "2_1016_0", "组1核容装电池组电压告警", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(0, 1);
    });

    AddTelemetry(pid, "3_1001_0", "组1放电电流设置", "float", "A ",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(check_param_[0].i_discharge, 1); },
                 [&](string args) -> int {
                     check_param_[0].i_discharge = atof(args.c_str());
                     return 0;
    });
    AddTelemetry(pid, "3_1002_0", "组1放电时长设置", "float", "h",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(check_param_[0].time_discharge, 1); },
                 [&](string args) -> int {
                     check_param_[0].time_discharge = atof(args.c_str());
                     return 0;
    });
    AddTelemetry(pid, "3_1003_0", "组1放电容量设置", "float", "h",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(check_param_[0].vol_discharge, 1); },
                 [&](string args) -> int {
                     check_param_[0].vol_discharge = atof(args.c_str());
                     return 0;
    });
    AddTelemetry(pid, "3_1004_0", "组1蓄电池放电终止个数", "int", "",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(1, 1); },
                 [&](string args) -> int {
                     int n  = atoi(args.c_str());
                     return 0;
    });

    AddTelemetry(pid, "3_1005_0", "组1蓄电池组放电终止电压", "float", "",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(check_param_[0].v_group_thr, 1); },
                 [&](string args) -> int {
                      check_param_[0].v_group_thr = atof(args.c_str());
                     return 0;
    });


    AddTelemetry(pid, "3_1006_0", "组1蓄电池组单体终止电压", "float", "",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(check_param_[0].v_bat_thr, 1); },
                 [&](string args) -> int {
                      check_param_[0].v_bat_thr = atof(args.c_str());
                     return 0;
    });
    AddTelemetry(pid, "3_1007_0", "组1蓄电池组单体终止温度", "float", "℃",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(check_param_[0].t_bat_thr, 1); },
                 [&](string args) -> int {
                      check_param_[0].t_bat_thr = atof(args.c_str());
                     return 0;
    });
    AddTelemetry(pid, "3_1009_0", "组1核容测试开关", "int", "",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(1, 1); },
                 [&](string args) -> int {
                   int sw = atoi(args.c_str());
                   if(1 == sw){
                     string ip = "192.168.0.1";
                     CapCheck(0, ip);
                   }else if(0 == sw){
                     StopCheck(0, 1);
                   }
                  return 0;
    });
    AddTelemetry(pid, "3_1010_0", "组1K/D测试开关", "int", "",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(1, 1); },
                 [&](string args) -> int {
                   int sw = atoi(args.c_str());
                   if(1 == sw){
                     KdCheck(0);
                   }else if(0 == sw){
                     StopCheck(0, 1);
                   }
                  return 0;
    });

    AddTelemetry(pid, "1_1011_1", "组1第1节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[0].v, 1);
    });
    AddTelemetry(pid, "1_1012_1", "组1第1节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[0].t, 1);
    });
    AddTelemetry(pid, "2_1011_1", "组1第1节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[0].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1012_1", "组1第1节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[0].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1013_1", "组1第1节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[0].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1014_1", "组1第1节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[0].alarm_volume, 1);
    });
  //////
    AddTelemetry(pid, "1_1021_2", "组1第2节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[1].v, 1);
    });
    AddTelemetry(pid, "1_1022_2", "组1第2节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[1].t, 1);
    });
    AddTelemetry(pid, "2_1021_2", "组1第2节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[1].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1022_2", "组1第2节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[1].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1023_2", "组1第2节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[1].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1024_2", "组1第2节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[1].alarm_volume, 1);
    });
///////
    AddTelemetry(pid, "1_1031_3", "组1第3节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[2].v, 1);
    });
    AddTelemetry(pid, "1_1032_3", "组1第3节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[2].t, 1);
    });
    AddTelemetry(pid, "2_1031_3", "组1第3节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[2].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1032_3", "组1第3节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[2].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1033_3", "组1第3节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[2].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1034_3", "组1第3节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[2].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_1041_4", "组1第4节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[3].v, 1);
    });
    AddTelemetry(pid, "1_1042_4", "组1第4节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[3].t, 1);
    });
    AddTelemetry(pid, "2_1041_4", "组1第4节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[3].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1042_4", "组1第4节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[3].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1043_4", "组1第4节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[3].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1044_4", "组1第4节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[3].alarm_volume, 1);
    });
//////
    AddTelemetry(pid, "1_1051_5", "组1第5节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[4].v, 1);
    });
    AddTelemetry(pid, "1_1052_5", "组1第5节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[4].t, 1);
    });
    AddTelemetry(pid, "2_1051_5", "组1第5节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[4].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1052_5", "组1第5节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[4].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1053_5", "组1第5节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[4].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1054_5", "组1第5节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[4].alarm_volume, 1);
    });
//////
    AddTelemetry(pid, "1_1061_6", "组1第6节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[5].v, 1);
    });
    AddTelemetry(pid, "1_1062_6", "组1第6节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[5].t, 1);
    });
    AddTelemetry(pid, "2_1061_6", "组1第6节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[5].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1062_6", "组1第6节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[5].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1063_6", "组1第6节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[5].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1064_6", "组1第6节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[5].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_1071_7", "组1第7节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[6].v, 1);
    });
    AddTelemetry(pid, "1_1072_7", "组1第7节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[6].t, 1);
    });
    AddTelemetry(pid, "2_1071_7", "组1第7节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[6].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1072_7", "组1第7节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[6].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1073_7", "组1第7节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[6].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1074_7", "组1第7节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[6].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_1081_8", "组1第8节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[7].v, 1);
    });
    AddTelemetry(pid, "1_1082_8", "组1第8节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[7].t, 1);
    });
    AddTelemetry(pid, "2_1081_8", "组1第8节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[7].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1082_8", "组1第8节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[7].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1083_8", "组1第8节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[7].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1084_8", "组1第8节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[7].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_1091_9", "组1第9节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[8].v, 1);
    });
    AddTelemetry(pid, "1_1092_9", "组1第9节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[8].t, 1);
    });
    AddTelemetry(pid, "2_1091_9", "组1第9节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[8].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1092_9", "组1第9节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[8].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1093_9", "组1第9节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[8].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1094_9", "组1第9节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[8].alarm_volume, 1);
    });

//10 --- 19
    AddTelemetry(pid, "1_1101_10", "组1第10节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[9].v, 1);
    });
    AddTelemetry(pid, "1_1102_10", "组1第10节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[9].t, 1);
    });
    AddTelemetry(pid, "2_1101_10", "组1第10节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[9].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1102_10", "组1第10节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[9].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1103_10", "组1第10节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[9].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1104_10", "组1第10节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[9].alarm_volume, 1);
    });
  
    AddTelemetry(pid, "1_1111_11", "组1第11节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[10].v, 1);
    });
    AddTelemetry(pid, "1_1112_11", "组1第11节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[10].t, 1);
    });
    AddTelemetry(pid, "2_1111_11", "组1第11节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[10].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1112_11", "组1第11节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[10].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1113_11", "组1第11节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[10].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1114_11", "组1第11节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[10].alarm_volume, 1);
    });
  //////
    AddTelemetry(pid, "1_1121_12", "组1第12节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[11].v, 1);
    });
    AddTelemetry(pid, "1_1122_12", "组1第12节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[11].t, 1);
    });
    AddTelemetry(pid, "2_1121_12", "组1第12节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[11].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1122_12", "组1第12节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[11].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1123_12", "组1第12节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[11].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1124_12", "组1第12节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[11].alarm_volume, 1);
    });
///////
    AddTelemetry(pid, "1_1131_13", "组1第13节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[12].v, 1);
    });
    AddTelemetry(pid, "1_1132_13", "组1第13节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[12].t, 1);
    });
    AddTelemetry(pid, "2_1131_13", "组1第13节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[12].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1132_13", "组1第13节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[12].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1133_13", "组1第13节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[12].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1134_13", "组1第13节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[12].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_1141_14", "组1第14节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[13].v, 1);
    });
    AddTelemetry(pid, "1_1142_14", "组1第14节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[13].t, 1);
    });
    AddTelemetry(pid, "2_1141_14", "组1第14节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[13].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1142_14", "组1第14节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[13].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1143_14", "组1第14节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[13].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1144_14", "组1第14节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[13].alarm_volume, 1);
    });
//////
    AddTelemetry(pid, "1_1151_15", "组1第15节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[14].v, 1);
    });
    AddTelemetry(pid, "1_1152_15", "组1第15节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[14].t, 1);
    });
    AddTelemetry(pid, "2_1151_15", "组1第15节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[14].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1152_15", "组1第15节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[14].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1153_15", "组1第15节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[14].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1154_15", "组1第15节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[14].alarm_volume, 1);
    });
//////
    AddTelemetry(pid, "1_1161_16", "组1第16节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[15].v, 1);
    });
    AddTelemetry(pid, "1_1162_16", "组1第16节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[15].t, 1);
    });
    AddTelemetry(pid, "2_1161_16", "组1第16节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[15].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1162_16", "组1第16节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[15].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1163_16", "组1第16节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[15].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1164_16", "组1第16节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[15].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_1171_17", "组1第17节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[16].v, 1);
    });
    AddTelemetry(pid, "1_1172_17", "组1第17节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[16].t, 1);
    });
    AddTelemetry(pid, "2_1171_17", "组1第17节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[16].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1172_17", "组1第17节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[16].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1173_17", "组1第17节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[16].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1174_17", "组1第17节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[16].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_1181_18", "组1第18节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[17].v, 1);
    });
    AddTelemetry(pid, "1_1182_18", "组1第18节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[17].t, 1);
    });
    AddTelemetry(pid, "2_1181_18", "组1第18节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[17].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1182_18", "组1第18节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[17].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1183_18", "组1第18节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[17].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1184_18", "组1第18节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[17].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_1191_19", "组1第19节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[18].v, 1);
    });
    AddTelemetry(pid, "1_1192_19", "组1第19节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[18].t, 1);
    });
    AddTelemetry(pid, "2_1191_19", "组1第19节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[18].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1192_19", "组1第19节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[18].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1193_19", "组1第19节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[18].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1194_19", "组1第19节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[18].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_1201_20", "组1第20节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[19].v, 1);
    });
    AddTelemetry(pid, "1_1202_20", "组1第20节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[19].t, 1);
    });
    AddTelemetry(pid, "2_1201_20", "组1第20节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[19].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1202_20", "组1第20节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[19].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1203_20", "组1第20节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[19].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1204_20", "组1第20节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[19].alarm_volume, 1);
    });
  
    AddTelemetry(pid, "1_1211_21", "组1第21节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[20].v, 1);
    });
    AddTelemetry(pid, "1_1212_21", "组1第21节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[20].t, 1);
    });
    AddTelemetry(pid, "2_1211_21", "组1第21节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[20].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1212_21", "组1第21节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[20].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1213_21", "组1第21节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[20].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1214_21", "组1第21节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[20].alarm_volume, 1);
    });
  //////
    AddTelemetry(pid, "1_1221_22", "组1第22节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[21].v, 1);
    });
    AddTelemetry(pid, "1_1222_22", "组1第22节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[21].t, 1);
    });
    AddTelemetry(pid, "2_1221_22", "组1第22节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[21].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1222_22", "组1第22节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[21].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1223_22", "组1第22节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[21].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1224_22", "组1第22节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[21].alarm_volume, 1);
    });
///////
    AddTelemetry(pid, "1_1231_23", "组1第23节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[22].v, 1);
    });
    AddTelemetry(pid, "1_1232_23", "组1第23节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[22].t, 1);
    });
    AddTelemetry(pid, "2_1231_23", "组1第23节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[22].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1232_23", "组1第23节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[22].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1233_23", "组1第23节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[22].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1234_23", "组1第23节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[22].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_1241_24", "组1第24节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[23].v, 1);
    });
    AddTelemetry(pid, "1_1242_24", "组1第24节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[23].t, 1);
    });
    AddTelemetry(pid, "2_1241_24", "组1第24节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[23].alarm_v, 1);
    });
    AddTelemetry(pid, "2_1242_24", "组1第24节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[23].alarm_r, 1);
    });
    AddTelemetry(pid, "2_1243_24", "组1第24节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[23].alarm_t, 1);
    });
    AddTelemetry(pid, "2_1244_24", "组1第24节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].bat_info[23].alarm_volume, 1);
    });
//************************组2
    AddTelemetry(pid, "2_2001_0", "组2系统工作状态", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].check_status, 1);
    });

    AddTelemetry(pid, "2_2002_0", "组2K1开关状态", "int", "", [&]() -> shared_ptr<Metric> {
      int s = 0;
      int charge_s = check_info_[1].charge_status;
      int check_s = check_info_[1].check_status;
      if(charge_s < 6){
        s = 1;
        if(Capacity::CapCheckStates::K1K2 != check_s && CAP_CHECK == charge_s){
            s = 0;
        }
      }
      return make_shared<Metric>(s, 1);
    });

    AddTelemetry(pid, "2_2003_0", "组2K2,K3开关状态", "int", "", [&]() -> shared_ptr<Metric> {
        int s = 0;
      int charge_s = check_info_[1].charge_status;
      int check_s = check_info_[1].check_status;
      if(ChargeStatus::CAP_CHECK  == charge_s || ChargeStatus::CAP_DISCHARGE  == charge_s || ChargeStatus::CAP_CHARGE  == charge_s){
        s = 1;
      }
      return make_shared<Metric>(s, 1);
    });

    AddTelemetry(pid, "1_2001_0", "组2K1触点电阻", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].r_k1, 1);
    });
    AddTelemetry(pid, "1_2002_0", "组2K1触点测试电流", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].i_k1, 1);
    });
    AddTelemetry(pid, "1_2003_0", "组2D1导通压降", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].v_d1, 1);
    });
    AddTelemetry(pid, "1_2004_0", "组2D1导通测试电流", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].i_d1, 1);
    });
    AddTelemetry(pid, "1_2005_0", "组2装置内部温度", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].temp_inner, 1);
    });
      AddTelemetry(pid, "1_20011_0", "组2组电压", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].v_group, 1);
    });
      AddTelemetry(pid, "1_20012_0", "组2组电流", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].i_group, 1);
    });
      AddTelemetry(pid, "1_20013_0", "组2在线端电压", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].v_bus, 1);
    });
    AddTelemetry(pid, "2_2004_0", "组2操作指令返回结果", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].rc_act, 1);
    });
    AddTelemetry(pid, "2_2006_0", "组2核容装置验签返回值", "string", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(key_check_, 1);
    });
    AddTelemetry(pid, "2_2008_0", "组2接触器K1告警", "string", "", [&]() -> shared_ptr<Metric> {
      int s = (check_info_[1].alarm_k1 == "正常") ? 0:1;
      return make_shared<Metric>(s, 1);
    });
    AddTelemetry(pid, "2_2009_0", "组2核容装置通讯告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].alarm_comm, 1);
    });
    AddTelemetry(pid, "2_20010_0", "组2核容装置过温告警", "string", "", [&]() -> shared_ptr<Metric> {
      int alarm = check_info_[1].temp_inner > 85 ? 1:0;
      return make_shared<Metric>(alarm, 1);
    });
    AddTelemetry(pid, "2_20011_0", "组2二极管D1告警", "int", "", [&]() -> shared_ptr<Metric> {
      int s = (check_info_[1].alarm_d1 == "正常") ? 0:1;
      return make_shared<Metric>(s, 1);
    });
    AddTelemetry(pid, "2_20012_0", "组2第1个干节点告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(0, 1);
    });
    AddTelemetry(pid, "2_20013_0", "组2第2个干节点告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(0, 1);
    });
    AddTelemetry(pid, "2_20014_0", "组2核容装置总告警", "int", "", [&]() -> shared_ptr<Metric> {
      int s = (check_info_[1].check_failed == CapCheckFailed::NO_FAILED) ? 0:1;
      return make_shared<Metric>(s, 1);
    });
    AddTelemetry(pid, "2_20015_0", "组2核容装终止原因", "int", "", [&]() -> shared_ptr<Metric> {
      int s = check_info_[1].check_failed;
      return make_shared<Metric>(s, 1);
    });
    AddTelemetry(pid, "1_2006_0", "组2核容装终止时已放电容量", "float", "Ah", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].volume_dis / 3600, 1);
    });

    AddTelemetry(pid, "1_2007_0", "组2核容装终止时已放电时间", "float", "h", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(float(check_info_[1].tm_dis), 1);
    });
    AddTelemetry(pid, "1_2008_0", "组2核容装终止组电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].v_group, 1);
    });
    AddTelemetry(pid, "1_2009_0", "组2核容装终止时蓄电池组端电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].v_bus, 1);
    });
    AddTelemetry(pid, "1_20010_0", "组2核容装终止时核容电流", "float", "A", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].i_group, 1);
    });
    AddTelemetry(pid, "2_2016_0", "组2核容装电池组电压告警", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(0, 1);
    });

    AddTelemetry(pid, "3_2001_0", "组2放电电流设置", "float", "A ",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(check_param_[0].i_discharge, 1); },
                 [&](string args) -> int {
                     check_param_[1].i_discharge = atof(args.c_str());
                     return 0;
    });
    AddTelemetry(pid, "3_2002_0", "组2放电时长设置", "float", "h",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(check_param_[1].time_discharge, 1); },
                 [&](string args) -> int {
                     check_param_[1].time_discharge = atof(args.c_str());
                     return 0;
    });
    AddTelemetry(pid, "3_2003_0", "组2放电容量设置", "float", "h",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(check_param_[1].vol_discharge, 1); },
                 [&](string args) -> int {
                     check_param_[1].vol_discharge = atof(args.c_str());
                     return 0;
    });
    AddTelemetry(pid, "3_2004_0", "组2蓄电池放电终止个数", "int", "",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(1, 1); },
                 [&](string args) -> int {
                     int n  = atoi(args.c_str());
                     return 0;
    });

    AddTelemetry(pid, "3_2005_0", "组2蓄电池组放电终止电压", "float", "",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(check_param_[1].v_group_thr, 1); },
                 [&](string args) -> int {
                      check_param_[1].v_group_thr = atof(args.c_str());
                     return 0;
    });


    AddTelemetry(pid, "3_2006_0", "组2蓄电池组单体终止电压", "float", "",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(check_param_[1].v_bat_thr, 1); },
                 [&](string args) -> int {
                      check_param_[1].v_bat_thr = atof(args.c_str());
                     return 0;
    });
    AddTelemetry(pid, "3_2007_0", "组2蓄电池组单体终止温度", "float", "℃",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(check_param_[1].t_bat_thr, 1); },
                 [&](string args) -> int {
                      check_param_[1].t_bat_thr = atof(args.c_str());
                     return 0;
    });
    AddTelemetry(pid, "3_2009_0", "组2核容测试开关", "int", "",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(1, 1); },
                 [&](string args) -> int {
                   int sw = atoi(args.c_str());
                   if(1 == sw){
                     string ip = "192.168.0.1";
                     CapCheck(1, ip);
                   }else if(0 == sw){
                     StopCheck(1, 1);
                   }
                  return 0;
    });
    AddTelemetry(pid, "3_2010_0", "组2K/D测试开关", "int", "",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(1, 1); },
                 [&](string args) -> int {
                   int sw = atoi(args.c_str());
                   if(1 == sw){
                     KdCheck(1);
                   }else if(0 == sw){
                     StopCheck(1, 1);
                   }
                  return 0;
    });

    AddTelemetry(pid, "1_2011_1", "组2第1节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[0].v, 1);
    });
    AddTelemetry(pid, "1_2012_1", "组2第1节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[0].t, 1);
    });
    AddTelemetry(pid, "2_2011_1", "组2第1节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[0].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2012_1", "组2第1节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[0].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2013_1", "组2第1节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[0].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2014_1", "组2第1节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[0].alarm_volume, 1);
    });
  //////
    AddTelemetry(pid, "1_2021_2", "组2第2节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[1].v, 1);
    });
    AddTelemetry(pid, "1_2022_2", "组2第2节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[1].t, 1);
    });
    AddTelemetry(pid, "2_2021_2", "组2第2节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[1].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2022_2", "组2第2节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[1].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2023_2", "组2第2节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[1].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2024_2", "组2第2节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[1].alarm_volume, 1);
    });
///////
    AddTelemetry(pid, "1_2031_3", "组2第3节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[2].v, 1);
    });
    AddTelemetry(pid, "1_2032_3", "组2第3节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[2].t, 1);
    });
    AddTelemetry(pid, "2_2031_3", "组2第3节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[2].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2032_3", "组2第3节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[2].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2033_3", "组2第3节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[2].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2034_3", "组2第3节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[2].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_2041_4", "组2第4节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[3].v, 1);
    });
    AddTelemetry(pid, "1_2042_4", "组2第4节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[3].t, 1);
    });
    AddTelemetry(pid, "2_2041_4", "组2第4节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[3].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2042_4", "组2第4节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[3].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2043_4", "组2第4节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[3].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2044_4", "组2第4节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[3].alarm_volume, 1);
    });
//////
    AddTelemetry(pid, "1_2051_5", "组2第5节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[4].v, 1);
    });
    AddTelemetry(pid, "1_2052_5", "组2第5节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[4].t, 1);
    });
    AddTelemetry(pid, "2_2051_5", "组2第5节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[4].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2052_5", "组2第5节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[4].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2053_5", "组2第5节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[4].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2054_5", "组2第5节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[4].alarm_volume, 1);
    });
//////
    AddTelemetry(pid, "1_2061_6", "组2第6节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[5].v, 1);
    });
    AddTelemetry(pid, "1_2062_6", "组2第6节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[5].t, 1);
    });
    AddTelemetry(pid, "2_2061_6", "组2第6节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[5].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2062_6", "组2第6节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[5].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2063_6", "组2第6节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[5].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2064_6", "组2第6节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[5].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_2071_7", "组2第7节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[6].v, 1);
    });
    AddTelemetry(pid, "1_2072_7", "组2第7节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[6].t, 1);
    });
    AddTelemetry(pid, "2_2071_7", "组2第7节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[6].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2072_7", "组2第7节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[6].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2073_7", "组2第7节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[6].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2074_7", "组2第7节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[6].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_2081_8", "组2第8节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[7].v, 1);
    });
    AddTelemetry(pid, "1_2082_8", "组2第8节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[7].t, 1);
    });
    AddTelemetry(pid, "2_2081_8", "组2第8节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[7].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2082_8", "组2第8节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[7].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2083_8", "组2第8节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[7].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2084_8", "组2第8节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[7].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_2091_9", "组2第9节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[8].v, 1);
    });
    AddTelemetry(pid, "1_2092_9", "组2第9节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[8].t, 1);
    });
    AddTelemetry(pid, "2_2091_9", "组2第9节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[8].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2092_9", "组2第9节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[8].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2093_9", "组2第9节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[8].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2094_9", "组2第9节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[8].alarm_volume, 1);
    });

//10 --- 19
    AddTelemetry(pid, "1_2101_10", "组2第10节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[9].v, 1);
    });
    AddTelemetry(pid, "1_2102_10", "组2第10节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[9].t, 1);
    });
    AddTelemetry(pid, "2_2101_10", "组2第10节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[9].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2102_10", "组2第10节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[9].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2103_10", "组2第10节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[9].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2104_10", "组2第10节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[9].alarm_volume, 1);
    });
  
    AddTelemetry(pid, "1_2111_11", "组2第11节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[10].v, 1);
    });
    AddTelemetry(pid, "1_2112_11", "组2第11节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[10].t, 1);
    });
    AddTelemetry(pid, "2_2111_11", "组2第11节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[10].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2112_11", "组2第11节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[10].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2113_11", "组2第11节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[10].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2114_11", "组2第11节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[10].alarm_volume, 1);
    });
  //////
    AddTelemetry(pid, "1_2121_12", "组2第12节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[11].v, 1);
    });
    AddTelemetry(pid, "1_2122_12", "组2第12节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[11].t, 1);
    });
    AddTelemetry(pid, "2_2121_12", "组2第12节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[11].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2122_12", "组2第12节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[11].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2123_12", "组2第12节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[11].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2124_12", "组2第12节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[11].alarm_volume, 1);
    });
///////
    AddTelemetry(pid, "1_2131_13", "组2第13节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[12].v, 1);
    });
    AddTelemetry(pid, "1_2132_13", "组2第13节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[12].t, 1);
    });
    AddTelemetry(pid, "2_2131_13", "组2第13节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[12].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2132_13", "组2第13节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[12].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2133_13", "组2第13节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[12].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2134_13", "组2第13节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[12].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_2141_14", "组2第14节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[13].v, 1);
    });
    AddTelemetry(pid, "1_2142_14", "组2第14节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[13].t, 1);
    });
    AddTelemetry(pid, "2_2141_14", "组2第14节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[13].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2142_14", "组2第14节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[13].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2143_14", "组2第14节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[13].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2144_14", "组2第14节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[13].alarm_volume, 1);
    });
//////
    AddTelemetry(pid, "1_2151_15", "组2第15节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[14].v, 1);
    });
    AddTelemetry(pid, "1_2152_15", "组2第15节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[14].t, 1);
    });
    AddTelemetry(pid, "2_2151_15", "组2第15节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[14].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2152_15", "组2第15节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[14].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2153_15", "组2第15节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[14].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2154_15", "组2第15节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[14].alarm_volume, 1);
    });
//////
    AddTelemetry(pid, "1_2161_16", "组2第16节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[15].v, 1);
    });
    AddTelemetry(pid, "1_2162_16", "组2第16节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[15].t, 1);
    });
    AddTelemetry(pid, "2_2161_16", "组2第16节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[15].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2162_16", "组2第16节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[15].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2163_16", "组2第16节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[15].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2164_16", "组2第16节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[15].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_2171_17", "组2第17节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[16].v, 1);
    });
    AddTelemetry(pid, "1_2172_17", "组2第17节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[16].t, 1);
    });
    AddTelemetry(pid, "2_2171_17", "组2第17节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[16].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2172_17", "组2第17节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[16].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2173_17", "组2第17节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[16].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2174_17", "组2第17节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[16].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_2181_18", "组2第18节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[17].v, 1);
    });
    AddTelemetry(pid, "1_2182_18", "组2第18节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[17].t, 1);
    });
    AddTelemetry(pid, "2_2181_18", "组2第18节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[17].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2182_18", "组2第18节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[17].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2183_18", "组2第18节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[17].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2184_18", "组2第18节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[17].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_2191_19", "组2第19节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[18].v, 1);
    });
    AddTelemetry(pid, "1_2192_19", "组2第19节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[18].t, 1);
    });
    AddTelemetry(pid, "2_2191_19", "组2第19节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[18].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2192_19", "组2第19节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[18].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2193_19", "组2第19节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[18].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2194_19", "组2第19节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[18].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_2201_20", "组2第20节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[19].v, 1);
    });
    AddTelemetry(pid, "1_2202_20", "组2第20节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[19].t, 1);
    });
    AddTelemetry(pid, "2_2201_20", "组2第20节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[19].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2202_20", "组2第20节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[19].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2203_20", "组2第20节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[19].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2204_20", "组2第20节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[19].alarm_volume, 1);
    });
  
    AddTelemetry(pid, "1_2211_21", "组2第21节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[20].v, 1);
    });
    AddTelemetry(pid, "1_2212_21", "组2第21节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[20].t, 1);
    });
    AddTelemetry(pid, "2_2211_21", "组2第21节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[20].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2212_21", "组2第21节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[20].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2213_21", "组2第21节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[20].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2214_21", "组2第21节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[20].alarm_volume, 1);
    });
  //////
    AddTelemetry(pid, "1_2221_22", "组2第22节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[21].v, 1);
    });
    AddTelemetry(pid, "1_2222_22", "组2第22节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[21].t, 1);
    });
    AddTelemetry(pid, "2_2221_22", "组2第22节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[21].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2222_22", "组2第22节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[21].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2223_22", "组2第22节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[21].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2224_22", "组2第22节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[21].alarm_volume, 1);
    });
///////
    AddTelemetry(pid, "1_2231_23", "组2第23节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[22].v, 1);
    });
    AddTelemetry(pid, "1_2232_23", "组2第23节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[22].t, 1);
    });
    AddTelemetry(pid, "2_2231_23", "组2第23节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[22].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2232_23", "组2第23节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[22].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2233_23", "组2第23节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[22].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2234_23", "组2第23节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[22].alarm_volume, 1);
    });

    AddTelemetry(pid, "1_2241_24", "组2第24节核容终止时电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[23].v, 1);
    });
    AddTelemetry(pid, "1_2242_24", "组2第24节核容终止时温度", "float", "℃", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[23].t, 1);
    });
    AddTelemetry(pid, "2_2241_24", "组2第24节电池电压告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[23].alarm_v, 1);
    });
    AddTelemetry(pid, "2_2242_24", "组2第24节电池内组告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[23].alarm_r, 1);
    });
    AddTelemetry(pid, "2_2243_24", "组2第24节电池温度告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[23].alarm_t, 1);
    });
    AddTelemetry(pid, "2_2244_24", "组2第24节电池剩余容量告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[1].bat_info[23].alarm_volume, 1);
    });

}


  int CapacityCheck::Invalidate(int mod) {
  for (auto tele : mpTelemetry_) {
    std::shared_ptr<Metric> m = nullptr;
    if (mod == 0) {
      m = tele.second->GetterMetric(valuePushMax_);
    } else {
      m = tele.second->GetterMetric();
    }
    if (m != nullptr) {
      MetricManager::GetInstance().AddMetric(m);
    }
  }
  return 0;
}

void CapacityCheck::UpdateCapCheckBatInfo(int gno){
  int groupno = gno;
  if(-1 == gno || gno > 1){
    groupno = group_no_;
  }

  auto group = GroupManager::GetInstance().GetGroup(groupno);
  if (nullptr != group ){
      int b_size = group->GetBatsSize();
      for (int i = 0; i < b_size; i++){
        auto bat = group->GetBattery(i+1);
        if (nullptr == bat){
          SPDLOG_ERROR("bat get nullptr, group no is:{0}", i+1);
          continue;
        }
        auto [v_bat, t_bat, r_bat, lmt_bat, lmrt_bat, r_up_bat, t_rate_bat] = bat->GetLegalMeasureData();
        check_info_[groupno].bat_info[i].v = v_bat;
        check_info_[groupno].bat_info[i].t = t_bat;
      }
    }else{
      SPDLOG_ERROR("group get nullptr, no is:{0}", groupno);
    }
}


CapCheckStates CapacityCheck::GetDestState(int gno){
  return state_dest_idx_;
}

ChargeStatus CapacityCheck::GetChargeStatus(int gno){
  int groupno = gno;
  if(-1 == gno || gno > 1){
    groupno = group_no_;
  }
  return check_info_[groupno].charge_status;
}

CapCheckStates CapacityCheck::GetCheckStatus(int gno){
  int groupno = gno;
  if(-1 == gno || gno > 1){
    groupno = group_no_;
  }
  return check_info_[groupno].check_status;
}

//CONSTRUCT
void CapacityCheck::ConsCompleteEvent(int gno){
  int groupno = gno;
  if(-1 == gno || gno > 1){
    groupno = group_no_;
  }

  auto dumy = GetCheckInfo(gno);
  std::shared_ptr<Record> rd = RecordManager::GetInstance().GetLastRecord();
  if(nullptr != rd){
    auto cycle_cell = std::make_shared<EventState>(EventState{1,rd->tm_start,"cap check complete","","","",0});
    std::list<std::shared_ptr<EventState>> life_cycle;
    life_cycle.push_back(cycle_cell);

    json params = json::array();
    json pm;
    if(0 == groupno){
      pm["name"] = "0_18_3_1001_0";
      pm["value"] = fmt::format("{:.{}f}", check_param_[0].i_discharge, 3);
      // pm["value"] = std::to_string(check_param_[0].i_discharge);
      params.push_back(pm);
      pm["name"] = "0_18_3_1002_0";
      pm["value"] = fmt::format("{:.{}f}", check_param_[0].time_discharge, 3);
      // pm["value"] = std::to_string(check_param_[0].time_discharge);
      params.push_back(pm);
      pm["name"] = "0_18_3_1003_0";
      pm["value"] = fmt::format("{:.{}f}", check_param_[0].vol_discharge, 3);
      // pm["value"] = std::to_string(check_param_[0].vol_discharge);
      params.push_back(pm);
      pm["name"] = "0_18_3_1004_0";
      pm["value"] = std::to_string(1);
      params.push_back(pm);
      pm["name"] = "0_18_3_1005_0";
      pm["value"] = fmt::format("{:.{}f}", check_param_[0].v_group_thr, 3);
      // pm["value"] = std::to_string(check_param_[0].v_group_thr);
      params.push_back(pm);
      pm["name"] = "0_18_3_1006_0";
      pm["value"] = fmt::format("{:.{}f}", check_param_[0].v_bat_thr, 3);
      // pm["value"] = std::to_string(check_param_[0].v_bat_thr);
      params.push_back(pm);
      pm["name"] = "0_18_3_1007_0";
      pm["value"] = fmt::format("{:.{}f}", check_param_[0].t_bat_thr, 3);
      pm["value"] = std::to_string(check_param_[0].t_bat_thr);
      params.push_back(pm);
    }else{
      pm["name"] = "0_18_3_2001_0";
      pm["value"] = std::to_string(check_param_[1].i_discharge);
      params.push_back(pm);
      pm["name"] = "0_18_3_2002_0";
      pm["value"] = std::to_string(check_param_[1].time_discharge);
      params.push_back(pm);
      pm["name"] = "0_18_3_2003_0";
      pm["value"] = std::to_string(check_param_[1].vol_discharge);
      params.push_back(pm);
      pm["name"] = "0_18_3_2004_0";
      pm["value"] = std::to_string(1);
      params.push_back(pm);
      pm["name"] = "0_18_3_2005_0";
      pm["value"] = std::to_string(check_param_[1].v_group_thr);
      params.push_back(pm);
      pm["name"] = "0_18_3_2006_0";
      pm["value"] = std::to_string(check_param_[1].v_bat_thr);
      params.push_back(pm);
      pm["name"] = "0_18_3_2007_0";
      pm["value"] = std::to_string(check_param_[1].t_bat_thr);
      params.push_back(pm);
    }
    json details = json::array();
    json dt;
    if(0 == groupno){
      dt["name"] = "0_18_2_10015_0";
      dt["value"] = CapCheckFailedName[rd->reason];
      details.push_back(dt);
      dt["name"] = "0_18_1_1006_0";
      dt["value"] = fmt::format("{:.{}f}", rd->volume, 3);
      // dt["value"] = std::to_string(rd->volume);
      details.push_back(dt);
      dt["name"] = "0_18_1_1007_0";
      dt["value"] = std::to_string(rd->tm_len);
      details.push_back(dt);
      dt["name"] = "0_18_1_1008_0";
      dt["value"] = fmt::format("{:.{}f}", rd->v_group_stop, 3);
      // dt["value"] = std::to_string(rd->v_group_stop);
      details.push_back(dt);
      dt["name"] = "0_18_3_11_0";
      dt["value"] = std::to_string(check_info_[0].time_start);
      details.push_back(dt);
      dt["name"] = "0_18_1_10014_0";
      dt["value"] = std::to_string(check_info_[0].time_stop);
      details.push_back(dt);
      dt["name"] = "0_18_1_10196_0";
      dt["value"] = fmt::format("{:.{}f}", check_info_[0].v_bat_stop_min, 3);
      // dt["value"] = std::to_string(check_info_[0].v_bat_stop_min);
      details.push_back(dt);
    }else{
      dt["name"] = "0_18_2_20015_0";
      dt["value"] = CapCheckFailedName[rd->reason];
      details.push_back(dt);
      dt["name"] = "0_18_1_2006_0";
      dt["value"] = std::to_string(rd->volume);
      details.push_back(dt);
      dt["name"] = "0_18_1_2007_0";
      dt["value"] = std::to_string(rd->tm_len);
      details.push_back(dt);
      dt["name"] = "0_18_1_2008_0";
      dt["value"] = std::to_string(rd->v_group_stop);
      details.push_back(dt);
    }
    json history = json::array();
//终止时单体电压&电池组电压信息
// groupno
//get batsize
    GroupManager& grp_mgr = GroupManager::GetInstance();
    auto group = grp_mgr.GetGroup(groupno);
    if (nullptr != group ){
      int b_size = group->GetBatsSize();
      for (int i = 0; i < b_size; i++){
        string id_bat_v = "0_18_1_" + std::to_string(groupno+1) + "0" + std::to_string(i+1)  + "1_" +std::to_string(i+1) ;
        float v = check_info_[groupno].bat_info[i].v;
        json dh;
        dh["resource_id"] = id_bat_v;
        dh["value"] = v;
        dh["timestamp"] = check_info_[groupno].time_stop;
        history.push_back(dh);
      }
    }

    string id_v_group = "0_18_1_" + std::to_string(groupno+1) + "0011_0";
    string id_v_bus = "0_18_1_" + std::to_string(groupno+1) + "0013_0";
    auto groupvs = Capacity::RecordManager::GetInstance().GetGroupVPoints(check_info_[groupno].time_start);
    int cnt = 0;
    for(auto &r : groupvs){
        json js;
        js["resource_id"] = id_v_group;
        js["value"] = r->v_group;
        js["timestamp"] = r->tm;
        history.push_back(js);

        js["resource_id"] = id_v_bus;
        js["value"] = r->v_bus;
        js["timestamp"] = r->tm;
        history.push_back(js);
        cnt ++;
    }

    json conjs;
    //todo
    conjs["task_id"] = task_id;
    conjs["capacity_verification_parameters"] = params;
    conjs["capacity_verification_report_detail"] = details;
    conjs["capacity_verification_history_data"] = history;

    std::string res_id = "0_18_2_1001_0";
    if(1 == groupno){
      res_id = "0_18_2_2001_0";
    }

    std::string cont_str = conjs.dump();
    std::shared_ptr<Capacity::Event> evt = std::make_shared<Capacity::Event>(Capacity::Event{"uuid", res_id,7,3,life_cycle, 10,
      "dtdl:event:info:LeadAcidBattery:CapacityVerificationReport;1", cont_str});
      SPDLOG_INFO("cap_check event construct");
      SPDLOG_INFO("++++++ cap_check_event group_cnt:{0}  len:{1}  event_str:{2}",cnt, cont_str.length() , cont_str);
      MetricManager::GetInstance().PushEvent(evt);
  }else{
    SPDLOG_ERROR("RecordManager get last record return nullptr");
  }
}

void CapacityCheck::AddTelemetry(string pid, string id, string name, string vtype, string unit,
                                function<shared_ptr<Metric>()> getter) {
    auto telem = std::make_shared<Telemetry>(pid, id, name, vtype, unit, getter);
    mpTelemetry_[id] = telem;
    MetricManager::GetInstance().AddTelemetry(telem);
}

void CapacityCheck::AddTelemetry(string pid, string id, string name, string vtype, string unit,
                         function<shared_ptr<Metric>()> getter, function<int(string)> setter) {
    auto telem = std::make_shared<Telemetry>(pid, id, name, vtype, unit, getter, setter);
    mpTelemetry_[id] = telem;
    MetricManager::GetInstance().AddTelemetry(telem);
}

void CapacityCheck::DevDetect(){
  DcManager::GetInstance().DcDetect();
  // std::shared_ptr<CapacityCheck> ccptr = shared_from_this();
  // auto ccptr = shared_from_this();

  // auto kk =  states_[CapCheckStates::K1K2];
  // kk->SetCapCheck(ccptr);
}

// int CapacityCheck::SetParam(const CheckParam& param){
//   if(0 == param.group){
//       group_no_ = 0;
//       memcpy(&(check_param_[0]),&param,sizeof(CheckParam));
//       return 0;
//   }else if(1 == param.group){
//       group_no_ = 1;
//       memcpy(&(check_param_[1]),&param,sizeof(CheckParam));
//       return 0;
//   }else{
//       return -1;
//   }
// }

int CapacityCheck::SetParam(const CheckParam& param){
  if(0 == param.group || 1 == param.group){
      group_no_ = param.group;
      memcpy(&(check_param_[group_no_]),&param,sizeof(CheckParam));
      auto& configGroup = Config::ConfigGroup::GetInstance();
      configGroup.SetCapCheckParam (group_no_, param.i_discharge,param.vol_discharge ,
      param.v_group_thr, param.v_bat_thr ,
      param.t_bat_thr, param.time_discharge );
      configGroup.FileChange();
      configGroup.Save();
      return 0;
  }else{
      return -1;
  }
}

void CapacityCheck::InitParam(){
    auto& configGroup = Config::ConfigGroup::GetInstance();
    group_no_ = configGroup.GetCapCheckGroupId();

    for (int i = 0; i < 2;i++){
      auto [i_d, v_d, v_g, v_b, t_b, tm_dis] = configGroup.GetCapCheckParam(i);
      check_param_[i].i_discharge = i_d ;
      check_param_[i].vol_discharge = v_d;
      check_param_[i].v_group_thr = v_g;
      check_param_[i].v_bat_thr = v_b;
      check_param_[i].t_bat_thr = t_b;
      check_param_[i].time_discharge = tm_dis;
    }
}

void CapacityCheck::InitState(){
  SPDLOG_INFO("init dido and dc at start");
  std::this_thread::sleep_for(13000ms);       //wait dc detect
  // Config::IoBody do1{"DO1_OUT",1};
  // Config::IoBody do2{"DO2_OUT",0};
  // vector<Config::IoBody> dos{do1, do2};
  // Config::ConfigGpio::GetInstance().Set(dos);

  auto &dcm = DcManager::GetInstance();
  dcm.CloseDischargeIn();
  std::this_thread::sleep_for(100ms);
  dcm.CloseDischargeOut();
  std::this_thread::sleep_for(100ms);
  dcm.CloseChargeOut();
  std::this_thread::sleep_for(100ms);
  dcm.CloseChargeIn();

  std::lock_guard<std::mutex> lk(mtx_state_);
  state_cur_ = states_[CapCheckStates::IDLE];
  state_dest_idx_ = CapCheckStates::IDLE;
  CapacityCheck::GetInstance().GetCheckInfo().charge_status = ChargeStatus::GROUP_CHARGE;
}

CheckParam CapacityCheck::GetParam(int gno){
  if(0 == gno){
    return check_param_[0];
  }else if(1 == gno){
    return check_param_[1];
  }else{
    CheckParam pm;
    return pm;
  }
}

void CapacityCheck::KdCheck(int gno){
    std::lock_guard<std::mutex> lk(mtx_state_);
    check_info_[gno].alarm_k1 = "-";
    check_info_[gno].alarm_d1 = "-";
    check_info_[gno].time_start = BAT_INT_MIN;
    check_info_[gno].time_stop = BAT_INT_MIN;
    check_info_[gno].tm_dis = BAT_INT_MIN;
    check_info_[gno].v_bat_stop_min = FLOAT_MIN;
    check_info_[gno].r_k1 = FLOAT_MIN;
    check_info_[gno].i_k1 = FLOAT_MIN;
    check_info_[gno].v_d1 = FLOAT_MIN;
    check_info_[gno].i_d1 = FLOAT_MIN;
    check_info_[gno].charge_status = ChargeStatus::CAP_CHECK;
    state_set_ = true;
    state_cur_ = states_[CapCheckStates::K1K2];
    state_dest_idx_ = CapCheckStates::CAP_PRE_DISCHARGE;
    group_no_ = gno;
}

void CapacityCheck::CapCheck(int gno, string &ip){
    uint32_t ip_u = Util::UtilString::IpToUint(ip);
    string ip_str = Util::UtilString::IpToStr(ip_u);

    int64_t tm = time(NULL);
    SPDLOG_ERROR("++++++++++++++++ ip_str:{0}  gno:{1}  ip:{2}  tm:{3}", ip_str, gno, ip, tm);

    check_info_[gno].time_start = tm;
    check_info_[gno].time_stop = BAT_INT_MIN;
    check_info_[gno].tm_dis = BAT_INT_MIN;
    check_info_[gno].alarm_k1 = "-";
    check_info_[gno].alarm_d1 = "-";
    check_info_[gno].r_k1 = FLOAT_MIN;
    check_info_[gno].i_k1 = FLOAT_MIN;
    check_info_[gno].v_d1 = FLOAT_MIN;
    check_info_[gno].i_d1 = FLOAT_MIN;
    check_info_[gno].v_bat_stop_min = FLOAT_MIN;
    check_info_[gno].charge_status = ChargeStatus::CAP_CHECK;

    RecordManager::GetInstance().RecordStart(gno, tm, ip_u);
    std::lock_guard<std::mutex> lk(mtx_state_);
    state_set_ = true;
    state_cur_ = states_[CapCheckStates::K1K2];
    state_dest_idx_ = CapCheckStates::IDLE;
    group_no_ = gno;
}

void CapacityCheck::StopCheck(int gno, uint8_t type){
  if(nullptr != state_cur_){
    state_dest_idx_ = state_cur_->Abort(type);
  }
}

// void CapacityCheck::workLoop(){
//   while ((true)){
//     if(nullptr != state_cur_){
//       SPDLOG_ERROR("state ids :{0}", state_cur_->GetState());

//       auto idx_nxt = state_cur_->Do();
//       SPDLOG_ERROR("state next ids :{0} dst:{1}", idx_nxt, state_dest_idx_);
//       {
//         std::lock_guard<std::mutex> lk(mtx_state_);
//         if(false == state_set_){  //依据状态机自动跳转状态
//           if(state_dest_idx_ == idx_nxt){   //KD测试结束,跳转idle
//             idx_nxt = CapCheckStates::IDLE;
//           }
//           state_cur_ = states_[idx_nxt];
//           SPDLOG_ERROR("after  cur state idx :{0}  state:{1}",idx_nxt, state_cur_->GetState());
//         }else{                    //用户web页面触发状态更新
//           state_set_ = false;
//         }
//       }
//     }else{
//         std::this_thread::sleep_for(1000ms);
//     }
//   }
// }

void CapacityCheck::InitCapTelemetry(int gno){
  if(gno == 0){
      thread teleg0(&CapacityCheck::InitGroup1Telemetry, this);
      threads_.push_back(std::move(teleg0));
  }else if(gno == 1){
      thread teleg1(&CapacityCheck::InitGroup2Telemetry, this);
      threads_.push_back(std::move(teleg1));
  }
}


void CapacityCheck::InitAllTelemetry(){
  if(0 != access("/proc/net/can",F_OK)){
    SPDLOG_ERROR("/proc/net/can not found, return");
    return ;
  }

  std::this_thread::sleep_for(15000ms);
  GroupManager& grp_mgr = GroupManager::GetInstance();

  auto[aa,bb] = DcManager::GetInstance().GetDcCount();
  if(aa >0 && bb >0){
    auto group_0 = grp_mgr.GetGroup(0);
    if (nullptr != group_0 ){
      SPDLOG_INFO("/proc/net/can not found, return");
      InitGroup1Telemetry();
    }
    auto group_1 = grp_mgr.GetGroup(1);
    if (nullptr != group_1 ){
      InitGroup2Telemetry();
    }
  }
}

void CapacityCheck::workLoop(){
  CapCheckStates idx_nxt = CapCheckStates::IDLE;
  while (running_){
    if(nullptr != state_cur_){
      // SPDLOG_ERROR(" ++++++ state_cur:{0}  dst:{1}  nxt:{2}  set:{3}", state_cur_->GetState(), state_dest_idx_, idx_nxt, state_set_);

      if(true ==  state_set_){
        idx_nxt = state_cur_->Do();
        state_set_ = false;
        state_cur_ = states_[idx_nxt];
        SPDLOG_ERROR(" 00 state_cur:{0}  dst:{1}  nxt:{2}  set:{3}", state_cur_->GetState(), state_dest_idx_, idx_nxt, state_set_);
      }else{
        idx_nxt = state_cur_->Do();
        {
          std::lock_guard<std::mutex> lk(mtx_state_);
          if(state_dest_idx_ == idx_nxt){   //KD测试结束,跳转idle
            idx_nxt = CapCheckStates::IDLE;
          }
          //避免Do()过程中,web设置的state被覆盖.
          if(false == state_set_){
            state_cur_ = states_[idx_nxt];
          }
        }
        // SPDLOG_ERROR(" 11 state_cur:{0}  dst:{1}  nxt:{2}  set:{3}", state_cur_->GetState(), state_dest_idx_, idx_nxt, state_set_);
      }
    }else{
        std::this_thread::sleep_for(1000ms);
    }
  }
}

    //type 1:网关手动,2:紧急按钮, 3:北向中断  4:ke中断

void CapacityCheck::EmergencyButton(){
  int count = 0;
  int north_count = 0;
  while (running_){
    if( 0 == Config::ConfigGpio::GetInstance().IN("DI0_IN")){
      count = 0;
    }
    count++;
    if(count > 3){
      SPDLOG_INFO("EmergencyButton StopCheck gno:{0}", group_no_);
      StopCheck(group_no_,2);
      count = 0;
    }
    if(false== XNorth::NorthManager::GetInstance().GetConnectStatus()){
        SPDLOG_ERROR("north connect status false{0}");
        StopCheck(group_no_,3);
     }
    std::this_thread::sleep_for(1000ms);
  }
}

CapCheckInfo& CapacityCheck::GetCheckInfo(int gno){
  if(0 == gno || 1 ==gno){
    // cap_check_info.temp_inner = GetTempMax();
    DcManager& dc_mgr = DcManager::GetInstance();
    GroupManager& grp_mgr = GroupManager::GetInstance();
    auto group = grp_mgr.GetGroup(gno);
    if (nullptr != group ){
        auto[std_cap, gi, gv, v_min, t_max, v_level, t_level, r_rate_max, t_min, r_max] = group->GetDataForCapCheck();
        check_info_[gno].v_group = gv;
        check_info_[gno].i_load = group->GetGroupILoad();
        check_info_[gno].i_group = gi;
        // check_info_[gno].volume = std_cap;
        check_info_[gno].v_bat_min = v_min;
        check_info_[gno].t_bat_max = t_max;
        check_info_[gno].temp_inner = dc_mgr.GetMaxTemp();
        check_info_[gno].check_failed_str = CapCheckFailedName[check_info_[gno].check_failed];
        //  SPDLOG_ERROR("++++++ temp_inner :{0}",check_info_[gno].temp_inner);
    }
    return check_info_[gno];
  }else{
    return check_info_[group_no_];
  }
}

}  // namespace Xbat
//初始化流程：从配置文件中读取组的配置信息，创建组对象
}

//如何abort
//workloop在调用,如何修改state_cur_
//Do()是耗时操作还是 新线程操作
//capinfo 信息更新