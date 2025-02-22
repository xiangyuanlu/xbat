#pragma once

#include <memory>
#include "State/StateK.h"
#include <unordered_map>
#include "RecordManager.h"
#include "Monitor/Telemetry.h"
#include "Monitor/MetricManager.h"
#include <cinatra/nlohmann_json.hpp>

using namespace std;

namespace Xbat {
namespace Capacity {

//业务
class CapacityCheck{
  private:
    CapacityCheck();
    ~CapacityCheck();
    CapacityCheck(const CapacityCheck &) = delete;
    CapacityCheck &operator=(const CapacityCheck &) = delete;
    void workLoop();
    void EmergencyButton();

  public:
    void DevDetect();
  //状态机,业务状态机.
    static CapacityCheck &GetInstance();
    int SetParam(const CheckParam& param);
    void InitParam();
    CheckParam GetParam(int gno);
    //only changed State
    void KdCheck(int gno);
    // {
    //   state_cur_ = D1->Do();
    // }
    void CapCheck(int gno, string &ip);
    //type 1:网关手动,2:紧急按钮, 3:北向中断  4:ke中断
    void StopCheck(int gno, uint8_t type = 1);

//for CapCheckInfo only
    CapCheckInfo& GetCheckInfo(int gno = -1);
    int GetGroupNo(){return group_no_;}
    int Invalidate(int mod);
    void ConsCompleteEvent(int gno = -1);
    void UpdateCapCheckBatInfo(int gno = -1);
    CapCheckStates GetDestState(int gno = -1);
    ChargeStatus GetChargeStatus(int gno = -1);
    CapCheckStates GetCheckStatus(int gno = -1);
    //call when creat group
    void InitAllTelemetry();
    void InitGroup1Telemetry();
    void InitGroup2Telemetry();
    void InitCapTelemetry(int gno);
    void InitState();
  private:
  //store State, key is CapCheckStates
    unordered_map<CapCheckStates, shared_ptr<StateBiz>,EnumClassHash > states_;
    std::mutex mtx_state_;
    //设置当前状态,具体的业务,比如dcMgr的调用,由State完成.
    shared_ptr<StateBiz> state_cur_;
    CapCheckStates state_dest_idx_ = CapCheckStates::IDLE; //目标状态,KD测试时,目标状态是D1,核容时,目标是恒流冲
    bool state_set_ = false;          //用户通过web操作设置了核容状态
    int64_t tm_start_;
    int64_t tm_stop_;
    CheckParam check_param_[2];
    CapCheckInfo check_info_[2];

    int32_t group_no_ = 0;    //this product default check group is 0
    string sn;
    string key_check_;
    string id_ukey_;
    string sign;
    string task_id;
    int valuePushMax_;
//mqttt north
  void InitTelemetry();
  void InitTelemetryV1();

  void AddTelemetry(string pid, string id, string name, string vtype, string unit,
                    function<shared_ptr<Metric>()> getter);
  void AddTelemetry(string pid, string id, string name, string vtype, string unit,
                    function<shared_ptr<Metric>()> getter, function<int(string)> setter);
  std::map<std::string, shared_ptr<Telemetry>> mpTelemetry_;
  std::atomic<bool> running_ = true;
  std::vector<std::thread> threads_;
};

}  // namespace Xbat
//初始化流程：从配置文件中读取组的配置信息，创建组对象
}