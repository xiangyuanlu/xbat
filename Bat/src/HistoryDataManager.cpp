#include "HistoryDataManager.h"
#include <ConfigSystem.h>
#include <thread>
#include <sys/stat.h>
#include <unistd.h>
#include <spdlog/spdlog.h>
#include <UtilFile.h>
#include <dirent.h>
#include <UtilTime.h>
#include <Exec.h>
#include <XbatDefine.h>

using std::string;
using Xbat::Util::UtilTime;
using Xbat::Util::OSFile;
using namespace nlohmann;

namespace Xbat {

HistoryDataManager::HistoryDataManager() {
    //获取数据存储文件路径
    auto &config = Config::ConfigSystem::GetInstance();
    FilePath_ = config.GetHistoryFilePath();
    StorageTime_ = config.GetHisStorageTime();
    // StorageTime_ = 30;
    StorageDays_ = config.GetHisStorageDays();
    if (access(FilePath_.c_str(), F_OK) != 0) {
        mkdir(FilePath_.c_str(), S_IRWXU | S_IRWXG | S_IRWXO);
    }

    // BuffLen_ = 1024*64;

    // NormalBuf_ = new char[BuffLen_];

    //创建缓存处理线程，定时将缓存数据刷入页信息中
    ThreadRun_ = true;
    thread taskThread(&HistoryDataManager::compressLoop, this);
    taskThread.detach();    //NOSONAR
    return;
}

void HistoryDataManager::RealoadParam(){
    FilePath_ = Config::ConfigSystem::GetInstance().GetHistoryFilePath();
    if (access(FilePath_.c_str(), F_OK) != 0) {
        mkdir(FilePath_.c_str(), S_IRWXU | S_IRWXG | S_IRWXO);
    }
}


HistoryDataManager &HistoryDataManager::GetInstance() {
    static HistoryDataManager mng;  //NOSONAR
    return mng;
}

bool HistoryDataManager::InsertData(std::shared_ptr<Xbat::InstDataUnit> data) {
    std::unique_lock<mutex> lk(listDataMt_);//NOSONAR
    DataList_.push_back(data);
    return true;
}

void HistoryDataManager::compressLoop() {
    while (ThreadRun_) {
       this_thread::sleep_for(chrono::seconds(StorageTime_));
        CompressData();
        DeleteFilesOutdate();
    }
}

//文件存储格式：组号（1byte）+数据长度（2byte）+时间（4byte）+
// 数据（组电压+组电流+电池1电压+电池1温度+电池1内阻+.....+电池n电压+电池n温度+电池n内阻）
void HistoryDataManager::CompressData() {
    if (DataList_.empty()) {
        return;
    }

    auto saveFile = [=] (int date, int len) {
        string filePath = FilePath_ + "/" + to_string(date);
        OSFile compress_file;
        if (access(filePath.c_str(), F_OK) != 0) {
            compress_file.OpenNew(filePath.c_str());
            compress_file.Write(NormalBuf_, len);
        } else {
            compress_file.OpenAdd( filePath.c_str());
            compress_file.Write(NormalBuf_, len);
        }
        compress_file.Sync();
        compress_file.Close();
        SPDLOG_DEBUG("Save data, date:{0} len:{1}", date, len);
    };
    std::unique_ptr<char[]> buf_ptr(new char[BuffLen_]);
    NormalBuf_ = buf_ptr.get();
    SPDLOG_DEBUG("Save history data start");
    memset(NormalBuf_, 0, BuffLen_);
    int index = 0;
    int date_code = 0;
    int SecondsPerDay = 24*60*60;
    while (!DataList_.empty()) {
        unsigned short dLen;
        shared_ptr<InstDataUnit> data;
        {
            std::unique_lock<mutex> lk(listDataMt_);
            data = DataList_.front();
            dLen = data->data_.size()*sizeof(float);
            int len = index + 1 + sizeof(unsigned short) + sizeof(int) + dLen;
            int dc = data->time_ / SecondsPerDay;
            if (date_code == 0) {
                date_code = dc;
            }
            if (len >= BuffLen_ || date_code != dc) {//长度超出buff大小或跨天，将文件写入
                //write file
                saveFile(date_code, index);

                index = 0;
                date_code = dc;
                memset(NormalBuf_, 0, BuffLen_);
            }
            DataList_.pop_front();
        }

        NormalBuf_[index++] = (unsigned char) data->group_;

        memcpy(NormalBuf_+index, &dLen, sizeof(unsigned short));
        index += sizeof(unsigned short);

        memcpy(NormalBuf_+index, &(data->time_), sizeof(int));
        index += sizeof(int);

        for (auto f : data->data_) {
            memcpy(NormalBuf_+index, &f, sizeof(float));
            index += sizeof(float);
        }
    }

    //write file
    if (date_code != 0 && index != 0) {
        saveFile(date_code, index);
    }

    SPDLOG_DEBUG("Save history data end");
}

string HistoryDataManager::SearchRecData(int startTime, int endTime, int dataType, std::list<std::pair<int, int>> &spotList) {
    SPDLOG_DEBUG("SearchRecData start");
    string jsonStr = R"({"error_code":"00","error_msg":"Succeed","data":{")";
    if (dataType <= 1) {
        jsonStr += R"(group_list":[)";
    } else {
        jsonStr += R"(bat_list":[)";
    }
    list<string> file_paths;
    ScanDir(startTime, endTime, file_paths);
    if (file_paths.empty()) {
        SPDLOG_DEBUG("cannot found any history file");
        jsonStr += R"(]}})";
        return jsonStr;
    }

    bool addComma = false;
    for (string &filepath : file_paths) {
        OSFile osFile;
        if (!osFile.OpenNormal(filepath.c_str(), true)) {
            SPDLOG_ERROR("history file open error. {0}", filepath.c_str());
            continue;
        }
        int file_size = osFile.FileSize();
        if (file_size <= 7 || file_size > 10*1024*1024) {
            SPDLOG_ERROR("history file size error. {0}", file_size);
            continue;
        }

        char *pFileBase = new char[file_size];
        if (!(osFile.Read(pFileBase, file_size))) {
            SPDLOG_ERROR("Read error.path:{0} size:{1}", filepath.c_str(), file_size);
            delete []pFileBase;
            continue;
        }

        int file_offset = 0;
        int maxLen = (255*3 + 2) * sizeof(float);
        while (file_offset < file_size) {
            char cg = pFileBase[file_offset++];//组号
            int groupId = cg;//组号
            string groupStr = to_string(groupId);
            unsigned short dLen;//数据长度，组电压+组电流+所有电池节（内阻+温度+电压）的数据长度
            memcpy(&dLen, pFileBase + file_offset, sizeof(unsigned short));
            file_offset += sizeof(unsigned short);

            int time;//数据记录时间
            memcpy(&time, pFileBase + file_offset, sizeof(int));
            file_offset += sizeof(int);
            string timeStr = to_string(time);

            if (dLen > maxLen) {
                SPDLOG_ERROR("File data error.path:{0} dLen:{1}", filepath.c_str(), dLen);
                break;
            }

            if (time > endTime || time < startTime) {
                file_offset += dLen;
                continue;
            }

            for (auto &p : spotList) {
                if (groupId == p.first) {
                    string str = "";
                    switch (dataType) {
                        case 0://组电压
                        {
                            float value;
                            memcpy(&value, pFileBase + file_offset, sizeof(float));
                            if(value <= ERROR_DATA_VALUE){
                                    break;
                            }
                            str = "\""  + groupStr + "|" + fmt::format("{:.{}f}", value, 3);
                            break;
                        }
                        case 1://组电流
                        {
                            float value;
                            int offset = file_offset + sizeof(float);
                            memcpy(&value, pFileBase + offset, sizeof(float));
                            if(value <= ERROR_DATA_VALUE){
                                    break;
                            }
                            str = "\"" + groupStr + "|" + fmt::format("{:.{}f}", value, 2);
                            break;
                        }
                        case 2://电压
                        {
                            if (sizeof(float) * (2 + (p.second - 1) * 3) < dLen) {
                                float value;
                                int offset = file_offset + sizeof(float) * (2 + (p.second - 1) * 3);
                                memcpy(&value, pFileBase + offset, sizeof(float));
                                if(value <= ERROR_DATA_VALUE){
                                    break;
                                }
                                str = "\"" + groupStr + "|" + to_string(p.second) + "|";
                                str += fmt::format("{:.{}f}", value, 3);
                            }
                            break;
                        }
                        case 3://内阻
                        {
                            if (sizeof(float) * (4 + (p.second - 1) * 3) < dLen) {
                                float value;
                                int offset = file_offset + sizeof(float) * (4 + (p.second - 1) * 3);
                                memcpy(&value, pFileBase + offset, sizeof(float));
                                if(value <= ERROR_DATA_VALUE){
                                    break;
                                }
                                str = "\"" + groupStr + "|" + to_string(p.second) + "|";
                                str += fmt::format("{:.{}f}", value, 2);
                            }
                            break;
                        }
                        case 4://温度
                        {
                            if (sizeof(float) * (3 + (p.second - 1) * 3) < dLen) {
                                float value;
                                int offset = file_offset + sizeof(float) * (3 + (p.second - 1) * 3);
                                memcpy(&value, pFileBase + offset, sizeof(float));
                                if(value <= ERROR_DATA_VALUE){
                                    break;
                                }
                                str = "\"" + groupStr + "|" + to_string(p.second) + "|";
                                str += fmt::format("{:.{}f}", value, 1);
                            }
                            break;
                        }
                        default:
                            SPDLOG_ERROR("dataType error,{0}", dataType);
                            break;
                    }

                    if (str.size() > 0) {
                        str += "|" + timeStr + "\"";
                        if (addComma) {
                            jsonStr += ",";
                        } else {
                            addComma = true;
                        }

                        jsonStr += str;
                    }
                }
            }
            file_offset += dLen;
        }
        delete []pFileBase;
    }
    jsonStr += R"(]}})";
    SPDLOG_DEBUG("SearchRecData end");
    return jsonStr;
}

bool HistoryDataManager::SearchRecData(int startTime, int endTime, int dataType, std::list<std::pair<int, int>> &spotList,
                                       map<int, map<int, float>> &dataMap) {
    SPDLOG_DEBUG("SearchRecData start");
    list<string> file_paths;
    ScanDir(startTime, endTime, file_paths);
    if (file_paths.empty()) {
        SPDLOG_DEBUG("cannot found any history file");
        return true;
    }

    auto AddGroupData = [&] (int group, int time, float value) {
        for (auto &d : dataMap) {
            if (d.first == time ) {
                d.second.insert(make_pair(group, value));
                return;
            }
        }
        std::map<int, float> tmap;
        tmap[group] = value;
        dataMap[time] = tmap;
    };

    auto AddBatData = [&] (int group, int bat, int time, float value) {
        int id = (group << 16) | bat;
        for (auto &d : dataMap) {
            if (d.first == time ) {
                d.second.insert(make_pair(id, value));
                return;
            }
        }
        std::map<int, float> tmap;
        tmap[id] = value;
        dataMap[time] = tmap;
    };

    for (string &filepath : file_paths) {
        OSFile osFile;
        if (!osFile.OpenNormal(filepath.c_str(), true)) {
            SPDLOG_ERROR("history file open error. {0}", filepath.c_str());
            continue;
        }
        int file_size = osFile.FileSize();
        if (file_size <= 7 || file_size > 10*1024*1024) {
            SPDLOG_ERROR("history file size error. {0}", file_size);
            continue;
        }

        char *pFileBase = new char[file_size];
        if (!(osFile.Read(pFileBase, file_size))) {
            SPDLOG_ERROR("Read error.path:{0} size:{1}", filepath.c_str(), file_size);
            delete []pFileBase;
            continue;
        }

        int file_offset = 0;
        int maxLen = (255*3 + 2) * sizeof(float);
        while (file_offset < file_size) {
            char cg = pFileBase[file_offset++];//组号
            int ig = cg;//组号
            unsigned short dLen;//数据长度，组电压+组电流+所有电池节（内阻+温度+电压）的数据长度
            memcpy(&dLen, pFileBase + file_offset, sizeof(unsigned short));
            file_offset += sizeof(unsigned short);

            int time;//数据记录时间
            memcpy(&time, pFileBase + file_offset, sizeof(int));
            file_offset += sizeof(int);

            if (dLen > maxLen) {
                SPDLOG_ERROR("File data error.path:{0} dLen:{1}", filepath.c_str(), dLen);
                break;
            }

            if (time > endTime || time < startTime) {
                file_offset += dLen;
                continue;
            }

            for (auto &p : spotList) {
                if (ig == p.first) {
                    switch (dataType) {
                        case 0://组电压
                        {
                            float value;
                            memcpy(&value, pFileBase + file_offset, sizeof(float));
                            AddGroupData(ig, time, value);
                            break;
                        }
                        case 1://组电流
                        {
                            float value;
                            int offset = file_offset + sizeof(float);
                            memcpy(&value, pFileBase + offset, sizeof(float));
                            AddGroupData(ig, time, value);
                            break;
                        }
                        case 2://电压
                        {
                            if (sizeof(float) * (2 + (p.second - 1) * 3) < dLen) {
                                float value;
                                int offset = file_offset + sizeof(float) * (2 + (p.second - 1) * 3);
                                memcpy(&value, pFileBase + offset, sizeof(float));
                                AddBatData(ig, p.second, time, value);
                            }
                            break;
                        }
                        case 3://内阻
                        {
                            if (sizeof(float) * (4 + (p.second - 1) * 3) < dLen) {
                                float value;
                                int offset = file_offset + sizeof(float) * (4 + (p.second - 1) * 3);
                                memcpy(&value, pFileBase + offset, sizeof(float));
                                AddBatData(ig, p.second, time, value);
                            }
                            break;
                        }
                        case 4://温度
                        {
                            if (sizeof(float) * (3 + (p.second - 1) * 3) < dLen) {
                                float value;
                                int offset = file_offset + sizeof(float) * (3 + (p.second - 1) * 3);
                                memcpy(&value, pFileBase + offset, sizeof(float));
                                AddBatData(ig, p.second, time, value);
                            }
                            break;
                        }
                        default:
                            SPDLOG_ERROR("dataType error,{0}", dataType);
                            break;
                    }
                }
            }
            file_offset += dLen;
        }
        delete []pFileBase;
    }

    SPDLOG_DEBUG("SearchRecData end");
    return true;
}


bool HistoryDataManager::ScanDir(int startTime, int endTime, std::list<std::string> &files) {
    struct stat s;
    SPDLOG_ERROR("storage_test path:{0}", FilePath_);
    lstat(FilePath_.c_str(),&s);
    if(!S_ISDIR(s.st_mode)){
        SPDLOG_ERROR("Path is not dir, path={0}", FilePath_.c_str());
        return false;
    }

    int SecondsPerDay = 24*60*60;
    int start_date = startTime / SecondsPerDay;
    int end_date = endTime / SecondsPerDay;

    struct dirent *filename;
    DIR *dir;
    dir=opendir(FilePath_.c_str());
    if(NULL==dir){
        SPDLOG_ERROR("Path open fail, path={0}", FilePath_.c_str());
        return false;
    }

    vector <string> file_paths;
    while((filename=readdir(dir))!=NULL){
        if(strcmp(filename->d_name,".")==0 || strcmp(filename->d_name,"..")==0){
            continue;
        }

        string strFile = FilePath_ + "/" + filename->d_name;
        if (startTime < 0) {
            files.push_back(strFile);
        } else {
            int sp = strFile.rfind("/");
            string temp = strFile.substr(sp + 1, strFile.size() - sp - 1);
            int date = atoi(temp.c_str());
            if (date >= start_date && date <= end_date) {
                files.push_back(strFile);
            }
        }
    }
    closedir(dir);
    return true;
}

void HistoryDataManager::DeleteFilesOutdate() {
    uint32_t curDay = static_cast<int32_t>(UtilTime::GetSystemTimeCount() / (24*60*60));

    list<string> sub_dirs;
    ScanDir(-1, -1, sub_dirs);
    for (string &sub_dir : sub_dirs) {
        int sp = sub_dir.rfind("/");
        string temp = sub_dir.substr(sp + 1);
        int dateCode = atoi(temp.c_str());
        if (curDay < dateCode || curDay - dateCode > StorageDays_) {
            remove(sub_dir.c_str());
            SPDLOG_ERROR("Remove history file. curDay:{0} dateCode:{1} {2}", curDay, dateCode, sub_dir.c_str());
        }
    }

    //判断当前存储路径下，空间占用是否达到90%，如果达到了则删除旧的记录
    string cmd = "df " + FilePath_ + " | grep / | awk '{print $5}'";
    string result = Util::Exec::Run(cmd);
    auto index = result.find("%");
    if (index != string::npos) {
        int per = atoi(result.substr(0, index).c_str());
        if (per > 90) {
            sub_dirs.clear();
            ScanDir(-1, -1, sub_dirs);
            for (auto const &sub_dir : sub_dirs) {
                remove(sub_dir.c_str());
                SPDLOG_INFO("Remove history file.{0}", sub_dir.c_str());
                // break;
            }
        }
    }
}

}
