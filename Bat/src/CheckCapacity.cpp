#include <CheckCapacity.h>
#include <spdlog/spdlog.h>
#include <Transfer/DCDCManager.h>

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

int CheckCapacity::StartKdCheck(int gno){
  return 0;
}

PreCheckStatus CheckCapacity::GetKdChectInfo(int gno){
  return PreCheckStatus::PRE_SUCCESS;
}

// int CheckCapacity::PreCheck(int gno){
//   auto &dcdc_mgr = Transfer::DCDCManager::GetInstance();
//   return 0;
// }

int CheckCapacity::StartCheck(int gno){
  return 0;
}

  //获取组相关数据（内阻模块数量，组电流，组电压，充放电状态，剩余容量，剩余时间）
  // tuple<int, float, float, int, int, int> GetGroupData();
    // auto& configGroup = ConfigGroup::GetInstance();
    // configGroup.AddGroup(groupId);
    // configGroup.SetGroupInfo(groupId, info);


CapCheckInfo CheckCapacity::GetCheckInfo(int gno){
  GroupManager& grp_mgr = GroupManager::GetInstance();
  ConfigGroup& grp_cfg = ConfigGroup::GetInstance();

  auto group = grp_mgr.GetGroup(gno);


  CapCheckInfo info;
  info.group = gno;

  if((gno != check_param[0].group) && (gno != check_param[1].group) || nullptr == group){
    return info;
  }

  GroupInfo ginfo = grp_cfg.GetGroupInfo(gno);

  auto[batNum, gi, gv, status, remainVol, remainT] = group->GetGroupData();

  info.v_group = gv;
  info.i_group = gi;
  info.volume = ginfo.std_vol;
  info.time_start = time_start;
  info.time_stop = time_stop;

  //装置内温度? 环境温度?
  //
}


}  // namespace Xbat
