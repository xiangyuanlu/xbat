#pragma once

#include <Group.h>
#include <XbatDefine.h>
#include "Common.h"

namespace Xbat {
namespace Capacity {


struct VoltagePoint{
  public:
    VoltagePoint(float vb, float vg, int64_t tt):v_bus(vb), v_group(vg), tm(tt){}
    float v_bus;
    float v_group;
    int64_t tm;
};

struct VoltageBat{
  public:
    VoltageBat(int idx, float v_b):no(idx), v(v_b){}
    int no;
    float v;
};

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
  float tm_len = 0;
  float volume = 0;
  uint32_t ip = 0;
  float v_group_stop = 0.0f;
  float v_bat_min_stop = 0.0f;
  uint8_t reason = 0;
  string r_str;
  bool is_legal = false;
  CheckParam param;
  std::list<std::shared_ptr<VoltagePoint>> vg_list;
  std::list<std::shared_ptr<VoltageBat>> vb_list;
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
    int RecordUpdate(uint32_t tm_len, uint32_t vol, float v_group, float v_bat);
    int RecordComplete(int64_t tm_end, uint8_t rson);
    int DeleteRecord(int group, int64_t startT);
    void SaveRecord();
    void SaveRecordXlsx();
    std::list<std::shared_ptr<Record>> GetRecords(int group, int size, int num,const std::string& lg = "zh-CN");
    std::shared_ptr<Record> GetLastRecord();
    std::string GetRecordFile(int64_t tm = 0);
    void SavePoint();
    std::list<std::shared_ptr<VoltagePoint>> GetGroupVPoints(int64_t tm);
    std::list<std::shared_ptr<VoltageBat>> GetBatVPoints(int64_t tm);

    int RecordStartV1(int gno, int64_t tm_s, uint32_t ip);
    void SavePointV1();
    void SaveRecordXlsxV1();
    int RecordCompleteV1(int64_t tm_end, uint8_t rson);
    std::string GetRecordFileV1(int64_t tm = 0);
    std::shared_ptr<Record> GetRecordSpecial(int group, int64_t tm);

  private:
    std::mutex mtxRecord_;
    Record record_;
    std::list<std::shared_ptr<Record>> records_;
    std::string rcd_file_;
    std::mutex mtx_file_;
    bool recording = false;
};
}  // namespace Xbat
//初始化流程：从配置文件中读取组的配置信息，创建组对象
}