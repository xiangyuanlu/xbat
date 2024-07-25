#include "Capacity/CapacityCheck.h"
#include "Capacity/DcManager.h"
#include "Capacity/RecordManager.h"
#include "fmt/format.h"
#include <ConfigGlobal.h>
#include <math.h>
#include <UtilString.h>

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
  workThread.detach();
  DcManager& dc_mgr = DcManager::GetInstance();
  valuePushMax_ = Config::ConfigGlobal::GetInstance().GetValuePushMax();
  InitTelemetry();
  InitParam();
}

CapacityCheck::~CapacityCheck(){

}

CapacityCheck &CapacityCheck::GetInstance() {
    static CapacityCheck mng;
    return mng;
}

    // auto telem = std::make_shared<Telemetry>("project_root", pid, "XBM-G3000",
    //                                          [&]() -> shared_ptr<Metric> {
    //                                              return make_shared<Metric>(1);
    //                                          });

// void CapacityCheck::InitTelemetry() {
//   string pid_g3000 = "0_" + to_string(XBAT_MAX_GROUP_NUM+1);
//   for(int i=0; i<1; i++){
//     int gno = i;
//     string pid = "0_" + to_string( XBAT_MAX_GROUP_NUM+2 + gno);
//     //name begin from group-1, but id begin from 18
//     auto telem = std::make_shared<Telemetry>("project_root", pid, "Bat-Capacity" + to_string(gno + 1),
//             [&]() -> shared_ptr<Metric> {
//                 return make_shared<Metric>(1);
//     });

//     telem->SetBordType("2.4.9.1.1.3.17");
//     mpTelemetry_[pid] = telem;
//     MetricManager::GetInstance().AddTelemetry(telem);

//     AddTelemetry(pid, "2_1001_0", "组1系统工作状态", "int", "", [&]() -> shared_ptr<Metric> {
//       return make_shared<Metric>(check_info_[i].check_status, 1);
//     });

//     AddTelemetry(pid, "2_1002_0", "组1K1开关状态", "int", "", [&]() -> shared_ptr<Metric> {
//       int s = (check_info_[i].k1_status == "闭合") ? 1:0;
//       return make_shared<Metric>(s, 1);
//     });

//     AddTelemetry(pid, "2_1003_0", "组1K1,K3开关状态", "int", "", [&]() -> shared_ptr<Metric> {
//       int s = (check_info_[i].k2_k3_status == "闭合") ? 1:0;
//       return make_shared<Metric>(s, 1);
//     });

//     AddTelemetry(pid, "1_1001_0", "组1K1触点电阻", "float", "", [&]() -> shared_ptr<Metric> {
//       return make_shared<Metric>(check_info_[i].r_k1, 1);
//     });
//     AddTelemetry(pid, "1_1002_0", "组1K1触点测试电流", "float", "", [&]() -> shared_ptr<Metric> {
//       return make_shared<Metric>(check_info_[i].i_k1, 1);
//     });
//     AddTelemetry(pid, "1_1003_0", "组1D1导通压降", "float", "", [&]() -> shared_ptr<Metric> {
//       return make_shared<Metric>(check_info_[i].v_d1, 1);
//     });
//     AddTelemetry(pid, "1_1004_0", "组1D1导通测试电流", "float", "", [&]() -> shared_ptr<Metric> {
//       return make_shared<Metric>(check_info_[i].i_d1, 1);
//     });
//     AddTelemetry(pid, "1_1005_0", "组1装置内部温度", "float", "", [&]() -> shared_ptr<Metric> {
//       return make_shared<Metric>(check_info_[i].temp_inner, 1);
//     });
//     AddTelemetry(pid, "2_1001_0", "组1操作指令返回结果", "int", "", [&]() -> shared_ptr<Metric> {
//       return make_shared<Metric>(check_info_[i].rc_act, 1);
//     });
//     AddTelemetry(pid_g3000, "2_5_0", "核容装置序列号", "string", "", [&]() -> shared_ptr<Metric> {
//       return make_shared<Metric>(sn, 1);
//     });
//     AddTelemetry(pid_g3000, "2_1006_0", "核容装置验签返回值", "string", "", [&]() -> shared_ptr<Metric> {
//       return make_shared<Metric>(sn, 1);
//     });
//     AddTelemetry(pid_g3000, "2_7_0", "核容装置UkeyID", "string", "", [&]() -> shared_ptr<Metric> {
//       return make_shared<Metric>(sn, 1);
//     });
//     AddTelemetry(pid_g3000, "3_8_0", "设置sign校验值", "string", "",
//                  [&]() -> shared_ptr<Metric> { return make_shared<Metric>(sign, 1); },
//                  [&](string args) -> int {
//                      sign = args;
//                      return 0;
//     });
//     AddTelemetry(pid, "2_1008_0", "组1接触器K1告警", "string", "", [&]() -> shared_ptr<Metric> {
//       int s = (check_info_[i].alarm_k1 == "正常") ? 0:1;
//       return make_shared<Metric>(s, 1);
//     });
//     AddTelemetry(pid, "2_1009_0", "组1核容装置通讯告警", "int", "", [&]() -> shared_ptr<Metric> {
//       return make_shared<Metric>(check_info_[i].alarm_comm, 1);
//     });
//     AddTelemetry(pid, "2_10010_0", "组1核容装置过温告警", "string", "", [&]() -> shared_ptr<Metric> {
//       int alarm = check_info_[i].temp_inner > 85 ? 1:0;
//       return make_shared<Metric>(alarm, 1);
//     });
//     AddTelemetry(pid, "2_10011_0", "组1二极管D1告警", "int", "", [&]() -> shared_ptr<Metric> {
//       int s = (check_info_[i].alarm_d1 == "正常") ? 0:1;
//       return make_shared<Metric>(s, 1);
//     });
//     AddTelemetry(pid, "2_10012_0", "组1第1个干节点告警", "int", "", [&]() -> shared_ptr<Metric> {
//       return make_shared<Metric>(0, 1);
//     });
//     AddTelemetry(pid, "2_10013_0", "组1第2个干节点告警", "int", "", [&]() -> shared_ptr<Metric> {
//       return make_shared<Metric>(0, 1);
//     });
//     AddTelemetry(pid, "2_10014_0", "组1核容装置总告警", "int", "", [&]() -> shared_ptr<Metric> {
//       int s = (check_info_[i].check_failed == CapCheckFailed::NO_FAILED) ? 0:1;
//       return make_shared<Metric>(s, 1);
//     });
//     AddTelemetry(pid, "2_10015_0", "组1核容装终止原因", "int", "", [&]() -> shared_ptr<Metric> {
//       int s = check_info_[i].check_failed;
//       return make_shared<Metric>(s, 1);
//     });
//     AddTelemetry(pid, "1_1006_0", "组1核容装终止时已放电容量", "float", "Ah", [&]() -> shared_ptr<Metric> {
//       return make_shared<Metric>(check_info_[i].volume_dis, 1);
//     });

//     AddTelemetry(pid, "1_1007_0", "组1核容装终止时已放电时间", "float", "h", [&]() -> shared_ptr<Metric> {
//       return make_shared<Metric>(float(check_info_[i].tm_dis), 1);
//     });
//     AddTelemetry(pid, "1_1008_0", "组1核容装终止组电压", "float", "V", [&]() -> shared_ptr<Metric> {
//       return make_shared<Metric>(check_info_[i].v_group, 1);
//     });
//     AddTelemetry(pid, "1_1009_0", "组1核容装终止时蓄电池组端电压", "float", "V", [&]() -> shared_ptr<Metric> {
//       return make_shared<Metric>(check_info_[i].v_bus, 1);
//     });
//     AddTelemetry(pid, "1_10010_0", "组1核容装终止时核容电流", "float", "A", [&]() -> shared_ptr<Metric> {
//       return make_shared<Metric>(check_info_[i].i_group, 1);
//     });
//     AddTelemetry(pid, "2_1016_0", "组1核容装电池组电压告警", "float", "", [&]() -> shared_ptr<Metric> {
//       return make_shared<Metric>(0, 1);
//     });

//     AddTelemetry(pid, "3_1001_0", "组1放电电流设置", "float", "A ",
//                  [&]() -> shared_ptr<Metric> { return make_shared<Metric>(check_param_[i].i_discharge, 1); },
//                  [&](string args) -> int {
//                      check_param_[i].i_discharge = atof(args.c_str());
//                      return 0;
//     });
//     AddTelemetry(pid, "3_1002_0", "组1放电时长设置", "float", "h",
//                  [&]() -> shared_ptr<Metric> { return make_shared<Metric>(1, 1); },
//                  [&](string args) -> int {
//                      check_param_[i].time_discharge = atof(args.c_str());
//                      return 0;
//     });
//     AddTelemetry(pid, "3_1003_0", "组1放电容量设置", "float", "h",
//                  [&]() -> shared_ptr<Metric> { return make_shared<Metric>(check_param_[i].vol_discharge, 1); },
//                  [&](string args) -> int {
//                      check_param_[i].vol_discharge = atof(args.c_str());
//                      return 0;
//     });
//     AddTelemetry(pid, "3_1004_0", "组1蓄电池放电终止个数", "int", "",
//                  [&]() -> shared_ptr<Metric> { return make_shared<Metric>(1, 1); },
//                  [&](string args) -> int {
//                      int n  = atoi(args.c_str());
//                      return 0;
//     });

//     AddTelemetry(pid, "3_1005_0", "组1蓄电池组放电终止电压", "float", "",
//                  [&]() -> shared_ptr<Metric> { return make_shared<Metric>(check_param_[i].v_group_thr, 1); },
//                  [&](string args) -> int {
//                       check_param_[i].v_group_thr = atof(args.c_str());
//                      return 0;
//     });


//     AddTelemetry(pid, "3_1006_0", "组1蓄电池组单体终止电压", "float", "",
//                  [&]() -> shared_ptr<Metric> { return make_shared<Metric>(check_param_[i].v_bat_thr, 1); },
//                  [&](string args) -> int {
//                       check_param_[i].v_bat_thr = atof(args.c_str());
//                      return 0;
//     });
//     AddTelemetry(pid, "3_1007_0", "组1蓄电池组单体终止温度", "float", "℃",
//                  [&]() -> shared_ptr<Metric> { return make_shared<Metric>(check_param_[i].t_bat_thr, 1); },
//                  [&](string args) -> int {
//                       check_param_[i].t_bat_thr = atof(args.c_str());
//                      return 0;
//     });
//     AddTelemetry(pid, "3_1009_0", "组1核容测试开关", "int", "",
//                  [&]() -> shared_ptr<Metric> { return make_shared<Metric>(1, 1); },
//                  [&](string args) -> int {
//                    int sw = atoi(args.c_str());
//                    if(1 == sw){
//                      CapCheck(1);
//                    }else if(0 == sw){
//                      StopCheck(1);
//                    }
//                   return 0;
//     });
//     AddTelemetry(pid, "3_1010_0", "组1K/D测试开关", "int", "",
//                  [&]() -> shared_ptr<Metric> { return make_shared<Metric>(1, 1); },
//                  [&](string args) -> int {
//                    int sw = atoi(args.c_str());
//                    if(1 == sw){
//                      KdCheck(1);
//                    }else if(0 == sw){
//                      StopCheck(1);
//                    }
//                   return 0;
//     });
//     //1-24节
//     for (int j =1;j <25; j++){
//       auto b_id = fmt::format("{:0>{}}", j, 2);
//       string id = "1_" + to_string(gno +1) + b_id + "1_"+ to_string(j);
//       string name = "第" + to_string(gno +1) + "组第" +  to_string(j)+"节核容终止时电压";
//       AddTelemetry(pid, id, name, "float", "V", [&]() -> shared_ptr<Metric> {
//         return make_shared<Metric>(check_info_[i].bat_info[j-1].v, 1);
//       });
//       SPDLOG_ERROR("-------1 id:{0} name:{1}", id, name);

//       id = "1_" + to_string(gno +1) + b_id + "2_"+ to_string(j);
//       name = "第" + to_string(gno +1) + "组第" +  to_string(j)+"节核容终止时温度";
//       AddTelemetry(pid, id, name, "float", "℃", [&]() -> shared_ptr<Metric> {
//         return make_shared<Metric>(check_info_[i].bat_info[j-1].v, 1);
//       });
//       SPDLOG_ERROR("-------2 id:{0} name:{1}", id, name);

//       id = "2_" + to_string(gno +1) + b_id + "1_"+ to_string(j);
//       name = "第" + to_string(gno +1) + "组第" +  to_string(j)+"节电池电压告警";
//       AddTelemetry(pid, id, name, "float", "", [&]() -> shared_ptr<Metric> {
//         return make_shared<Metric>(check_info_[i].bat_info[j-1].alarm_v, 1);
//       });
//       SPDLOG_ERROR("-------3 id:{0} name:{1}", id, name);

//       id = "2_" + to_string(gno +1) + b_id + "2_"+ to_string(j);
//       name = "第" + to_string(gno +1) + "组第" +  to_string(j)+"节电池内阻告警";
//       AddTelemetry(pid, id, name, "float", "", [&]() -> shared_ptr<Metric> {
//         return make_shared<Metric>(check_info_[i].bat_info[j-1].alarm_r, 1);
//       });
//       SPDLOG_ERROR("-------4 id:{0} name:{1}", id, name);

//       id = "2_" + to_string(gno +1) + b_id + "3_"+ to_string(j);
//       name = "第" + to_string(gno +1) + "组第" +  to_string(j)+"节电池温度告警";
//       AddTelemetry(pid, id, name, "float", "", [&]() -> shared_ptr<Metric> {
//         return make_shared<Metric>(check_info_[i].bat_info[j-1].alarm_t, 1);
//       });
//       SPDLOG_ERROR("-------5 id:{0} name:{1}", id, name);

//       id = "2_" + to_string(gno +1) + b_id + "4_"+ to_string(j);
//       name = "第" + to_string(gno +1) + "组第" +  to_string(j)+"节电池容量告警";
//       AddTelemetry(pid, id, name, "float", "", [&]() -> shared_ptr<Metric> {
//         return make_shared<Metric>(check_info_[i].bat_info[j-1].alarm_volume, 1);
//       });
//       SPDLOG_ERROR("-------6 id:{0} name:{1}", id, name);
//     }
//   }
// }



void CapacityCheck::InitTelemetry() {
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
      return make_shared<Metric>(check_info_[0].check_status, 1);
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
      return make_shared<Metric>(check_info_[0].v_d1, 1);
    });
    AddTelemetry(pid, "1_1004_0", "组1D1导通测试电流", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].i_d1, 1);
    });
    AddTelemetry(pid, "1_1005_0", "组1装置内部温度", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[0].temp_inner, 1);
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
      return make_shared<Metric>(check_info_[0].volume_dis, 1);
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
                     CapCheck(1, ip);
                   }else if(0 == sw){
                     StopCheck(1);
                   }
                  return 0;
    });
    AddTelemetry(pid, "3_1010_0", "组1K/D测试开关", "int", "",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(1, 1); },
                 [&](string args) -> int {
                   int sw = atoi(args.c_str());
                   if(1 == sw){
                     KdCheck(1);
                   }else if(0 == sw){
                     StopCheck(1);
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
      return make_shared<Metric>(check_info_[1].volume_dis, 1);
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
                     StopCheck(1);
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
                     StopCheck(1);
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
      m = tele.second->GetterMetric(0);
    } else {
      m = tele.second->GetterMetric();
    }
    if (m != nullptr) {
      MetricManager::GetInstance().AddMetric(m);
    }
  }
  return 0;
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
      configGroup.SetCapCheckParam (group_no_, roundf(param.i_discharge * 100)/ 100,roundf(param.vol_discharge * 1000)/100,
        roundf(param.v_group_thr * 100) / 100, roundf(param.v_bat_thr * 100)/ 100,
        roundf(param.t_bat_thr * 100)/ 100, roundf(param.time_discharge *100)/ 100);
      configGroup.FileChange();
      configGroup.Save();
      return 0;
  }else{
      return -1;
  }
}

void CapacityCheck::InitParam(){
    auto& configGroup = Config::ConfigGroup::GetInstance();
    for (int i = 0; i < 2;i++){
      auto [i_d, v_d, v_g, v_b, t_b, tm_dis] = configGroup.GetCapCheckParam(i);
      check_param_[i].i_discharge = roundf(i_d * 100) / 100;
      check_param_[i].vol_discharge = roundf(v_d * 100) / 100;
      check_param_[i].v_group_thr = roundf(v_g * 100) / 100;
      check_param_[i].v_bat_thr = roundf(v_b * 100)/ 100;
      check_param_[i].t_bat_thr = roundf(t_b * 100) / 100;
      check_param_[i].time_discharge = roundf(tm_dis * 100) / 100;
    }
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
    state_set_ = true;
    state_cur_ = states_[CapCheckStates::K1K2];
    state_dest_idx_ = CapCheckStates::CAP_PRE_DISCHARGE;
    group_no_ = gno;
}

void CapacityCheck::CapCheck(int gno, string &ip){
    uint32_t ip_u = Util::UtilString::IpToUint(ip);
    string ip_str = Util::UtilString::IpToStr(ip_u);

    SPDLOG_ERROR("++++++++++++++++ ip_str:{0}  ip_u:{1}  ip:{2}", ip_str, ip_u, ip);
  
    RecordManager::GetInstance().RecordStart(gno, time(NULL), ip_u);
    std::lock_guard<std::mutex> lk(mtx_state_);
    state_set_ = true;
    state_cur_ = states_[CapCheckStates::K1K2];
    state_dest_idx_ = CapCheckStates::IDLE;
    group_no_ = gno;
    SPDLOG_ERROR("+++++++ after CapCheck");

}

void CapacityCheck::StopCheck(int gno){
  if(nullptr != state_cur_){
    state_cur_->Abort();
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


void CapacityCheck::workLoop(){
  CapCheckStates idx_nxt = CapCheckStates::IDLE;
  while ((true)){
    if(nullptr != state_cur_){
      SPDLOG_ERROR(" ++++++ state_cur:{0}  dst:{1}  nxt:{2}  set:{3}", state_cur_->GetState(), state_dest_idx_, idx_nxt, state_set_);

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
        SPDLOG_ERROR(" 11 state_cur:{0}  dst:{1}  nxt:{2}  set:{3}", state_cur_->GetState(), state_dest_idx_, idx_nxt, state_set_);
      }
    }else{
        std::this_thread::sleep_for(1000ms);
    }
  }
}

// void CapacityCheck::workLoop(){
//   CapCheckStates idx_nxt  = CapCheckStates::IDLE;
//   while ((true)){
//     if(nullptr != state_cur_){
//       SPDLOG_ERROR("state ids :{0}", state_cur_->GetState());
//       if(true == state_set_){
//         state_set_ = false;
//         idx_nxt = state_cur_->Do();
//       }else{
//           idx_nxt = state_cur_->Do();
//           if(state_dest_idx_ == idx_nxt){   //KD测试结束,跳转idle
//             idx_nxt = CapCheckStates::IDLE;
//           }
//           state_cur_ = states_[idx_nxt];
//           SPDLOG_ERROR("after  cur state idx :{0}  state:{1}",idx_nxt, state_cur_->GetState());
//       }
//       SPDLOG_ERROR("state next ids :{0} dst:{1}  set:{2}", idx_nxt, state_dest_idx_, state_set_);
//     }else{
//       std::this_thread::sleep_for(1000ms);
//       continue;
//     }
//   }
// }

// struct CapCheckInfo{
//   int group;
//   float r_k1;
//   float i_k1;
//   float v_d1;
//   float i_d1;
//   std::string k1_status;
//   std::string k2_k3_status;
//   std::string status_str;
//   CapCheckStates check_status;
//   std::string alarm_k1;
//   std::string alarm_d1;
//   float volume;
//   float volume_dis;
//   float v_group;         //get时获取最新值即可
//   float i_group;         //AI被动更新,查询时候
//   float v_bus;              //
//   float v_bat_min;      //get时获取最新值即可
//   float t_bat_max;      //get时获取最新值即可
//   int64_t time_start;
//   int64_t time_stop;
//   float temp_inner; //
//   float i_load;         //group 的i电流
//   CapCheckFailed check_failed;
//   std::string check_failed_str;  //异常终止原因
// };


CapCheckInfo& CapacityCheck::GetCheckInfo(int gno){
  if(0 == gno || 1 ==gno){
    // cap_check_info.temp_inner = GetTempMax();
    DcManager& dc_mgr = DcManager::GetInstance();
    GroupManager& grp_mgr = GroupManager::GetInstance();
    auto group = grp_mgr.GetGroup(gno);
    if (nullptr != group ){
        auto[std_cap, gi, gv, v_min, t_max, v_level, t_level, r_max, t_min] = group->GetDataForCapCheck();
        check_info_[gno].v_group = gv;
        check_info_[gno].i_load = group->GetGroupILoad();
        // check_info_[gno].volume = std_cap;
        check_info_[gno].v_bat_min = v_min;
        check_info_[gno].t_bat_max = t_max;
        check_info_[gno].temp_inner = dc_mgr.GetMaxTemp();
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