#pragma once

#include <string>
#include <list>
#include <map>
#include <mutex>
#include <memory>
#include <utility>
#include <cinatra/nlohmann_json.hpp>

namespace Xbat {

class InstDataUnit {
public:
    int group_;
    int time_;
    std::list<float> data_;
};

class HistoryDataManager {
public:
    static HistoryDataManager &GetInstance();

private:
    HistoryDataManager();

    // ~HistoryDataManager();

    HistoryDataManager(const HistoryDataManager &) = delete;

    HistoryDataManager &operator=(const HistoryDataManager &) = delete;

    void compressLoop();

    void CompressData();
    void DeleteFilesOutdate();

    bool ScanDir(int startTime, int endTime, std::list<std::string>& files);
public:
    bool InsertData(std::shared_ptr<InstDataUnit> data); //添加数据
    std::string SearchRecData(int startTime, int endTime, int dataType, std::list<std::pair<int, int>> &spotList);//获取数据
    bool SearchRecData(int startTime, int endTime, int dataType, std::list<std::pair<int, int>> &spotList, std::map<int, std::map<int, float>> &dataMap);//获取数据(组数据)
    void RealoadParam();

private:

    bool ThreadRun_;
    std::string FilePath_;
    int StorageTime_;//存储数据周期
    int StorageDays_;//存储数据天数

    int BuffLen_ = 1024*64;
    char* NormalBuf_;

    std::list<std::shared_ptr<InstDataUnit>> DataList_;
    std::mutex listDataMt_;

};
}

