#pragma once

#include <Group.h>
#include <XbatDefine.h>

namespace Xbat {
namespace Capacity {

class Record {
public:
  Record(const char* buf, int& index);
  Record(int group, int64_t startT, int total,int success, int failure):
     group_(group), startTime_(startT), total_(total), success_(success), failure_(failure){};
  ~Record();
  int InfoToChar(char* buf);
  static int size();

 public:
  int group_;                   //组号
  int64_t startTime_ = 0;       //内阻测试开始时间
  int64_t end7Time_ = 0;       //内阻测试开始时间
  int total_ = 0;               //总模块数
  int success_ = 0;            //成功个数
  int failure_ = 0;            //失败个数
};
//业务
class RecordManager {
  private:
    RecordManager();
    ~RecordManager();
    RecordManager(const RecordManager &) = delete;
    RecordManager &operator=(const RecordManager &) = delete;

  public:
  //状态机,业务状态机.
    static RecordManager &GetInstance();
    int AddRecord(int group, int64_t startT, int total,int success, int failure);
    int UpdateRecord(int group, int64_t startT, int total,int success, int failure);
    int DeleteRecord(int group, int64_t startT);
    std::list<std::shared_ptr<Record>> GetRecords(int group, int size, int num,const std::string& lg = "zh-CN");

  private:
    std::mutex mtxRecord_;
    std::list<std::shared_ptr<AlarmInfo>> recordList_;

};
}  // namespace Xbat
//初始化流程：从配置文件中读取组的配置信息，创建组对象
}