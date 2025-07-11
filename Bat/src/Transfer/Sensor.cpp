#include <FirmwareManager.h>
#include <GroupManager.h>
#include <Transfer/Sensor.h>
#include <Transfer/XbusManager.h>
#include <UtilTime.h>
#include <spdlog/spdlog.h>

#include <iostream>
#include <thread>

using namespace std;
using namespace Xbat;
using namespace Xbat::Util;

namespace Xbat {
namespace Transfer {

Sensor::Sensor(int port, int addr) : port_(port), addr_(addr) {
  lastMeasureTime_ = 0;
  lastMeasureRTime_ = 0;
  group_ = -1;
  vValue_ = INIT_DATA_VALUE;
  rValue_ = INIT_DATA_VALUE;
  tValue_ = INIT_DATA_VALUE;
  iValue_ = INIT_DATA_VALUE;
  gvValue_ = INIT_DATA_VALUE;
  tChangeRate_ = INIT_DATA_VALUE;

  alarmLigthStatus_ = -1;
  alarmLigthTime_ = UtilTime::GetSystemTimeCount();

  errorCount_ = 0;
  vMeasureValue_ = INIT_DATA_VALUE;
  tMeasureValue_ = INIT_DATA_VALUE;
}

Sensor::~Sensor() {}

int Sensor::GetGroup() {
  if (group_ >= 0) {
    return group_;
  }
  //查找组
  if (lstTrans_.size() > 0) {
    unique_lock<mutex> lk(lstMtx_);
    list<int> del;
    for (auto iter : lstTrans_) {
      if (iter.second.lock()) {
        group_ = iter.first;
      } else {
        del.push_back(iter.first);
      }
    }
    for (auto key : del) {
      lstTrans_.erase(key);
    }
  }
  return group_;
}

void Sensor::AddTrans(int group, weak_ptr<Transaction> trans) {
  unique_lock<mutex> lk(lstMtx_);
  lstTrans_[group] = trans;
}

shared_ptr<Xbus> Sensor::GetXbus() {
  auto xbus = xbus_.lock();
  if (xbus == nullptr) {
    xbus_ = XbusManager::GetInstance().GetXbus(port_);
    return xbus_.lock();
  }
  return xbus;
}

int Sensor::Measure(int cmd, int time, int& value, bool isAsync) {
  auto xbus = GetXbus();
  if (xbus == nullptr) {
    return -1;
  }

  if (isAsync) {
    auto req = xbus->QueryAsync(addr_, cmd);
    if (req == nullptr) {
      SPDLOG_ERROR("Measure port:{0} addr:{1} cmd:{2} req is null", port_, addr_, cmd);
      return -2;
    }
    auto resp = req->Wait(time*2);// 异步读取等待时间延长
    if (resp == nullptr) {
      errorCount_++;
      value = ERROR_DATA_VALUE;
      SPDLOG_ERROR("Measure port:{0} addr:{1} cmd:{2} resp is null", port_, addr_, cmd);
      return -3;
    }
    if (cmd == 0x12 || cmd == 0x13) {
      value = resp->GetInt16(0);
    } else {
      value = resp->GetUint16(0);
    }
    Invalidate();
  } else {
    auto resp = xbus->Query(addr_, cmd);
    if (resp != nullptr) {
      if (cmd == 0x12 || cmd == 0x13) {
        value = resp->GetInt16(0);
      } else {
        value = resp->GetUint16(0);
      }
      // SPDLOG_INFO("Measure port:{0} addr:{1} cmd:{2} value:{3}", port_, addr_, cmd, value);
    } else {
      SPDLOG_ERROR("Measure port:{0} addr:{1} cmd:{2} resp is null", port_, addr_, cmd);
      value = ERROR_DATA_VALUE;
      errorCount_++;
      return -4;
    }
  }
  errorCount_ = 0;
  return 0;
}

int Sensor::MeasureV(bool isAsync) {
  auto xbus = GetXbus();
  if (xbus == nullptr) {
    return -1;
  }
  int cmd = 0x10;
  if (xbus->GetProtocol() >= SensorVersion::V_3_0) {
    cmd = 0x17;
  }
  return Measure(cmd, 500, vValue_, isAsync);
}

int Sensor::MeasureT(bool isAsync) {
  int cmd = 0x12;
  return Measure(cmd, 500, tValue_, isAsync);
}

int Sensor::MeasureR(bool isAsync) {
  int curTime = UtilTime::GetSystemTimeCount();
  if (curTime - lastMeasureRTime_ < 120 || tValue_ > 400) {
    SPDLOG_ERROR("MeasureR port:{0} addr:{1} tValue_:{2}", port_, addr_, tValue_);
    if (curTime - lastMeasureRTime_ < 120) {
      SPDLOG_ERROR("CurTime:{0} lastTime:{1} count:{2}", curTime, lastMeasureRTime_, curTime - lastMeasureRTime_);
    }
    return -9;
  }
  int cmd = 0x11;
  int rc = Measure(cmd, 5000, rValue_, isAsync);
  lastMeasureRTime_ = UtilTime::GetSystemTimeCount();

  auto xbus = GetXbus();
  if (nullptr != xbus) {
    RFliter ft = xbus->GetRFliter();
    if((true == ft.legal) && (rValue_ < ft.min || rValue_ > ft.max)){
        int n_value = ft.std_v + rValue_ / ft.fac_v;
        SPDLOG_INFO("r_fliter rvalue:{0} min:{1} max:{2} std:{3} fac:{4} new_v:{5}", rValue_, ft.min, ft.max, ft.std_v, ft.fac_v, n_value);
        rValue_ = n_value;
    }
  }

  updateData_ = true;
  return rc;
}

int Sensor::MeasureRCal(bool isAsync) {
  int cmd = 0x14;
  return Measure(cmd, 5000, rValue_, isAsync);
}

int Sensor::MeasureI(bool isAsync) {
  int cmd = 0x13;
  return Measure(cmd, 500, iValue_, isAsync);
}

int Sensor::MeasureGV(bool isAsync) {
  auto xbus = GetXbus();
  if (xbus == nullptr) {
    return -1;
  }
  int cmd = 0x16;
  return Measure(cmd, 500, gvValue_, isAsync);
}

int Sensor::MeasureVandT() {
  auto xbus = GetXbus();
  if (xbus == nullptr) {
    return -1;
  }

  auto protocol = xbus->GetProtocol();
  int cmd = 0x15;
  if (protocol == SensorVersion::V_3_0) {
    cmd = 0x18;
  }
  if (protocol >= SensorVersion::V_3_1) {
    cmd = 0x19;
  }
  auto resp = xbus->Query(addr_, cmd);
  if (resp != nullptr && resp->GetLen() > 9) {
    // vValue_ = resp->GetUint16(0);
    // tValue_ = resp->GetInt16(1);
    vMeasureValue_ = resp->GetUint16(0);
    tMeasureValue_ = resp->GetInt16(1);
    if (cmd == 0x19) { // 0x19命令才会有温度变化率
      tChangeRate_ = resp->GetInt16(2);
    } else {
	  tChangeRate_ = INIT_DATA_VALUE;
	}
  } else {
    SPDLOG_ERROR("Measure port:{0} addr:{1} v-t resp parse failed", port_, addr_);
    if(nullptr != resp)
    {
      SPDLOG_ERROR("rsp dump:{0}", resp->Dump());
    }
    return -2;
  }
  return 0;
}

int Sensor::Cali(int cmd, int caliPoint, float factor) {
    auto xbus =GetXbus();
    if (xbus == nullptr) {
        return -1;
    }
    auto req = xbus->QueryAsync(addr_,cmd, caliPoint, factor);
    if (req == nullptr) {
        SPDLOG_INFO("Cali port:{0} addr:{1} cmd:{2} req is null", port_, addr_, cmd);
        return -2;
    }
    auto resp = req->Wait(1000);
    if (resp == nullptr) {
        SPDLOG_INFO("Cali port:{0} addr:{1} cmd:{2} resp is null", port_, addr_, cmd);
        return -3;
    }

    if (!resp->OK()) {
        SPDLOG_INFO("Cali port:{0} addr:{1} cmd:{2} resp is error", port_, addr_, cmd);
        return -4;
    }

    return 0;
}

int Sensor::CaliV(float caliValue, bool isRestore) {
  // restore V
  int rc = 0;
  if (isRestore) {
    rc = Restore(0x20);
    if (rc != 0) return -1;
    std::this_thread::sleep_for(3100ms);
  }

  rc = MeasureV(true);
  if (rc != 0) return -2;

  float v = GetValueV();
  if (v < ERROR_DATA_VALUE + 1) {
    return -3;
  }

  float factor = caliValue / v;
  rc = Cali(0x20, caliValue, factor);
  if (rc != 0) return -4;
  return 0;
}

int Sensor::CaliT(float caliValue, bool isRestore) {
  int rc = 0;
  if (isRestore) {
    rc = Restore(0x22);
    if (rc != 0) return -1;
    std::this_thread::sleep_for(3100ms);
  }

  rc = MeasureT(true);
  if (rc != 0) return -2;

  if (tValue_ < ERROR_DATA_VALUE + 1) {
    return -3;
  }

  float factor = caliValue / (tValue_ * 0.1);
  rc = Cali(0x22, caliValue, factor);
  if (rc != 0) return -4;

  return 0;
}

int Sensor::CaliR(float caliValue, bool isRestore) {
  if (UtilTime::GetSystemTimeCount() - lastMeasureRTime_ < 120) {
    return -1;
  }
  if (tValue_ > 400) {
    return -2;
  }
  int rc = 0;
  if (isRestore) {
    rc = Restore(0x21);
    if (rc != 0) return -3;
    // SetSleepStatus(SENSOR_AWAKEN);
    std::this_thread::sleep_for(3100ms);
  }
  rc = MeasureR(true);

  if (rc != 0) return -4;

  if (rValue_ < ERROR_DATA_VALUE + 1) {
    return -5;
  }

  float factor = caliValue / (rValue_ * 0.01);
  rc = Cali(0x21, caliValue, factor);
  if (rc != 0) return -6;

  SetSleepStatus(SENSOR_AWAKEN);
  rValue_ = caliValue * 100;
  Invalidate();
  return 0;
}

int Sensor::CaliI(int type, float caliValue) {
  int rc = 0;
  rc = MeasureI(true);
  if (rc != 0) return -1;

  if (iValue_ <= ERROR_DATA_VALUE) {
    return -2;
  }

  char cmd = 0x23;
  float newValue = 1.0;
  if (type == 1) {
    cmd = 0x24;
    newValue = caliValue;
  }

  rc = Cali(cmd, 0, newValue);
  if (rc != 0) return -3;

  std::this_thread::sleep_for(3100ms);
  MeasureI(true);
  return 0;
}

int Sensor::CaliGV(int type, float caliValue) {
  int rc = 0;
  rc = MeasureGV(true);
  if (rc != 0) return -1;

  if (gvValue_ <= ERROR_DATA_VALUE) {
    return -2;
  }

  char cmd = 0x25;
  float newValue = 1.0;
  if (type == 1) {
    cmd = 0x26;
    newValue = caliValue;
  }

  rc = Cali(cmd, gvValue_, newValue);
  if (rc != 0) return -3;

  std::this_thread::sleep_for(3100ms);
  MeasureGV(true);
  return 0;
}

int Sensor::Restore(char cmd) {
    auto xbus =GetXbus();
    if (xbus == nullptr) {
        return -1;
    }
    auto req = xbus->QueryAsync(addr_,cmd, 0xFFFF, 1.0f);
    if (req == nullptr) {
        SPDLOG_INFO("Restore port:{0} addr:{1} cmd:{2} req is null", port_, addr_, cmd);
        return -2;
    }
    auto resp = req->Wait(1000);
    if (resp == nullptr) {
        SPDLOG_INFO("Restore port:{0} addr:{1} cmd:{2} resp is null", port_, addr_, cmd);
        return -3;
    }
    return 0;
}

int Sensor::RestoreR() {
  Restore(0x20);
  Restore(0x21);
  Restore(0x22);
  SetSleepStatus(SENSOR_AWAKEN);
  return 0;
}

int Sensor::RestoreI() {
  Restore(0x23);
  Restore(0x24);
  std::this_thread::sleep_for(3100ms);
  MeasureI(true);
  return 0;
}

int Sensor::RestoreGV() {
  Restore(0x25);
  Restore(0x26);
  std::this_thread::sleep_for(3100ms);
  MeasureGV(true);
  return 0;
}

int Sensor::SetBaudrate(int baudrate) {
  auto xbus = GetXbus();
  auto resp = xbus->Query(addr_, 0xc3, baudrate);
  if (resp == nullptr) {
    SPDLOG_INFO("SetBaudrate port:{0} addr:{1} resp null", port_, addr_);
    return -1;
  } else if (!(resp->OK())) {
    SPDLOG_INFO("SetBaudrate port:{0} addr:{1} resp not OK", port_, addr_);
    return -2;
  }
  return 0;
}

int Sensor::SetSleepStatus(SensorSleepStatus status) {//1:get into deep-sleep mode   0:exit from deep-sleep mode
    auto xbus =GetXbus();
    char cmd = 0xB6;
    if (status == SENSOR_SLEEP) {
        cmd = 0xB5;
    }
    auto req = xbus->QueryAsync(addr_, cmd);
    if (req == nullptr) {
        SPDLOG_INFO("SetSleepStatus port:{0} addr:{1} status{2} req null", port_, addr_, status);
        return -1;
    }

    if (status == SENSOR_AWAKEN || addr_ == 0) {//设置唤醒指令或者广播指令时，无回复信息，此处不再等待
        std::this_thread::sleep_for(100ms);
        return 0;
    }

    auto resp = req->Wait(3000);
    if (resp == nullptr) {
        SPDLOG_INFO("SetSleepStatus port:{0} addr:{1} status{2} resp null", port_, addr_, status);
        return -2;
    } else if (!(resp->OK())) {
        SPDLOG_INFO("SetSleepStatus port:{0} addr:{1} status{2} resp not OK", port_, addr_, status);
        return -3;
    }

    return 0;
}

int Sensor::SetSleepStatusSync(SensorSleepStatus status) {//1:get into deep-sleep mode   0:exit from deep-sleep mode
    auto xbus =GetXbus();
    char cmd = 0xB6;
    if (status == SENSOR_SLEEP) {
        cmd = 0xB5;
    }

    auto rsp = xbus->Query(addr_, cmd);
    if (status == SENSOR_AWAKEN || addr_ == 0) {//设置唤醒指令或者广播指令时，无回复信息，此处不再等待
        std::this_thread::sleep_for(100ms);
        return 0;
    }

    if (rsp == nullptr) {
        SPDLOG_INFO("SetSleepStatusSync port:{0} addr:{1} status{2} rsp null", port_, addr_, status);
        return -1;
    }

    return 0;
}

int Sensor::GetSleepStatus() {//返回值0 唤醒    1休眠
    auto xbus =GetXbus();
    auto req = xbus->QueryAsync(addr_, 0xB7);
    if (req == nullptr) {
        SPDLOG_INFO("GetSleepStatus port:{0} addr:{1} req null", port_, addr_);
        return -1;
    }
    auto resp = req->Wait(3000);
    if (resp == nullptr) {
        SPDLOG_INFO("GetSleepStatus port:{0} addr:{1} resp null", port_, addr_);
        return -2;
    } else if (!(resp->OK())) {
        SPDLOG_INFO("GetSleepStatus port:{0} addr:{1} resp not OK", port_, addr_);
        return -3;
    }
    int rc = resp->GetByte(4) == 0 ? 0 : 1;
    return rc;
}

int Sensor::SetAlarm(char cmd, bool isCheckResp) {
  auto xbus = GetXbus();
  if (xbus == nullptr) {
    return -1;
  }

  auto req = xbus->QueryAsync(addr_, cmd);
  if (req == nullptr) {
    SPDLOG_INFO("SetAlarm port:{0} addr:{1} req null", port_, addr_);
    return -2;
  }
  if (isCheckResp) {
      auto resp = req->Wait(3000);
      if (resp == nullptr) {
          SPDLOG_INFO("SetAlarm port:{0} addr:{1} resp null", port_, addr_);
          return -3;
      }
  }

    if (cmd == 0xB0) {
        alarmLigthStatus_ = 0;
    } else {
        alarmLigthStatus_ = 1;
        alarmLigthTime_ = UtilTime::GetSystemTimeCount();
    }
    return 0;
}

int Sensor::SetAlarmSync(char cmd, bool isCheckResp) {
  auto xbus = GetXbus();
  if (xbus == nullptr) {
    return -1;
  }

  auto rsp = xbus->Query(addr_, cmd);
  if (rsp == nullptr) {
    SPDLOG_INFO("SetAlarmSync port:{0} addr:{1} rso null", port_, addr_);
    return -2;
  }

    if (cmd == 0xB0) {
        alarmLigthStatus_ = 0;
    } else {
        alarmLigthStatus_ = 1;
        alarmLigthTime_ = UtilTime::GetSystemTimeCount();
    }
    return 0;
}

int Sensor::Upgrade(char cmd) {
  auto xbus = GetXbus();
  if (xbus == nullptr) {
    return -1;
  }

  int curBaudrate = xbus->GetBaudrate();
  auto sendData = [&](char* buf, int len) {
    SPDLOG_INFO("send data len:{0}", len);
    int timeout = 2 * (len * 10000) / curBaudrate;
    if (timeout < 500) timeout = 500;
    if (timeout > 2500) timeout = 2500;

    auto req = xbus->QueryAsync(addr_, cmd, buf, len);

    if (addr_ == 0) {
      std::this_thread::sleep_for(std::chrono::milliseconds(timeout));
      return 0;
    } else if (req) {
      auto resp = req->Wait(timeout + 50);
      if (resp != nullptr) {
        return 0;
      }

      int count = 2;
      while (count > 0) {
        req = xbus->QueryAsync(addr_, cmd, buf, len);
        if (req) {
          resp = req->Wait(timeout);
          if (resp != nullptr) {
            return 0;
          }
        }
        count--;
      }
      if (count == 0) {
        return -1;
      }
      return 0;
    } else {
      return -2;
    }
  };

  auto& fm = FirmwareManager::GetInstance();
  auto firmFrm = fm.GetBegin();
  auto args = std::get<0>(firmFrm);
  auto len = std::get<1>(firmFrm);
  int rc = sendData(args, len);
  if (rc != 0) {
    return -2;
  }

  int frmNum = 0;
  while (true) {
    firmFrm = fm.GetData(frmNum);
    args = std::get<0>(firmFrm);
    len = std::get<1>(firmFrm);
    if (args == nullptr) {
      break;
    }
    rc = sendData(args, len);
        if (rc != 0) {
            //等待延时，模块超时未收到指令会退出升级，此时才可以进行下一步操作
            std::this_thread::sleep_for(5000ms);
            return -3;
        }
        frmNum++;
    }

  firmFrm = fm.GetFinish();
  args = std::get<0>(firmFrm);
  len = std::get<1>(firmFrm);
  rc = sendData(args, len);
  //    if (rc != 0) return rc;

  firmFrm = fm.GetActive();
  args = std::get<0>(firmFrm);
  len = std::get<1>(firmFrm);
  rc = sendData(args, len);
  std::this_thread::sleep_for(5000ms);
  return 0;
}

int Sensor::GetVersion() {
  auto xbus = GetXbus();
  if (xbus == nullptr) {
    return -1;
  }

  auto req = xbus->QueryAsync(addr_, 0xD1);
  if (req == nullptr) {
    return -2;
  }
  auto resp = req->Wait(2000);

  if (resp == nullptr || !(resp->OK())) {
    if(nullptr == resp){
      SPDLOG_ERROR("XBUS{0} get version addr:{1} rsp null", port_+1, addr_);
    }else{
      SPDLOG_ERROR("XBUS{0} get version addr:{1} rsp not ok", port_+1, addr_);
    }
    return -3;
  }
  int version = resp->GetUint16(0);
  return version;
}

int Sensor::SetSensorRange(float range) {
  auto xbus = GetXbus();
  if (xbus == nullptr) {
    return -1;
  }

  char cmd = 0x40;
  if (addr_ > 0x9000) {
    cmd = 0x44;
  }
  auto req = xbus->QueryAsync(addr_, cmd, range);
  if (req == nullptr) {
    return -2;
  }
  auto resp = req->Wait(3000);
  if (resp == nullptr ) {
    return -3;
  }
  if (!resp->OK()) {
    return -4;
  }
  return 0;
}

int Sensor::GetLastMsTime() { return lastMeasureTime_; }

int Sensor::GetLastMsRTime() { return lastMeasureRTime_; }

float Sensor::GetValueV() {  //三位小数精度
  if (vValue_ <= ERROR_DATA_VALUE) {
    return vValue_;
  }
  auto xbus = GetXbus();
  if (xbus->GetProtocol() >= SensorVersion::V_3_0) {  // V3.0
    return vValue_ * 0.001;
  }
  return vValue_ * 0.01;
}

float Sensor::GetValueT() {  //一位小数精度
  if (tValue_ <= ERROR_DATA_VALUE) {
    return tValue_;
  }
  return tValue_ * 0.1;
}

float Sensor::GetValueI() {  //一位小数精度
  if (iValue_ <= ERROR_DATA_VALUE) {
    return iValue_;
  }
  return iValue_ * 0.1;
}

float Sensor::GetValueR() {  //两位小数精度
  if (rValue_ <= ERROR_DATA_VALUE) {
    return rValue_;
  }
  return rValue_ * 0.01;
}

float Sensor::GetValueGV() {  // 1位小数精度
  if (gvValue_ <= ERROR_DATA_VALUE) {
    return gvValue_;
  }
  return gvValue_ * 0.1;
}

float Sensor::GetValueTCR() {  // 3位小数精度
  if (tChangeRate_ <= ERROR_DATA_VALUE) {
    return tChangeRate_;
  }
  auto xbus = GetXbus();
  if (xbus->GetProtocol() >= SensorVersion::V_3_1) {  // V4.0+
    return fabs(tChangeRate_ * 0.01);
  }
  return ERROR_DATA_VALUE;
}

tuple<int, int> Sensor::GetAlarmStatus() { return {alarmLigthStatus_, alarmLigthTime_}; }

int Sensor::UpdateAlarmLigthTime() {
  alarmLigthTime_ = UtilTime::GetSystemTimeCount();
  return 0;
}

int Sensor::GetOnlineStatus() { // 1:在线  0:离线
  if (addr_ > 0x9000) {
    return errorCount_ > 0 ? 0 : 1;
  } else if (addr_ > 0x8000) {
    return errorCount_ > 0 ? 0 : 1;
  } else {
    if (vValue_ <= ERROR_DATA_VALUE && tValue_ <= ERROR_DATA_VALUE && errorCount_ > 0) {
      return 0;
    }
  }
  return 1;
}

int Sensor::Invalidate() {
  //通知组和蓄电池更新数据
  unique_lock<mutex> lk(lstMtx_);
  list<int> del;
  for (auto iter : lstTrans_) {
    auto stran = iter.second.lock();
    if (stran) {
      stran->Invalidate(0);
    } else {
      del.push_back(iter.first);
    }
  }
  for (auto key : del) {
    lstTrans_.erase(key);
  }
  return 0;
}

int Sensor::DO() {
  if (addr_ == 0) return 0;
  // bool updateData = false;
updateData_ = false;
  GroupManager& groupMgr = GroupManager::GetInstance();
  //查找组
  shared_ptr<Group> group = groupMgr.GetGroup(group_);
  if (group == nullptr) {
    if (lstTrans_.size() > 0) {
      unique_lock<mutex> lk(lstMtx_);
      list<int> del;
      for (auto iter : lstTrans_) {
        if (iter.second.lock()) {
          group_ = iter.first;
          group = groupMgr.GetGroup(group_);
        } else {
          del.push_back(iter.first);
        }
      }
      for (auto key : del) {
        lstTrans_.erase(key);
      }
    }
  }

  if (group == nullptr) {
    // SPDLOG_DEBUG("Find group error port:{0} addr:{1}", port_, addr_);
    group_ = -1;
    return 0;
  }
  auto [cTime, tryCnt, rTime] = group->GetCollectionParam();  //采集时间、重试次数、内阻测试时间
  float std_v = group->GetStdV();
  int cnt = 0;
  auto protocol = GetXbus()->GetProtocol();
  if (lastMeasureTime_ < cTime || lastMeasureTime_ > UtilTime::GetSystemTimeCount()) {
    // SPDLOG_DEBUG("Collection V T I port:{0} addr:{1} group:{2}", port_, addr_, group_);
    if (addr_ >= 0x9000) {
        int cmd = 0x16;
        int gvValue = -9998;
        while (cnt++ < tryCnt) {
        if (Measure(cmd, 500, gvValue, false) == 0) {
            break;
        }
      }
        gvValue_ = gvValue;
    } else if (addr_ >= 0x8000 && addr_ < 0x9000) {
        int cmd = 0x13;
        int iValue = -9998;
        while (cnt++ < tryCnt) {
          if (Measure(cmd, 500, iValue, false) == 0) {
              break;
          }
        }
        iValue_ = iValue;
    } else if (addr_ > 0 && addr_ < 0x8000) {
      if (protocol < SensorVersion::V_2_2) {
        while (cnt++ < tryCnt) {
          if (MeasureV() == 0) break;
        }
        cnt = 0;
        while (cnt++ < tryCnt) {
          if (MeasureT() == 0) break;
        }
      } else {
        while (cnt++ < tryCnt) {
          //检查范围,在tryCnt范围内,剔除跳变的数据点,要考虑放大系数.电压范围为(0.5std, 1.5std),温度范围(0,60)
          if ((MeasureVandT() == 0) && (500*std_v < vMeasureValue_) && (vMeasureValue_ < 1500*std_v)
              && (0 < tMeasureValue_) && (tMeasureValue_ < 800)){
                tValue_ = tMeasureValue_;
                vValue_ = vMeasureValue_;
            break;
          }else{
              std::this_thread::sleep_for(3000ms);
              if(cnt == tryCnt -1){
                SPDLOG_DEBUG("MeasureVandT  port:{0} addr:{1} group:{2} Failed", port_, addr_, group_);
                tValue_ = ERROR_DATA_VALUE;
                vValue_ = ERROR_DATA_VALUE;
              }
          }
        }
      }
    }
    lastMeasureTime_ = UtilTime::GetSystemTimeCount();
    updateData_ = true;
  }

  if (addr_ > 0 && addr_ < 255) {
    int ct = UtilTime::GetSystemTimeCount();
    if (lastMeasureRTime_ == 0 || lastMeasureRTime_ > ct) {  //时间被修改，重置上次内阻采集时间
      lastMeasureRTime_ = rTime > 0 ? rTime : (ct - 120);
    }

    if (lastMeasureRTime_ < rTime && rTime <= ct) {
      SPDLOG_DEBUG("Collection R port:{0} addr:{1} group:{2}", port_, addr_, group_);
      rTestRet_ = MeasureR();
      lastMeasureRTime_ = UtilTime::GetSystemTimeCount();
      updateData_ = true;
    }
  }

  if (!updateData_) {
    return 0;
  }

  Invalidate();
  return 0;
}

int Sensor::GetRTestRet(){
  return rTestRet_ ;
}

void Sensor::InitBatData(float v, float t, float r, float tcr){
  if(0 != v){
    vValue_ = v* 100;
    auto xbus = GetXbus();
    if (nullptr != xbus){
      if (xbus->GetProtocol() >= SensorVersion::V_3_0) {  // V3.0
        vValue_ = v* 1000;
      }
    }
  }
  if(0 != r){
    rValue_ = r * 100;
  }
  if(0 != t){
    tValue_ = t * 10;
  }
  if(0 != tcr){
    tChangeRate_ = tcr * 100;
  }
}

}  // namespace Transfer
}  // namespace Xbat
