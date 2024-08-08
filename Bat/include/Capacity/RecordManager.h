#pragma once

#include <Group.h>
#include <XbatDefine.h>
#include "Common.h"

namespace Xbat {
namespace Capacity {

class Record {
public:
  Record(const char* buf, int& index);  
  Record(){};
  ~Record(){};
  int InfoToChar(char* buf);
  int Size();

 public:
  int group;
  int64_t tm_start = 0;
  int64_t tm_end = 0;
  uint32_t tm_len = 0;
  uint32_t volume = 0;
  uint32_t ip = 0;
  float v_group_stop = 0.0f;
  float v_bat_min_stop = 0.0f;
  uint8_t reason = 0;
  string r_str;
  CheckParam param;
};
//业务
class RecordManager {
  private:
    RecordManager();
    ~RecordManager(){};
    RecordManager(const RecordManager &) = delete;
    RecordManager &operator=(const RecordManager &) = delete;

  public:
  //状态机,业务状态机.
    static RecordManager &GetInstance();
    int RecordStart(int gno, int64_t tm_s, uint32_t ip);
    int RecordUpdate(uint32_t tm_len, uint32_t vol, float v_group, float v_bat, uint8_t rs);
    int RecordComplete(int64_t tm_end, uint8_t rson);
    int DeleteRecord(int group, int64_t startT);
    void SaveRecord();
    std::list<std::shared_ptr<Record>> GetRecords(int group, int size, int num,const std::string& lg = "zh-CN");
    std::shared_ptr<Record> GetLastRecord();
  private:
    std::mutex mtxRecord_;
    Record record_;
    std::list<std::shared_ptr<Record>> records_;
    std::string rcd_file_;
};
}  // namespace Xbat
//初始化流程：从配置文件中读取组的配置信息，创建组对象
}