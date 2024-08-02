#include "Capacity/RecordManager.h"
#include <ConfigSystem.h>
#include <UtilFile.h>
using namespace Xbat::Util;

namespace Xbat {
namespace Capacity {

Record::Record(const char* buf, int& index){
  group = buf[index++];
  memcpy(&tm_start, buf + index, sizeof(int64_t));
  index += sizeof(int64_t);
  memcpy(&tm_end, buf + index, sizeof(int64_t));
  index += sizeof(int64_t);
  memcpy(&tm_len, buf + index, sizeof(int));
  index += sizeof(uint32_t);
  memcpy(&volume, buf + index, sizeof(int));
  index += sizeof(uint32_t);
  memcpy(&ip, buf + index, sizeof(int));
  index += sizeof(uint32_t);
  memcpy(&v_group_stop, buf + index, sizeof(int));
  index += sizeof(float);
  memcpy(&v_bat_min_stop, buf + index, sizeof(int));
  index += sizeof(float);
  memcpy(&reason, buf + index, sizeof(int));
  index += 1;
}

int Record::InfoToChar(char* buf) {
  int index = 0;
  buf[index++] = group;
  memcpy(buf + index, &tm_start, sizeof(int64_t));
  index += sizeof(int64_t);
  memcpy(buf + index, &tm_end, sizeof(int64_t));
  index += sizeof(int64_t);
  memcpy(buf + index, &tm_len, sizeof(int));
  index += sizeof(uint32_t);
  memcpy(buf + index, &volume, sizeof(int));
  index += sizeof(uint32_t);
  memcpy(buf + index, &ip, sizeof(int));
  index += sizeof(uint32_t);
  memcpy(buf + index, &v_group_stop, sizeof(int));
  index += sizeof(float);
  memcpy(buf + index, &v_bat_min_stop, sizeof(int));
  index += sizeof(float);
  memcpy(buf + index, &reason, sizeof(int));
  index += 1;
  return index;
}

int Record::Size(){
    return 1 + 2*sizeof(int64_t)  + 3*sizeof(uint32_t) + 2* sizeof(float) + 1;
}

RecordManager &RecordManager::GetInstance() {
    static RecordManager mng;
    return mng;
}

RecordManager::RecordManager() {
  auto& config = Config::ConfigSystem::GetInstance();

  //从文件读取实时告警
  OSFile file;
  string recordFile = config.GetCapCheckFilePath() + "/CapcheckData";
  file.OpenNormal(recordFile.c_str(), false);
  if (file.IsOpen() && file.FileSize() > 0) {
    int dataLen = file.FileSize();
    char* buf = new char[dataLen];
    file.Read(buf, dataLen);
    int index = 0;
    while (index < dataLen) {
      auto rd = make_shared<Record>(buf, index);
        records_.push_back(rd);
    }
    delete buf;
  }
  file.Close();  //先关闭，后删除文件。其余地方会根据OSFile 析构自动关闭句柄
//   FileTool::RemoveFile(recordFile.c_str());
}


int RecordManager::RecordStart(int gno, int64_t tm_s, uint32_t ip){
    record_.group = gno;
    record_.tm_start = tm_s;
    record_.ip = ip;
    return 0;
}

int RecordManager::RecordUpdate(uint32_t tm_len, uint32_t vol, float v_group, float v_bat, uint8_t rs){
    record_.tm_len = tm_len;
    record_.volume = vol;
    record_.v_group_stop = v_group;
    record_.v_bat_min_stop = v_bat;
    record_.reason = rs;    
    return 0;
}

int RecordManager::RecordComplete(int64_t tm_end, uint8_t rson){
    record_.tm_end = tm_end;
    record_.reason = rson;
    auto rd = make_shared<Record>(record_);
    records_.push_back(rd);
    SaveRecord();
    return 0;    
}

int RecordManager::DeleteRecord(int group, int64_t startT){
    for( auto &item : records_){
        if(item->group == group && item->tm_start == startT){
            records_.remove(item);
            break;
        }
    }
    SaveRecord();
    return 0;
}

void RecordManager::SaveRecord() {
    int len = 0;
    char *buf = new char[records_.size() * record_.Size() + 1];

    for( auto &item : records_){
        len += item->InfoToChar(buf + len);
    }

    auto& cfg = Config::ConfigSystem::GetInstance();
    string file = cfg.GetCapCheckFilePath();

    if (!FileTool::PathExists(file.c_str())) {
        FileTool::MakeParentPath(file.c_str());
    }
    if (buf != nullptr) {
        file += "CapcheckData";
        fstream out(file, ios::out | ios::binary);
        if (out.is_open()) {
            out.write(buf, len);
            out.close();
        }
        delete buf;
        buf = nullptr;
    }
    len = 0;
}


// std::list<DischargeInfo> DischargeManager::GetDischarge(int group, int size, int num){
//   std::list<DischargeInfo> ret;
//   if(group >= XBAT_MAX_GROUP_NUM){
//     return ret;
//   }
//   std::unique_lock<mutex> lk(mtx_);
//   if(discharges_[group].empty()){
//     return ret;
//   }

//   int iCount = 0;
//   int start = (num - 1) * size;
//   int end = num * size;
//   for (auto &item : discharges_[group]) {
//     iCount++;
//     if (iCount <= start || iCount > end) {
//       continue;
//     }
//     ret.push_back(item);
//   }
// }

std::list<std::shared_ptr<Record>> RecordManager::GetRecords(int group, int size, int num,const std::string& lg){
    std::list<std::shared_ptr<Record>> rt;
    for(auto& item : records_){
        if(item->group == group){
            rt.push_back(item);
        }
    }
    return rt;
}

std::shared_ptr<Record> RecordManager::GetLastRecord(){
    if(records_.empty()){
        return nullptr;
    }
    return records_.back();
}

}  // namespace Xbat
//初始化流程：从配置文件中读取组的配置信息，创建组对象
}