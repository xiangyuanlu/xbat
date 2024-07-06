#include "Capacity/CapacityCheck.h"
#include "Capacity/DcManager.h"
#include "fmt/format.h"

using namespace std;

namespace Xbat {
namespace Capacity {


static const string PARAM_GROUP_ID = "1_0_1";
static const string PARAM_GROUP_NAME = "1_0_1";


// enum CapCheckStates {IDLE, STOP, PRE_CHECK, K1K2, D1, FULL_CHARGE, DISCHARGE, CHARGE, CAP_PRE_CHECK, CAP_DISCHARGE, CHARGE_WAIT, CAP_CHARGE };
// unordered_map<CapCheckStates, shared_ptr<StateBiz>,EnumClassHash > states_;

CapacityCheck::CapacityCheck(){
  auto idle = std::make_shared<StateIdle>();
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
  InitTelemetry();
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

void CapacityCheck::InitTelemetry() {
  string pid_g3000 = "0_" + to_string(XBAT_MAX_GROUP_NUM+1);
  for(int i=0; i<1; i++){
    int gno = i;
    string pid = "0_" + to_string( XBAT_MAX_GROUP_NUM+2 + gno);
    //name begin from group-1, but id begin from 18
    auto telem = std::make_shared<Telemetry>("project_root", pid, "Bat-Capacity" + to_string(gno + 1),
            [&]() -> shared_ptr<Metric> {
                return make_shared<Metric>(1);
    });

    telem->SetBordType("2.4.9.1.1.3.17");
    mpTelemetry_[pid] = telem;
    MetricManager::GetInstance().AddTelemetry(telem);

    AddTelemetry(pid, "2_1001_0", "组1系统工作状态", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[i].check_status, 1);
    });

    AddTelemetry(pid, "2_1002_0", "组1K1开关状态", "int", "", [&]() -> shared_ptr<Metric> {
      int s = (check_info_[i].k1_status == "闭合") ? 1:0;
      return make_shared<Metric>(s, 1);
    });

    AddTelemetry(pid, "2_1003_0", "组1K1,K3开关状态", "int", "", [&]() -> shared_ptr<Metric> {
      int s = (check_info_[i].k2_k3_status == "闭合") ? 1:0;
      return make_shared<Metric>(s, 1);
    });

    AddTelemetry(pid, "1_1001_0", "组1K1触点电阻", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[i].r_k1, 1);
    });
    AddTelemetry(pid, "1_1002_0", "组1K1触点测试电流", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[i].i_k1, 1);
    });
    AddTelemetry(pid, "1_1003_0", "组1D1导通压降", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[i].v_d1, 1);
    });
    AddTelemetry(pid, "1_1004_0", "组1D1导通测试电流", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[i].i_d1, 1);
    });
    AddTelemetry(pid, "1_1005_0", "组1装置内部温度", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[i].temp_inner, 1);
    });
    AddTelemetry(pid, "2_1001_0", "组1操作指令返回结果", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[i].rc_act, 1);
    });
    AddTelemetry(pid_g3000, "2_5_0", "核容装置序列号", "string", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(sn, 1);
    });
    AddTelemetry(pid_g3000, "2_1006_0", "核容装置验签返回值", "string", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(sn, 1);
    });
    AddTelemetry(pid_g3000, "2_7_0", "核容装置UkeyID", "string", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(sn, 1);
    });
    AddTelemetry(pid, "3_8_0", "组1放电电流设置", "string", "",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(sign, 1); },
                 [&](string args) -> int {
                     sign = args;
                     return 0;
    });
    AddTelemetry(pid, "2_1008_0", "组1接触器K1告警", "string", "", [&]() -> shared_ptr<Metric> {
      int s = (check_info_[i].alarm_k1 == "正常") ? 0:1;
      return make_shared<Metric>(s, 1);
    });
    AddTelemetry(pid, "2_1009_0", "组1核容装置通讯告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[i].alarm_comm, 1);
    });
    AddTelemetry(pid, "2_10010_0", "组1核容装置过温告警", "string", "", [&]() -> shared_ptr<Metric> {
      int alarm = check_info_[i].temp_inner > 85 ? 1:0;
      return make_shared<Metric>(alarm, 1);
    });
    AddTelemetry(pid, "2_10011_0", "组1二极管D1告警", "int", "", [&]() -> shared_ptr<Metric> {
      int s = (check_info_[i].alarm_d1 == "正常") ? 0:1;
      return make_shared<Metric>(s, 1);
    });
    AddTelemetry(pid, "2_10012_0", "组1第1个干节点告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(0, 1);
    });
    AddTelemetry(pid, "2_10013_0", "组1第2个干节点告警", "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(0, 1);
    });
    AddTelemetry(pid, "2_10014_0", "组1核容装置总告警", "int", "", [&]() -> shared_ptr<Metric> {
      int s = (check_info_[i].check_failed == CapCheckFailed::NO_FAILED) ? 0:1;
      return make_shared<Metric>(s, 1);
    });
    AddTelemetry(pid, "2_10015_0", "组1核容装终止原因", "int", "", [&]() -> shared_ptr<Metric> {
      int s = check_info_[i].check_failed;
      return make_shared<Metric>(s, 1);
    });
    AddTelemetry(pid, "1_1006_0", "组1核容装终止时已放电容量", "float", "Ah", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[i].volume_dis, 1);
    });

    AddTelemetry(pid, "1_1007_0", "组1核容装终止时已放电时间", "float", "h", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(float(check_info_[i].tm_dis), 1);
    });
    AddTelemetry(pid, "1_1008_0", "组1核容装终止组电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[i].v_group, 1);
    });
    AddTelemetry(pid, "1_1009_0", "组1核容装终止时蓄电池组端电压", "float", "V", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[i].v_bus, 1);
    });
    AddTelemetry(pid, "1_10010_0", "组1核容装终止时核容电流", "float", "A", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(check_info_[i].i_group, 1);
    });
    AddTelemetry(pid, "2_1016_0", "组1核容装电池组电压告警", "float", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(0, 1);
    });

    AddTelemetry(pid, "3_1001_0", "组1放电电流设置", "float", "A ",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(check_param_[i].i_discharge, 1); },
                 [&](string args) -> int {
                     check_param_[i].i_discharge = atof(args.c_str());
                     return 0;
    });
    AddTelemetry(pid, "3_1002_0", "组1放电时长设置", "float", "h",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(check_param_[i].time_discharge, 1); },
                 [&](string args) -> int {
                     check_param_[i].time_discharge = atof(args.c_str());
                     return 0;
    });
    AddTelemetry(pid, "3_1003_0", "组1放电容量设置", "float", "h",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(check_param_[i].vol_discharge, 1); },
                 [&](string args) -> int {
                     check_param_[i].vol_discharge = atof(args.c_str());
                     return 0;
    });
    AddTelemetry(pid, "3_1004_0", "组1蓄电池放电终止个数", "int", "",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(1, 1); },
                 [&](string args) -> int {
                     int n  = atoi(args.c_str());
                     return 0;
    });

    AddTelemetry(pid, "3_1005_0", "组1蓄电池组放电终止电压", "float", "",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(check_param_[i].v_group_thr, 1); },
                 [&](string args) -> int {
                      check_param_[i].v_group_thr = atof(args.c_str());
                     return 0;
    });


    AddTelemetry(pid, "3_1006_0", "组1蓄电池组单体终止电压", "float", "",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(check_param_[i].v_bat_thr, 1); },
                 [&](string args) -> int {
                      check_param_[i].v_bat_thr = atof(args.c_str());
                     return 0;
    });
    AddTelemetry(pid, "3_1007_0", "组1蓄电池组单体终止温度", "float", "℃",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(check_param_[i].t_bat_thr, 1); },
                 [&](string args) -> int {
                      check_param_[i].t_bat_thr = atof(args.c_str());
                     return 0;
    });
    //1-24节
    for (int j =1;j <25; j++){
      auto b_id = fmt::format("{:0>{}}", j, 2);
      string id = "1_" + to_string(gno +1) + b_id + "1_"+ to_string(j);
      string name = "第" + to_string(gno +1) + "组第" +  to_string(j)+"节核容终止时电压";
      AddTelemetry(pid, id, name, "float", "V", [&]() -> shared_ptr<Metric> {
        return make_shared<Metric>(check_info_[i].bat_info[j-1].v, 1);
      });
      SPDLOG_ERROR("-------1 id:{0} name:{1}", id, name);

      id = "1_" + to_string(gno +1) + b_id + "2_"+ to_string(j);
      name = "第" + to_string(gno +1) + "组第" +  to_string(j)+"节核容终止时温度";
      AddTelemetry(pid, id, name, "float", "℃", [&]() -> shared_ptr<Metric> {
        return make_shared<Metric>(check_info_[i].bat_info[j-1].v, 1);
      });
      SPDLOG_ERROR("-------2 id:{0} name:{1}", id, name);

      id = "2_" + to_string(gno +1) + b_id + "1_"+ to_string(j);
      name = "第" + to_string(gno +1) + "组第" +  to_string(j)+"节电池电压告警";
      AddTelemetry(pid, id, name, "float", "", [&]() -> shared_ptr<Metric> {
        return make_shared<Metric>(check_info_[i].bat_info[j-1].alarm_v, 1);
      });
      SPDLOG_ERROR("-------3 id:{0} name:{1}", id, name);

      id = "2_" + to_string(gno +1) + b_id + "2_"+ to_string(j);
      name = "第" + to_string(gno +1) + "组第" +  to_string(j)+"节电池内阻告警";
      AddTelemetry(pid, id, name, "float", "", [&]() -> shared_ptr<Metric> {
        return make_shared<Metric>(check_info_[i].bat_info[j-1].alarm_r, 1);
      });
      SPDLOG_ERROR("-------4 id:{0} name:{1}", id, name);

      id = "2_" + to_string(gno +1) + b_id + "3_"+ to_string(j);
      name = "第" + to_string(gno +1) + "组第" +  to_string(j)+"节电池温度告警";
      AddTelemetry(pid, id, name, "float", "", [&]() -> shared_ptr<Metric> {
        return make_shared<Metric>(check_info_[i].bat_info[j-1].alarm_t, 1);
      });
      SPDLOG_ERROR("-------5 id:{0} name:{1}", id, name);

      id = "2_" + to_string(gno +1) + b_id + "4_"+ to_string(j);
      name = "第" + to_string(gno +1) + "组第" +  to_string(j)+"节电池容量告警";
      AddTelemetry(pid, id, name, "float", "", [&]() -> shared_ptr<Metric> {
        return make_shared<Metric>(check_info_[i].bat_info[j-1].alarm_volume, 1);
      });
      SPDLOG_ERROR("-------6 id:{0} name:{1}", id, name);
    }
    // AddTelemetry(pid, PARAM_GROUP_ID, PARAM_GROUP_NAME, "int", "",
    //              [&]() -> shared_ptr<Metric> { return make_shared<Metric>(groupThreshold_.max_vol, 1); },
    //              [&](string args) -> int {
    //               return 0;
    // });
  }

  // pid = "0_" + to_string(groupIndex_ + 1);
  // AddTelemetry(pid, "1_0_1", "内阻模块数量", "int", "",
  //              [&]() -> shared_ptr<Metric> { return make_shared<Metric>((int)batterys_.size(), 1); });
  // AddTelemetry(pid, "1_0_2", "组电压", "float", "V", [&]() -> shared_ptr<Metric> {
  //   if (groupVValue_ > ERROR_DATA_VALUE + 1) {
  //     return make_shared<Metric>(groupVValue_, 1);
  //   }
  //   return make_shared<Metric>(groupVValue_, 30);
  // });
  // AddTelemetry(pid, "1_0_3", "组电流", "float", "A", [&]() -> shared_ptr<Metric> {
  //   if (groupIValue_ > ERROR_DATA_VALUE + 1) {
  //     return make_shared<Metric>(groupIValue_, 1);
  //   }
  //   return make_shared<Metric>(groupIValue_, 30);
  // });
  // AddTelemetry(pid, "1_0_4", "剩余容量", "float", "%",
  //              [&]() -> shared_ptr<Metric> { return make_shared<Metric>(remainVolume_, 1); });
  // AddTelemetry(pid, "1_0_5", "剩余时间", "int", "min",
  //              [&]() -> shared_ptr<Metric> { return make_shared<Metric>(remainTime_, 1); });
  // AddTelemetry(pid, "2_0_1", "充电电流过高", "int", "",
  //              [&]() -> shared_ptr<Metric> { return make_shared<Metric>(alarmStatus_[0], 1); });
  // AddTelemetry(pid, "2_0_2", "放电电流过高", "int", "",
  //              [&]() -> shared_ptr<Metric> { return make_shared<Metric>(alarmStatus_[1], 1); });
  // AddTelemetry(pid, "2_0_3", "电压不均", "int", "",
  //              [&]() -> shared_ptr<Metric> { return make_shared<Metric>(alarmStatus_[2], 1); });
  // AddTelemetry(pid, "2_0_4", "内阻不均", "int", "",
  //              [&]() -> shared_ptr<Metric> { return make_shared<Metric>(alarmStatus_[3], 1); });
  // AddTelemetry(pid, "2_0_5", "组电压过高", "int", "",
  //              [&]() -> shared_ptr<Metric> { return make_shared<Metric>(alarmStatus_[4], 1); });
  // AddTelemetry(pid, "2_0_6", "组电压过低", "int", "",
  //              [&]() -> shared_ptr<Metric> { return make_shared<Metric>(alarmStatus_[5], 1); });

  // auto SaveThresholdConfig = [&] () {
  //     auto& configGroup = Config::ConfigGroup::GetInstance();
  //     configGroup.SetGroupThreshold(groupIndex_, groupThreshold_);
  //     configGroup.FileChange();
  //     configGroup.Save();
  // };
  //   AddTelemetry(pid, "3_0_1", "组电压上限", "float", "v",
  //                [&]() -> shared_ptr<Metric> { return make_shared<Metric>(groupThreshold_.max_vol, 1); },
  //                [&](string args) -> int {
  //                    Config::GroupThreshold threshold = groupThreshold_;
  //                    threshold.max_vol = atof(args.c_str());
  //                    if (threshold.CheckGroupThreshold()) {
  //                        groupThreshold_ = threshold;
  //                        SaveThresholdConfig();
  //                        return 0;
  //                    } else {
  //                        return -1;
  //                    }
  //   });
  //   AddTelemetry(pid, "3_0_2", "组电压下限", "float", "v",
  //                [&]() -> shared_ptr<Metric> { return make_shared<Metric>(groupThreshold_.min_vol, 1); },
  //                [&](string args) -> int {
  //                    Config::GroupThreshold threshold = groupThreshold_;
  //                    threshold.min_vol = atof(args.c_str());
  //                    if (threshold.CheckGroupThreshold()) {
  //                        groupThreshold_ = threshold;
  //                        SaveThresholdConfig();
  //                        return 0;
  //                    } else {
  //                        return -1;
  //                    }
  //   });
  //   AddTelemetry(pid, "3_0_3", "浮充电压上限", "float", "v",
  //                [&]() -> shared_ptr<Metric> { return make_shared<Metric>(groupThreshold_.max_fc_vol, 1); },
  //                [&](string args) -> int {
  //                    Config::GroupThreshold threshold = groupThreshold_;
  //                    threshold.max_fc_vol = atof(args.c_str());
  //                    if (threshold.CheckGroupThreshold()) {
  //                        groupThreshold_ = threshold;
  //                        SaveThresholdConfig();
  //                        return 0;
  //                    } else {
  //                        return -1;
//                    }
  //   });
  //   AddTelemetry(pid, "3_0_4", "浮充电压下限", "float", "v",
  //                [&]() -> shared_ptr<Metric> { return make_shared<Metric>(groupThreshold_.min_fc_vol, 1); },
  //                [&](string args) -> int {
  //                    Config::GroupThreshold threshold = groupThreshold_;
  //                    threshold.min_fc_vol = atof(args.c_str());
  //                    if (threshold.CheckGroupThreshold()) {
  //                        groupThreshold_ = threshold;
  //                        SaveThresholdConfig();
  //                        return 0;
  //                    } else {
  //                        return -1;
  //                    }
  //   });
  //   AddTelemetry(pid, "3_0_5", "充电电压上限", "float", "v",
  //                [&]() -> shared_ptr<Metric> { return make_shared<Metric>(groupThreshold_.max_c_vol, 1); },
  //                [&](string args) -> int {
  //                    Config::GroupThreshold threshold = groupThreshold_;
  //                    threshold.max_c_vol = atof(args.c_str());
  //                    if (threshold.CheckGroupThreshold()) {
  //                        groupThreshold_ = threshold;
  //                        SaveThresholdConfig();
  //                        return 0;
  //                    } else {
  //                        return -1;
  //                    }
  //   });
  //   AddTelemetry(pid, "3_0_6", "放电电压下限", "float", "v",
  //                [&]() -> shared_ptr<Metric> { return make_shared<Metric>(groupThreshold_.min_dc_vol, 1); },
  //                [&](string args) -> int {
  //                    Config::GroupThreshold threshold = groupThreshold_;
  //                    threshold.min_dc_vol = atof(args.c_str());
  //                    if (threshold.CheckGroupThreshold()) {
  //                        groupThreshold_ = threshold;
  //                        SaveThresholdConfig();
  //                        return 0;
  //                    } else {
  //                        return -1;
  //                    }
  //   });
  //   AddTelemetry(pid, "3_0_7", "电压均衡度门限", "float", "v",
  //                [&]() -> shared_ptr<Metric> { return make_shared<Metric>(groupThreshold_.max_equ_vol, 1); },
  //                [&](string args) -> int {
  //                    Config::GroupThreshold threshold = groupThreshold_;
  //                    threshold.max_equ_vol = atof(args.c_str());
  //                    if (threshold.CheckGroupThreshold()) {
  //                        groupThreshold_ = threshold;
  //                        SaveThresholdConfig();
  //                        return 0;
  //                    } else {
  //                        return -1;
  //                    }
  //   });
  //   AddTelemetry(pid, "3_0_8", "温度上限", "float", "℃",
  //                [&]() -> shared_ptr<Metric> { return make_shared<Metric>(groupThreshold_.max_temp, 1); },
  //                [&](string args) -> int {
  //                    Config::GroupThreshold threshold = groupThreshold_;
  //                    threshold.max_temp = atof(args.c_str());
  //                    if (threshold.CheckGroupThreshold()) {
  //                        groupThreshold_ = threshold;
  //                        SaveThresholdConfig();
  //                        return 0;
  //                    } else {
  //                        return -1;
  //                    }
  //   });
  //   AddTelemetry(pid, "3_0_9", "温度下限", "float", "℃",
  //                [&]() -> shared_ptr<Metric> { return make_shared<Metric>(groupThreshold_.min_temp, 1); },
  //                [&](string args) -> int {
  //                    Config::GroupThreshold threshold = groupThreshold_;
  //                    threshold.min_temp = atof(args.c_str());
  //                    if (threshold.CheckGroupThreshold()) {
  //                        groupThreshold_ = threshold;
  //                        SaveThresholdConfig();
  //                        return 0;
  //                    } else {
  //                        return -1;
  //                    }
  //   });
  //   AddTelemetry(pid, "3_0_10", "充电电流上限", "float", "A",
  //                [&]() -> shared_ptr<Metric> { return make_shared<Metric>(groupThreshold_.max_c_cur, 1); },
  //                [&](string args) -> int {
  //                    Config::GroupThreshold threshold = groupThreshold_;
  //                    threshold.max_c_cur = atof(args.c_str());
  //                    if (threshold.CheckGroupThreshold()) {
  //                        groupThreshold_ = threshold;
  //                        SaveThresholdConfig();
  //                        return 0;
  //                    } else {
  //                        return -1;
  //                    }
  //   });
  //   AddTelemetry(pid, "3_0_11", "放电电流上限", "float", "A",
  //                [&]() -> shared_ptr<Metric> { return make_shared<Metric>(groupThreshold_.max_dc_cur, 1); },
  //                [&](string args) -> int {
  //                    Config::GroupThreshold threshold = groupThreshold_;
  //                    threshold.max_dc_cur = atof(args.c_str());
  //                    if (threshold.CheckGroupThreshold()) {
  //                        groupThreshold_ = threshold;
  //                        SaveThresholdConfig();
  //                        return 0;
  //                    } else {
  //                        return -1;
  //                    }
  //   });
  //   AddTelemetry(pid, "3_0_12", "电阻变化率上限", "float", "%",
  //                [&]() -> shared_ptr<Metric> { return make_shared<Metric>(groupThreshold_.max_rc_ir, 1); },
  //                [&](string args) -> int {
  //                    Config::GroupThreshold threshold = groupThreshold_;
  //                    threshold.max_rc_ir = atof(args.c_str());
  //                    if (threshold.CheckGroupThreshold()) {
  //                        groupThreshold_ = threshold;
  //                        SaveThresholdConfig();
  //                        return 0;
  //                    } else {
  //                        return -1;
  //                    }
  //   });
  //   AddTelemetry(pid, "3_0_13", "内阻均衡度上限", "float", "mΩ",
  //                [&]() -> shared_ptr<Metric> { return make_shared<Metric>(groupThreshold_.max_equ_ir, 1); },
  //                [&](string args) -> int {
  //                    Config::GroupThreshold threshold = groupThreshold_;
  //                    threshold.max_equ_ir = atof(args.c_str());
  //                    if (threshold.CheckGroupThreshold()) {
  //                        groupThreshold_ = threshold;
  //                        SaveThresholdConfig();
  //                        return 0;
  //                    } else {
  //                        return -1;
  //                    }
  //   });
  //   AddTelemetry(pid, "3_0_14", "温度变化率上限", "float", "℃/S",
  //                [&]() -> shared_ptr<Metric> { return make_shared<Metric>(groupThreshold_.max_t_change, 1); },
  //                [&](string args) -> int {
  //                    Config::GroupThreshold threshold = groupThreshold_;
  //                    threshold.max_t_change = atof(args.c_str());
  //                    if (threshold.CheckGroupThreshold()) {
  //                        groupThreshold_ = threshold;
  //                        SaveThresholdConfig();
  //                        return 0;
  //                    } else {
  //                        return -1;
  //                    }
  //   });
  // AddTelemetry(
  //     pid, "3_0_15", "手动测试内阻", "int", "", [&]() -> shared_ptr<Metric> { return make_shared<Metric>(0, 1); },
  //     [&](string args) -> int {
  //       string errMsg = "";
  //       int rc = MeasureAllR(1, errMsg);
  //       if (rc != 0) {
  //         SPDLOG_ERROR("MeasureAllR error {0}", errMsg.c_str());
  //       }
  //       return rc;
  //     });
}

// void CapacityCheck::InitTelemetry() {
//     string pid = "0_" + to_string(XBAT_MAX_GROUP_NUM+2);
//     auto telem = std::make_shared<Telemetry>("project_root", pid, "XBM-CAP-CHECK",
//                                              [&]() -> shared_ptr<Metric> {
//                                                  return make_shared<Metric>(1);
//                                              });
//     telem->SetBordType("2.4.9.1.1.3.9");
//     mpTelemetry_[pid] = telem;
//     MetricManager::GetInstance().AddTelemetry(telem);

//     AddTelemetry(pid, "1_1_0", "电池容量", "float", "%", [&]() -> shared_ptr<Metric> {
//         float capacity = std::get<0>(GroupManager::GetInstance().GetRemainVolumeAndTime());
//         return make_shared<Metric>(capacity, 1); });
//     AddTelemetry(pid, "1_2_0", "剩余时间", "int", "min", [&]() -> shared_ptr<Metric> {
//         int iTime = std::get<1>(GroupManager::GetInstance().GetRemainVolumeAndTime());
//         return make_shared<Metric>(iTime, 1); });
//     AddTelemetry(pid, "1_3_0", "环境温度1", "float", "℃", [&]() -> shared_ptr<Metric> { return make_shared<Metric>(valueT1_, 1); });
//     AddTelemetry(pid, "1_4_0", "环境温度2", "float", "℃", [&]() -> shared_ptr<Metric> { return make_shared<Metric>(valueT2_, 1); });
//     AddTelemetry(pid, "2_1_0", "电池巡检仪故障", "int", "", [&]() -> shared_ptr<Metric> {
//         int rc = AlarmManager::GetInstance().GetAlarmSize() > 0 ? 1 : 0;
//         return make_shared<Metric>(rc, 1); });
//     AddTelemetry(pid, "2_2_0", "继电器状态", "int", "", [&]() -> shared_ptr<Metric> { return make_shared<Metric>(GetRelayStatus(), 1); });// modbus测点
//     AddTelemetry(pid, "2_3_0", "通讯状态", "int", "", [&]() -> shared_ptr<Metric> {
//         int alarm = AlarmManager::GetInstance().GetAlarmSize(AlarmType::ALARM_BAT_COMMUNICATION_EXCEPTION);
//         alarm = alarm > 0 ? 1 : 0;
//         return make_shared<Metric>(alarm, 1); });//snmp 测点
//     AddTelemetry(pid, "2_4_0", "报警状态", "int", "", [&]() -> shared_ptr<Metric> {
//         int alarm = AlarmManager::GetInstance().GetAlarmSize();
//         alarm = alarm > 0 ? 1 : 0;
//         return make_shared<Metric>(alarm, 1); });//snmp 测点

//     AddTelemetry(pid, "2_5_0", "环境温度1告警状态", "int", "", [&]() -> shared_ptr<Metric> {
//         return make_shared<Metric>(GetTempAlarmStatus(1), 1); });

//     AddTelemetry(pid, "2_6_0", "环境温度2告警状态", "int", "", [&]() -> shared_ptr<Metric> {
//         return make_shared<Metric>(GetTempAlarmStatus(2), 1); });

//     AddTelemetry(pid, "3_1_0", "环境温度上限", "float", "℃", [&]() -> shared_ptr<Metric> { return make_shared<Metric>(tempMax_, 1); },
//             [&](string args) -> int {
//         float fv = atof(args.c_str());
//         if (tempMin_ > -100 && fv < tempMin_) return -1;
//         SetTempThreshold(fv, tempMin_);
//         return 0;
//     });
//     AddTelemetry(pid, "3_2_0", "环境温度下限", "float", "℃", [&]() -> shared_ptr<Metric> { return make_shared<Metric>(tempMin_, 1); },
//             [&](string args) -> int {
//         float fv = atof(args.c_str());
//         if (tempMax_ > -100 && fv > tempMax_) return -1;
//         SetTempThreshold(tempMax_, fv);
//         return 0;
//     });
// }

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

int CapacityCheck::SetParam(const CheckParam& param){
  if(0 == param.group){
      group_no_ = 0;
      memcpy(&(check_param_[0]),&param,sizeof(CheckParam));
      return 0;
  }else if(1 == param.group){
      group_no_ = 1;
      memcpy(&(check_param_[1]),&param,sizeof(CheckParam));
      return 0;
  }else{
      return -1;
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

void CapacityCheck::CapCheck(int gno){
    std::lock_guard<std::mutex> lk(mtx_state_);
    state_set_ = true;
    state_cur_ = states_[CapCheckStates::K1K2];
    state_dest_idx_ = CapCheckStates::IDLE;
    group_no_ = gno;
}


void CapacityCheck::StopCheck(int gno){
  if(nullptr != state_cur_){
    state_cur_->Abort();
  }
}

void CapacityCheck::workLoop(){
  while ((true)){
    if(nullptr != state_cur_){
      auto idx_nxt = state_cur_->Do();
      {
        std::lock_guard<std::mutex> lk(mtx_state_);
        if(false == state_set_){  //依据状态机自动跳转状态
          if(state_dest_idx_ == idx_nxt){   //KD测试结束,跳转idle
            idx_nxt = CapCheckStates::IDLE;
          }
          state_cur_ = states_[idx_nxt];
        }else{                    //用户web页面触发状态更新
          state_set_ = false;
        }
      }
    }else{
        std::this_thread::sleep_for(1000ms);
    }
  }
}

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
        auto[std_cap, gi, gv, v_min, t_max, v_level, t_level, r_max] = group->GetDataForCapCheck();
        check_info_[gno].v_group = gv;
        check_info_[gno].i_load = group->GetGroupILoad();
        check_info_[gno].volume = std_cap;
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