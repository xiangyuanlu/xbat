#include <DischargeManager.h>
#include <ConfigSystem.h>
#include <Transfer/XbusManager.h>
#include <UtilFile.h>
#include <UtilString.h>
#include <UtilTime.h>
#include <XbatDefine.h>
#include <spdlog/spdlog.h>
#include <ConfigLanguage.h>
#include "fmt/format.h"
#include <UtilTime.h>
#include "csv.hpp"
#include <cstdio>
#include <fstream>
#include <limits>
#include <sstream>
#include <thread>

using namespace Xbat::Config;
using namespace Xbat::Transfer;
using namespace Xbat::Util;
using namespace std;

static const std::string COL_GROUP = "group";
static const std::string COL_TM_START = "tm_start";
static const std::string COL_TM_END = "tm_end";
static const std::string COL_TM_LEN = "sustain";
static const std::string COL_DEPTH = "depth";
static constexpr size_t MAX_DISCHARGE_RECORDS = 50000;
static constexpr size_t DISCHARGE_COMPACT_MARGIN = 5000;

namespace Xbat {

bool sortStartTime(const DischargeInfo& d1,
                   const DischargeInfo& d2) {
  return d1.startTime_ > d2.startTime_;
}

namespace {

bool ParseDischargeRecord(const std::string& line, DischargeInfo& record) {
  char separator1 = 0;
  char separator2 = 0;
  char separator3 = 0;
  char separator4 = 0;
  std::istringstream input(line);
  if (!(input >> record.group_ >> separator1
              >> record.startTime_ >> separator2
              >> record.stopTime_ >> separator3
              >> record.sustain_ >> separator4
              >> record.disDepth_)) {
    return false;
  }
  input >> std::ws;
  return input.eof() &&
         separator1 == ',' && separator2 == ',' &&
         separator3 == ',' && separator4 == ',' &&
         record.group_ >= 0 && record.group_ < XBAT_MAX_GROUP_NUM &&
         record.startTime_ > 0;
}

}  // namespace

  // int group_;                   //组号
  // int64_t startTime_ = 0;       //告警时间
  // int64_t stopTime_ = 0;        //恢复时间
  // int sustain_ = 0;             //持续时间(S)
  // int disDepth_ = 0;

DischargeInfo::DischargeInfo(const char* buf, int& index) {
  group_ = buf[index++];
  memcpy(&startTime_, buf + index, sizeof(int64_t));
  index += sizeof(int64_t);
  memcpy(&stopTime_, buf + index, sizeof(int64_t));
  index += sizeof(int64_t);
  memcpy(&sustain_, buf + index, sizeof(int));
  index += sizeof(int);
  memcpy(&disDepth_, buf + index, sizeof(int));
  index += sizeof(int);
}

int DischargeInfo::InfoToChar(char* buf) {
  int index = 0;
  buf[index++] = group_;
  memcpy(buf + index, &startTime_, sizeof(int64_t));
  index += sizeof(int64_t);
  memcpy(buf + index, &stopTime_, sizeof(int64_t));
  index += sizeof(int64_t);
  memcpy(buf + index, &sustain_, sizeof(int));
  index += sizeof(int);
  memcpy(buf + index, &disDepth_, sizeof(int));
  index += sizeof(int);

  return index;
}

int DischargeInfo::size(){
  return 1 + sizeof(int64_t) + sizeof(int64_t) + sizeof(int) + sizeof(int);
}

// DischargeInfo::~DischargeInfo() {}

std::string DischargeInfo::GetKey(){
  auto key = fmt::format("{0}_{1}", group_, startTime_);
  return key;
}

//start del only start
// DischargeManager::DischargeManager() {
//   auto& config = ConfigSystem::GetInstance();

//   saveInterval_ = config.GetDischargeSaveTime();
//   lastSaveTime_ = UtilTime::GetSystemTimeCount();

//   OSFile file;
//   string recordFile = config.GetDischargeFilePath() + "DischargeData";
//   bool f_op = file.OpenNormal(recordFile.c_str(), true);

//   SPDLOG_ERROR(" ++++++ record file 0:{0}  size:{1}  op:{2}",recordFile,file.FileSize(), f_op);

//   if (file.IsOpen() && file.FileSize() > 0) {
//     int dataLen = file.FileSize();
//     char* buf = new char[dataLen];
//     // file.Read(buf_ptr.get(), dataLen);
//     int index = 0;
//     while (index < dataLen) {
//       auto info = DischargeInfo(buf, index);
//       int group = info.group_;
//       if(group >= XBAT_MAX_GROUP_NUM){
//         continue;
//       }
//       discharges_[group].push_back(info);
//       discharges_[group].sort(sortStartTime);
//     }
//     delete []buf;
//   }

//   SPDLOG_ERROR(" ++++++ get discharge size 0:{0}  1:{1}",discharges_[0].size(),discharges_[1].size());

//   file.Close();  //先关闭，后删除文件。其余地方会根据OSFile 析构自动关闭句柄
//   // FileTool::RemoveFile(recordFile.c_str());
//   //启动线程
//   // thread trdWork(&DischargeManager::workLoop, this);
//   // trdWork.detach(); //NOSONAR

// }


DischargeManager::DischargeManager() {
    auto& config = Config::ConfigSystem::GetInstance();
    string file = config.GetDischargeFilePath() + "DischargeData.csv";
    if(!FileTool::FileExists(file.c_str())){
        return;
    }

    std::ifstream input(file);
    if (!input.is_open()) {
      SPDLOG_ERROR("open discharge record failed: {0}", file);
      return;
    }

    std::string line;
    std::getline(input, line);  // CSV header
    std::size_t invalidCount = 0;
    bool trimmed = false;
    while (std::getline(input, line)) {
      DischargeInfo record;
      if (!ParseDischargeRecord(line, record)) {
        ++invalidCount;
        continue;
      }
      discharges_[record.group_].push_back(std::move(record));  // NOSONAR
      ++recordCount_;
      ++persistedRecordCount_;
      trimmed = TrimRecords() || trimmed;
    }
    input.close();

    SPDLOG_INFO("load discharge records retained:{0} file_rows:{1} invalid:{2}",
                recordCount_, persistedRecordCount_, invalidCount);
    if (trimmed || invalidCount > 0) {
      RewriteRecords(file);
    }
}

DischargeManager& DischargeManager::GetInstance() {
  static DischargeManager inst;
  return inst;
}

int DischargeManager::dischargeStart( const DischargeInfo& dInfo){
    std::unique_lock<mutex> lk(mtx_);
    return 0;
}

int DischargeManager::dischargeStart( int group, int depth){
  if(group < 0 || group >= XBAT_MAX_GROUP_NUM){
    return -1;
  }
  std::unique_lock<mutex> lk(mtx_);
  if (!discharges_[group].empty() &&
      discharges_[group].back().stopTime_ == 0) {
    discharges_[group].back().disDepth_ = depth;
    SPDLOG_WARN("ignore duplicate discharge start gno:{0}", group);
    return 1;
  }
  discharges_[group].push_back(DischargeInfo(group, UtilTime::GetSystemTimeCount(), 0,depth));
  ++recordCount_;
  TrimRecords();
  // discharges_[group].sort(sortStartTime);
  lastSaveTime_ = 0;
  SPDLOG_INFO(" ++++++ discharge start gno:{0}  size:{1}",group, discharges_[group].size());
  return 0;
}

int DischargeManager::dischargeUpdate( int group, int64_t stopT, int depth){
  if(group < 0 || group >= XBAT_MAX_GROUP_NUM){
    return -1;
  }
  std::unique_lock<mutex> lk(mtx_);
  if(discharges_[group].empty()){
    return -2;
  }
  SPDLOG_INFO(" ++++++ discharge stop gno:{0}  size:{1} depth:{2} stopT:{3}",group, discharges_[group].size(), depth, stopT);

  discharges_[group].back().disDepth_ = depth;
  if(0 != stopT){
    if (discharges_[group].back().stopTime_ != 0) {
      SPDLOG_WARN("ignore duplicate discharge stop gno:{0} start:{1} old_stop:{2} new_stop:{3}",
                  group, discharges_[group].back().startTime_,
                  discharges_[group].back().stopTime_, stopT);
      return -3;
    }
    if (stopT < discharges_[group].back().startTime_) {
      SPDLOG_WARN("ignore invalid discharge stop gno:{0} start:{1} stop:{2}",
                  group, discharges_[group].back().startTime_, stopT);
      return -4;
    }
    discharges_[group].back().stopTime_ = stopT;
    discharges_[group].back().sustain_ = stopT - discharges_[group].back().startTime_;
    SaveRecord(discharges_[group].back());
  }
  lastSaveTime_ = 0;
  //at(key) return ref
  return 0;
}

bool DischargeManager::hasHalfDischarge(int group){
  if(group >= XBAT_MAX_GROUP_NUM){
    return false;
  }
  std::unique_lock<mutex> lk(mtx_);
  if(discharges_[group].empty()){
    return false;
  }

  if(0 == discharges_[group].back().stopTime_){
    return true;
  }
  return false;
}


std::list<DischargeInfo> DischargeManager::GetAll(int group){
  std::list<DischargeInfo> ret;
  return ret;
}

std::list<DischargeInfo> DischargeManager::GetDischarge(int group, int size, int num){
  std::list<DischargeInfo> ret;
  if(group >= XBAT_MAX_GROUP_NUM){
    return ret;
  }
  std::unique_lock<mutex> lk(mtx_);
  if(discharges_[group].empty()){
    return ret;
  }

  int iCount = 0;
  int start = (num - 1) * size;
  int end = num * size;
  for (auto &item : discharges_[group]) {
    iCount++;
    if (iCount <= start || iCount > end) {
      continue;
    }
    ret.push_back(item);
  }
  return ret;
}

std::list<DischargeInfo> DischargeManager::GetHistory(int group, int sTime, int eTime, int size, int num){
  std::list<DischargeInfo> ret;
  std::list<DischargeInfo> store;
  if(group >= XBAT_MAX_GROUP_NUM){
    return ret;
  }
  std::unique_lock<mutex> lk(mtx_);
  if(discharges_[group].empty()){
    return ret;
  }

  //find time first
  for (auto &item : discharges_[group]) {
      if ((sTime > 0 && item.startTime_ < sTime) ||
          (eTime > 0 && item.stopTime_ > eTime)) {
        continue;
      }
    store.push_back(item);
  }

  int iCount = 0;
  int start = (num - 1) * size;
  int end = num * size;
  for (auto &item : store) {
    iCount++;
    if (iCount <= start || iCount > end) {
      continue;
    }
    ret.push_back(item);
  }
  return ret;
}


    // int start = (page - 1) * size;
    // int end = page * size;
    // int total = 0;
    // for(auto& f : files){
    //     string f_path =r_path + f;
    //     csv::CSVReader reader(f_path);
    //     // SPDLOG_DEBUG(" +++ bytes order module:{0}", reader.utf8_bom());
    //     for(auto& row : reader) {
    //         S_OpLog olog;
    //         olog.time = row["time"].get<std::string>();

    //         if(olog.time < time_begin || olog.time > time_end){
    //             continue;
    //         }
    //         total += 1;
    //         count_pass += 1;
    //         // if (count_pass < start || count_pass >= end) {
    //         //     continue;
    //         // }

    //         if (count_pass < start+1 || count_pass > end) {
    //             continue;
    //         }

json DischargeManager::GetJson(int group, int size, int num, int64_t sTime, int64_t eTime){
  json js;
  json jsList = json::array();
  js["list"] = jsList;
  js["total"] = 0;

  std::list<DischargeInfo> ret;
  if(group >= XBAT_MAX_GROUP_NUM){
    return js;
  }
  std::unique_lock<mutex> lk(mtx_);
  if(discharges_[group].empty()){
    return js;
  }

  int total =0;
  int c_pass = 0;
  int index = 0;
  int start = (num - 1) * size;
  int end = num * size;
  // if(eTime > sTime){
  //   for (auto &item : discharges_[group]) {
  //     if ((sTime > 0 && item.stopTime_ < sTime) ||
  //         (eTime > 0 && item.startTime_ > eTime)) {
  //       continue;
  //     }
  //     total += 1;
  //     c_pass += 1;
  //     if (c_pass < start +1 || c_pass > end) {
  //       continue;
  //     }
  //     json js;
  //     js["id"] = index++;
  //     js["group"] = item.group_;
  //     js["start_time"] = item.startTime_;
  //     js["stop_time"] = item.stopTime_;
  //     js["sustain"] = item.sustain_;
  //     js["depth"] = item.disDepth_;
  //     jsList.push_back(js);
  //   }
  // }
  if((sTime > 0) && (eTime > sTime)){
    for (auto &item : discharges_[group]) {
      if ((item.stopTime_ < sTime) || (item.stopTime_ > eTime) ||
          (item.startTime_ < sTime) || (item.startTime_ > eTime)) {
        continue;
      }
      total += 1;
      c_pass += 1;
      if (c_pass < start +1 || c_pass > end) {
        continue;
      }
      json js;
      js["id"] = index++;
      js["group"] = item.group_;
      js["start_time"] = item.startTime_;
      js["stop_time"] = item.stopTime_;
      js["sustain"] = item.sustain_;
      js["depth"] = item.disDepth_;
      jsList.push_back(js);
    }
  }
  js["list"] = jsList;
  js["total"] = total;
  return js;
}

int DischargeManager::DelDischarge(int group, int64_t sTime){  

  if(group >= XBAT_MAX_GROUP_NUM){
    return -1;
  }
  std::unique_lock<mutex> lk(mtx_);
  if(discharges_[group].empty()){
    return -2;
  }

  for(auto iter = discharges_[group].begin(); iter != discharges_[group].end(); iter++){
    if(sTime == iter->startTime_){
      discharges_[group].erase(iter);
      if (recordCount_ > 0) {
        --recordCount_;
      }
      lastSaveTime_ = 0;
      break;
    }
  }
  return 0;
}

void DischargeManager::SaveRecord(DischargeInfo &item) {
    bool hd = false;
    auto& cfg = Config::ConfigSystem::GetInstance();
    string file = cfg.GetDischargeFilePath();

    if (!FileTool::PathExists(file.c_str())) {
        FileTool::MakeParentPath(file.c_str());
    }
    file += "DischargeData.csv";
    if(!FileTool::FileExists(file.c_str())){
      hd = true;
    }
    std::ofstream outfile(file.c_str(),ios::out | ios::app);
    if (!outfile.is_open()) {
      SPDLOG_ERROR("open discharge record for append failed: {0}", file);
      return;
    }
    {
      auto writter = csv::make_csv_writer(outfile);
      if(hd)
      {
        writter << std::vector<std::string>({COL_GROUP, COL_TM_START, COL_TM_END, COL_TM_LEN, COL_DEPTH});
      }
      writter << std::make_tuple(item.group_, item.startTime_, item.stopTime_, item.sustain_,item.disDepth_);
    }
    outfile.flush();
    if (!outfile.good()) {
      SPDLOG_ERROR("append discharge record failed: {0}", file);
      return;
    }
    outfile.close();

    ++persistedRecordCount_;
    if (persistedRecordCount_ > MAX_DISCHARGE_RECORDS + DISCHARGE_COMPACT_MARGIN) {
      RewriteRecords(file);
    }
}

bool DischargeManager::TrimRecords() {
  bool trimmed = false;
  while (recordCount_ > MAX_DISCHARGE_RECORDS) {
    int oldestGroup = -1;
    int64_t oldestStart = std::numeric_limits<int64_t>::max();
    for (int group = 0; group < XBAT_MAX_GROUP_NUM; ++group) {
      if (discharges_[group].empty()) {
        continue;
      }
      const auto& record = discharges_[group].front();
      if (record.stopTime_ == 0) {
        continue;
      }
      if (record.startTime_ < oldestStart) {
        oldestStart = record.startTime_;
        oldestGroup = group;
      }
    }
    if (oldestGroup < 0) {
      break;
    }
    discharges_[oldestGroup].pop_front();
    --recordCount_;
    trimmed = true;
  }
  return trimmed;
}

bool DischargeManager::RewriteRecords(const std::string& file) {
  const std::string tempFile = file + ".tmp";
  std::ofstream outfile(tempFile, ios::out | ios::trunc);
  if (!outfile.is_open()) {
    SPDLOG_ERROR("open discharge compact file failed: {0}", tempFile);
    return false;
  }

  std::size_t written = 0;
  {
    auto writter = csv::make_csv_writer(outfile);
    writter << std::vector<std::string>({COL_GROUP, COL_TM_START, COL_TM_END, COL_TM_LEN, COL_DEPTH});
    for (int group = 0; group < XBAT_MAX_GROUP_NUM; ++group) {
      for (const auto& item : discharges_[group]) {
        if (item.stopTime_ == 0) {
          continue;
        }
        writter << std::make_tuple(item.group_, item.startTime_, item.stopTime_,
                                   item.sustain_, item.disDepth_);
        ++written;
      }
    }
  }
  outfile.flush();
  const bool writeOk = outfile.good();
  outfile.close();
  if (!writeOk) {
    std::remove(tempFile.c_str());
    SPDLOG_ERROR("write discharge compact file failed: {0}", tempFile);
    return false;
  }
  if (std::rename(tempFile.c_str(), file.c_str()) != 0) {
    std::remove(tempFile.c_str());
    SPDLOG_ERROR("replace discharge record failed temp:{0} file:{1}", tempFile, file);
    return false;
  }

  persistedRecordCount_ = written;
  SPDLOG_INFO("compact discharge records retained:{0}", persistedRecordCount_);
  return true;
}


void DischargeManager::workLoop() {
  std::this_thread::sleep_for(2000ms);
  while (true) {
    std::this_thread::sleep_for(500ms);
    //定时将告警存储到文件
    if (UtilTime::GetSystemTimeCount() - lastSaveTime_ > saveInterval_) {
      lastSaveTime_ = UtilTime::GetSystemTimeCount();
      int len = 0;
      int dis_count = 0;

      for(int i=0 ; i< XBAT_MAX_GROUP_NUM; i++){
        dis_count += discharges_[i].size();
      }
      std::unique_ptr<char[]> buf_ptr(new char[DischargeInfo::size() * dis_count + 1]);
      char* buf = buf_ptr.get();

      for(int i=0 ; i< XBAT_MAX_GROUP_NUM; i++){
        for( auto &item : discharges_[i]){
          len += item.InfoToChar(buf + len);
        }
      }

      auto& cfg = ConfigSystem::GetInstance();
      string file = cfg.GetDischargeFilePath();
      if (!FileTool::PathExists(file.c_str())) {
        FileTool::MakeParentPath(file.c_str());
      }
      file += "DischargeData";
      fstream out(file, ios::out | ios::binary);
      if (out.is_open()) {
        out.write(buf, len);
        out.close();
      }
    }
  }
}


}  // namespace Xbat
