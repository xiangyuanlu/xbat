#include <CheckCapacity.h>
#include <spdlog/spdlog.h>

#include <iostream>
#include <thread>

using namespace Xbat::Config;
namespace Xbat {

CheckCapacity::CheckCapacity() {

}

CheckCapacity::~CheckCapacity() {}

CheckCapacity &CheckCapacity::GetInstance() {
  static CheckCapacity mng;
  return mng;
}

// json CheckCapacity::GetCheckParamJson(const int gno) {
//   json js;
//   js["group"] = gno;
//   // js["i_discharge"] = groupParam_.r_cycle;
//   // js["vol_discharge"] = groupParam_.r_time;
//   // js["v_group_thr"] = ;
//   // js["bat_v_thr"] = groupParam_.r_next_time;
//   // js["bat_t_thr"] = groupParam_.r_next_time;
//   // js["time_discharge"] = groupParam_.r_next_time;

//   return js;
// }

// json Group::GetData() {
//   json js;
//   json nl;
//   js["group"] = groupIndex_;
//   js["count"] = batterys_.size();

//   if (iSensors_.empty()) {
//     js["i_group"] = nl;
//   } else {
//     if (groupIValue_ > ERROR_DATA_VALUE + 1) {
//       js["i_group"] = UtilString::FloatToString(groupIValue_, 1);
//     } else {
//       js["i_group"] = "NA";
//     }
//   }

//   if (groupVValue_ > ERROR_DATA_VALUE + 1) {
//     js["v_group"] = UtilString::FloatToString(groupVValue_, 3);
//   } else {
//     js["v_group"] = nl;
//   }
//   js["charge_status"] = chargeStatus_;
//   if (soc_ != nullptr) {
//     js["remain_volume"] = remainVolume_;
//     if (remainTime_ >= 0) {
//       js["remain_discharge_time"] = remainTime_;
//         if (groupIValue_ > ERROR_DATA_VALUE+1) {
//             js["i_group"] = UtilString::FloatToString(groupIValue_, 1);
//         } else {
//             js["i_group"] = "NA";
//         }
//     }

//     if (groupVValue_ > ERROR_DATA_VALUE+1) {
//         js["v_group"] = UtilString::FloatToString(groupVValue_, 3);
//     } else {
//         js["v_group"] = nl;
//     }
//     js["charge_status"] = chargeStatus_;
//     if (soc_ != nullptr) {
//         if (remainVolume_ >= 0) {
//             js["remain_volume"] = remainVolume_;
//         } else {
//             js["remain_volume"] = "NA";
//         }

//         if (remainTime_ >= 0) {
//             js["remain_discharge_time"] = remainTime_;
//         } else {
//             js["remain_discharge_time"] = "NA";
//         }
//     } else {
//       js["remain_discharge_time"] = "--";
//     }
//   } else {
//     js["remain_volume"] = "--";
//     js["remain_discharge_time"] = "--";
//   }
//   return js;
// }

// json CheckCapacity::GetDetailJson(int gno){

//   json js;
//   json jsData;
//   json jsCapDev;
//   json jsGroupInfo;


//   GroupManager& grp_mgr = GroupManager::GetInstance();
//   Transfer::DCDCManager &dcdc_mgr = Transfer::DCDCManager::GetInstance();

//   jsGroupInfo["group"] = gno;
//   jsGroupInfo["start_time"] = "d";
//   jsGroupInfo["stop_time"] = "d";
//   auto group = grp_mgr.GetGroup(gno);
//   if (group) {
//     auto js = group->GetData();
//   //获取组相关数据（内阻模块数量，组电流，组电压，充放电状态，剩余容量，剩余时间）
//   // tuple<int, float, float, int, int, int> GetGroupData();
//     jsGroupInfo["volume_total"] = "d";
//     jsGroupInfo["volume_dis"] = "d";
//     jsGroupInfo["v_group"] = "d";
//     jsGroupInfo["i_group"] = "d";
//     jsGroupInfo["v_bat_min"] = "d";
//     jsGroupInfo["t_bat_max"] = "d";
//     jsGroupInfo["v_generatrix"] = "d";
//     jsGroupInfo["soh"] = "d";
//   }

//   jsCapDev["status"] = "在线浮充";
//   jsCapDev["temperature"] = 1;
//   jsCapDev["k1_status"] = "断开";
//   jsCapDev["r_k1"] = "1";
//   jsCapDev["i_k1"] = "1";
//   jsCapDev["alarm_k1"] = "1";
//   jsCapDev["v_d1"] = "1";
//   jsCapDev["i_d1"] = "1";
//   jsCapDev["alarm_d1"] = "1";


//   jsData["group_info"] = jsGroupInfo;
//   jsData["cap_check_device"] = jsCapDev;
//   js["data"] = jsData;
//   return js;
// }

int CheckCapacity::DevCheck(){
  auto &dcdc_mgr = Transfer::DCDCManager::GetInstance();
  auto ret_dect = dcdc_mgr.CanDetect();
  return ret_dect;
}


int CheckCapacity::SetParam(const CheckParam& param){
  if(0 == param.group){
    memcpy(&(check_param[0]),&param,sizeof(CheckParam));
    return 0;
  }else if(1 == param.group){
    memcpy(&(check_param[1]),&param,sizeof(CheckParam));
    return 0;
  }else{
    return -1;
  }
}

CheckParam CheckCapacity::GetParam(int gno){
  if(0 == gno){
    return check_param[0];
  }else if(1 == gno){
    return check_param[1];
  }else{
    CheckParam pm;
    return pm;
  }
}

Transfer::CapCheckStatus CheckCapacity::GetCheckStatus(int gno){
  if(0 == gno){
    return check_status[0];
  }else if(1 == gno){
    return check_status[1];
  }else{
    Transfer::CapCheckStatus pm;
    return pm;
  }
}

bool CheckCapacity::PreCheck(int gno){
  return Transfer::DCDCManager::GetInstance().FirstCheck(gno);
}

//measure k1更新k1, d1更新d1
//check fun, used in different thread
void CheckCapacity::KdCheck(){
  //i检查xbus通信是否正常,todo
  auto &dcdc_mgr = Transfer::DCDCManager::GetInstance();
  int gno = dcdc_mgr.GetGroupNo();
  check_status[gno] = CAP_PRE_CHECK;

  time_start = std::time(nullptr);
  dcdc_mgr.SetGroupNo(gno);
  dcdc_mgr.MeasureK1K2(gno);
  dcdc_mgr.MeasureD1(gno);
  dcdc_mgr.DischargeFront(gno);
}

void CheckCapacity::CapCheck(){

  auto &dcdc_mgr = Transfer::DCDCManager::GetInstance();
  int gno = dcdc_mgr.GetGroupNo();
  check_status[gno] = CAP_DISCHARGE;

  time_start = std::time(nullptr);
  dcdc_mgr.SetGroupNo(gno);
  dcdc_mgr.MeasureK1K2(gno);
  dcdc_mgr.MeasureD1(gno);
  dcdc_mgr.DischargeFront(gno);
  dcdc_mgr.DischargeFormal(gno);  //正式放电
}

void CheckCapacity::CheckStop(){

}

// thread detThread(&DCDCManager::StartDetect, this);
// detThread.detach();
int CheckCapacity::StartKdCheck(int gno){
  Transfer::DCDCManager::GetInstance().SetGroupNo(gno);
  thread td(&CheckCapacity::KdCheck, this);
  td.detach();
  return 0;
}

PreCheckStatus CheckCapacity::GetKdChectInfo(int gno){
  return PreCheckStatus::PRE_SUCCESS;
}

int CheckCapacity::StartCheck(int gno){
  Transfer::DCDCManager::GetInstance().SetGroupNo(gno);
  thread td(&CheckCapacity::CapCheck, this);
  td.detach();
  return 0;
}

int CheckCapacity::StopCheck(int gno){
  auto &dcdc_mgr = Transfer::DCDCManager::GetInstance();
  dcdc_mgr.MeasureK1K2(gno);

  // dcdc_mgr.CloseChargeDCDC();
  // dcdc_mgr.CloseDischargeDCDC();
  // dcdc_mgr.MeasureD1(gno);

  return 0;
}

  //获取组相关数据（内阻模块数量，组电流，组电压，充放电状态，剩余容量，剩余时间）
  // tuple<int, float, float, int, int, int> GetGroupData();
    // auto& configGroup = ConfigGroup::GetInstance();
    // configGroup.AddGroup(groupId);
    // configGroup.SetGroupInfo(groupId, info);

Transfer::CapCheckInfo CheckCapacity::GetCheckInfo(int gno){
  auto &dcdc_mgr = Transfer::DCDCManager::GetInstance();
  return dcdc_mgr.GetCheckInfo(gno);
  //先更新,再输出.
  // check_info.group = gno;
  // auto &dcdc_mgr = Transfer::DCDCManager::GetInstance();
  // GroupManager& grp_mgr = GroupManager::GetInstance();
  // auto group = grp_mgr.GetGroup(gno);
  // float v_bus = dcdc_mgr.GetVoltageInCharge();
  // check_info.v_bus = v_bus;
  // check_info.temp_inner = dcdc_mgr.GetTempMax();

  // float v_g = FLOAT_MAX;

  // if (nullptr != group ){
  //     auto[std_cap, gi, gv, v_min, t_max, v_level, t_level] = group->GetDataForCapCheck();
  //     check_info.v_group = gv;
  //     v_g = gv;
  //     check_info.i_load = gi;
  //     check_info.volume = std_cap;
  //     check_info.v_bat_min = v_min;
  //     check_info.t_bat_max = t_max;
  // }
  // check_info.i_group = dcdc_mgr.GetCurrentAi();
  // //only for test  // v_g = v_bus;
  // check_info.alarm_k1 = dcdc_mgr.GetAlarmK1(gno);
  // // if(FLOAT_MAX != v_bus && FLOAT_MAX != v_g && fabs(v_bus - v_g) < 0.005f){
  // //   check_info.alarm_k1 = "正常";
  // // }

  // check_info.r_k1 = fabs((v_bus - v_g) / dcdc_mgr.GetCurrentAi());
  // check_info.i_k1 = dcdc_mgr.GetCurrentAi();

  // check_info.v_d1 = v_g - v_bus;
  // check_info.i_d1 = 60 - dcdc_mgr.GetCurrentAi();
  // check_info.alarm_d1 = dcdc_mgr.GetAlarmD1(gno);
  // // if(FLOAT_MAX != v_bus && FLOAT_MAX != v_g && fabs(v_bus - v_g) < 0.9f){
  // //     check_info.alarm_d1 = "正常";
  // // }
  // check_info.time_start = time_start;
  // check_info.time_stop = time_stop;
  // return check_info;
}

void CheckCapacity::RefreshCheckData(){
  GroupManager& grp_mgr = GroupManager::GetInstance();

  auto &dcdc_mgr = Transfer::DCDCManager::GetInstance();
  while(true){
    Transfer::CapCheckStatus status = CheckCapacity::GetCheckStatus(group_no);
    switch(status){
      case Transfer::CapCheckStatus::CAP_DISCHARGE:
      {
        auto group = GroupManager::GetInstance().GetGroup(group_no);
        if(nullptr == group){
          SPDLOG_ERROR("group get nullptr!!!");
          break;
        }
        //判断异常,异常跳转到等待补充CHARGE_WAIT
        auto[std_cap, gi, gv, v_min, t_max, v_level, t_level] = group->GetDataForCapCheck();
        if((v_level - v_min > 0.5) ||
            (t_max - t_level > 5) ||
            (dcdc_mgr.GetTempMax() > 85)
          ){
            check_status[group_no] = Transfer::CapCheckStatus::CHARGE_WAIT;
          }
          SPDLOG_INFO("stats change from cap_discharge to charge_wait");
      }
      break;
      case Transfer::CapCheckStatus::CHARGE_WAIT:
        std::this_thread::sleep_for(200ms);
      break;
      default:
      break;
    }

    std::this_thread::sleep_for(50ms);
  }
}

  void CheckCapacity::SetDebugParam(const DebugParam &param){
    Transfer::DCDCManager::GetInstance().SetDebugParam(param);
  }

  bool CheckCapacity::HasCapCheckDevice(){
    return Transfer::DCDCManager::GetInstance().HasDcdcDev();
  }

  int CheckCapacity::GetCapCheckGno(){
      return Transfer::DCDCManager::GetInstance().GetGroupNo();
  }

    float CheckCapacity::GetIAi(){
        return Transfer::DCDCManager::GetInstance().GetCurrentAi();
    }

  //装置内温度? 环境温度? //dcdc t_max 快速刷新
  //k1_status DO1 0 闭合, DO1=1 断开.
  //k2 k3继电器, DO2 =0 CHARGE, DO2=1 DISCHARGE
  //K1告警,自检? K1断开, group_v !=  母线电压(dcdc采样电压)告警.|电压绝对值| > 0.05 0.05后期定夺,K1正常,否则故障.
               // k1闭合,规则相反
               //k1闭合,充电, K1断开,放电,
  //放电负载电流.
  //D1导通压将,K1断开,启动充电DC,dc输出电压为母线电压+0.4v, 设置DCDC输入电流上限为60A,用组电流校验60A,将组电流稳在60A,压将 = group_v - 母线.
  //D1导通电流 = 充电模块的输出电流.
  //D1告警, 导通压降 > 0.7v 正常 异常
  //K2是否ok, K2两端的电压是否相等 v_group == 充电DC的输出电压.

  //K1接触内阻, 模拟放电前测, (母线电压 - 电池电压)/  电池组电流
  //初始值

}  // namespace Xbat
