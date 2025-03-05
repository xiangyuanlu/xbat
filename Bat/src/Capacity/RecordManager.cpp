#include "Capacity/RecordManager.h"
#include <ConfigSystem.h>
#include <UtilFile.h>
#include <spdlog/spdlog.h>
#include <thread>
#include <unistd.h>
#include "csv.hpp"
#include "Capacity/CapacityCheck.h"
#include <OpenXLSX.hpp>
#include <UtilTime.h>
#include <stdlib.h>
#include <GroupManager.h>
#include <dirent.h>

//   int group;
//   int64_t tm_start = 0;
//   int64_t tm_end = 0;
//   uint32_t tm_len = 0;
//   uint32_t volume = 0;
//   uint32_t ip = 0;
//   float v_group_stop = 0.0f;
//   float v_bat_min_stop = 0.0f;
//   uint8_t reason = 0;
//   string r_str;
//   CheckParam param;
// };


static const std::string COL_GROUP = "group";
static const std::string COL_TM_START = "tm_start";
static const std::string COL_TM_END = "tm_end";
static const std::string COL_TM_LEN = "tm_len";
static const std::string COL_VOLUME = "volume";
static const std::string COL_IP = "ip";
static const std::string COL_V_G_STOP = "v_group_stop";
static const std::string COL_V_B_STOP = "v_bat_stop";
static const std::string COL_REASON = "stop_reason";
static const std::string COL_PARAM_I = "param_i";
static const std::string COL_PARAM_VOL = "param_vol";
static const std::string COL_PARAM_V_G = "param_v_group";
static const std::string COL_PARAM_V_B = "param_v_bat";
static const std::string COL_PARAM_TEMP = "param_temp_bat";
static const std::string COL_PARAM_TM = "param_tm";

// static const std::string COL_V_GROUP = "组电压(V)";
// static const std::string COL_V_BUS = "母线电压(V)";
// static const std::string COL_TIME = "时间";

static const std::string COL_V_GROUP = "v_group";
static const std::string COL_V_BUS = "v_bus";
static const std::string COL_TIME = "time";

static const std::string COL_INDEX = "no";
static const std::string COL_V_BAT = "v_bat";

static const std::string SHEET_CAP_DETAIL = "Record";
// static const std::string SHEET_GROUP_DATA = "电池组数据";
static const std::string SHEET_GROUP_DATA = "Group";
static const std::string SHEET_BAT_DATA = "Bat";

using namespace Xbat::Util;
using namespace OpenXLSX;

namespace Xbat {
namespace Capacity {

bool sortStartTime(std::shared_ptr<Record> d1,
                   std::shared_ptr<Record> d2) {
  return d1->tm_start > d2->tm_start;
}

Record::Record(const char* buf, int& index){
  group = buf[index++];
  memcpy(&tm_start, buf + index, sizeof(int64_t));
  index += sizeof(int64_t);
  memcpy(&tm_end, buf + index, sizeof(int64_t));
  index += sizeof(int64_t);
  memcpy(&tm_len, buf + index, sizeof(uint32_t));
  index += sizeof(uint32_t);
  memcpy(&volume, buf + index, sizeof(uint32_t));
  index += sizeof(uint32_t);
  memcpy(&ip, buf + index, sizeof(uint32_t));
  index += sizeof(uint32_t);
  memcpy(&v_group_stop, buf + index, sizeof(float));
  index += sizeof(float);
  memcpy(&v_bat_min_stop, buf + index, sizeof(float));
  index += sizeof(float);
  memcpy(&reason, buf + index, sizeof(uint8_t));
  index += 1;
}

int Record::InfoToChar(char* buf) {
  int index = 0;
  buf[index++] = group;
  memcpy(buf + index, &tm_start, sizeof(int64_t));
  index += sizeof(int64_t);
  memcpy(buf + index, &tm_end, sizeof(int64_t));
  index += sizeof(int64_t);
  memcpy(buf + index, &tm_len, sizeof(uint32_t));
  index += sizeof(uint32_t);
  memcpy(buf + index, &volume, sizeof(uint32_t));
  index += sizeof(uint32_t);
  memcpy(buf + index, &ip, sizeof(uint32_t));
  index += sizeof(uint32_t);
  memcpy(buf + index, &v_group_stop, sizeof(float));
  index += sizeof(float);
  memcpy(buf + index, &v_bat_min_stop, sizeof(float));
  index += sizeof(float);
  memcpy(buf + index, &reason, 1);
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

// RecordManager::RecordManager() {
//   auto& config = Config::ConfigSystem::GetInstance();
//   //从文件读取实时告警
//   OSFile file;
//   string recordFile = config.GetCapCheckFilePath() + "CapcheckData";
//   file.OpenNormal(recordFile.c_str(), false);
//   if (file.IsOpen() && file.FileSize() > 0) {
//     int dataLen = file.FileSize();
//     char* buf = new char[dataLen];
//     file.Read(buf, dataLen);
//     int index = 0;
//     while (index < dataLen) {
//       auto rd = make_shared<Record>(buf, index);
//         records_.push_back(rd);
//     }
//     delete buf;
//   }
//   file.Close();
// }

RecordManager::RecordManager() {
    auto& config = Config::ConfigSystem::GetInstance();
    //从文件读取实时告警
    string file = config.GetCapCheckFilePath() + "CapcheckData.csv";
    if(!FileTool::FileExists(file.c_str())){
        return;
    }
    csv::CSVReader reader(file);

    for(auto& row : reader) {
        Record record_tmp;
        if(row[COL_GROUP].is_int()){
            record_tmp.group = row[COL_GROUP].get<int>();
        }
         if(row[COL_TM_START].is_int()){
            record_tmp.tm_start = row[COL_TM_START].get<int>();
        }
        if(row[COL_TM_END].is_int()){
            record_tmp.tm_end = row[COL_TM_END].get<int>();
        }
        if(row[COL_TM_LEN].is_int()){
            record_tmp.tm_len = row[COL_TM_LEN].get<int>();
        }
        if(row[COL_VOLUME].is_int()){
            record_tmp.volume = row[COL_VOLUME].get<int>();
        }
        if(row[COL_IP].is_int()){
            int64_t ip_tmp = row[COL_IP].get<int64_t>();
            record_tmp.ip = (uint32_t)ip_tmp;
        }
        if(row[COL_V_G_STOP].is_float()){
            record_tmp.v_group_stop = row[COL_V_G_STOP].get<float>();
        }
        if(row[COL_V_B_STOP].is_float()){
            record_tmp.v_bat_min_stop = row[COL_V_B_STOP].get<float>();
        }
        if(row[COL_REASON].is_int()){
            record_tmp.reason = row[COL_REASON].get<int>();
        }
        CheckParam param;
        if(row[COL_PARAM_I].is_float()){
            param.i_discharge = row[COL_PARAM_I].get<float>();
        }
        if(row[COL_PARAM_VOL].is_float()){
            param.vol_discharge = row[COL_PARAM_VOL].get<float>();
        }
        if(row[COL_PARAM_V_G].is_float()){
            param.v_group_thr = row[COL_PARAM_V_G].get<float>();
        }
        if(row[COL_PARAM_V_B].is_float()){
            param.v_bat_thr = row[COL_PARAM_V_B].get<float>();
        }
        if(row[COL_PARAM_TEMP].is_float()){
            param.t_bat_thr = row[COL_PARAM_TEMP].get<float>();
        }
        if(row[COL_PARAM_TM].is_float()){
            param.time_discharge = row[COL_PARAM_TM].get<float>();
        }
        memcpy(&record_tmp.param, &param, sizeof(CheckParam));

        auto rd = make_shared<Record>(record_tmp);
        records_.push_back(rd);
    }
}

// int RecordManager::RecordStart(int gno, int64_t tm_s, uint32_t ip){
//     record_.group = gno;
//     record_.tm_start = tm_s;
//     record_.ip = ip;
//     record_.is_legal = true;
//     record_.param = CapacityCheck::GetInstance().GetParam(gno);

//     std::string tm_str = Util::UtilTime::TimestampToString(tm_s,3);
//     rcd_file_ = Config::ConfigSystem::GetInstance().GetCapCheckFilePath() + tm_str + ".xlsx";

//     SPDLOG_INFO("cap_check record file creat:{0}", rcd_file_);

//     XLDocument doc;
//     doc.create(rcd_file_);
//     auto wbk = doc.workbook();
//     wbk.cloneSheet("Sheet1","Record");
//     wbk.cloneSheet("Sheet1","Group");
//     wbk.cloneSheet("Sheet1","Bat");
//     wbk.deleteSheet("Sheet1");
//     doc.save();
//     doc.close();
//     thread thd(&RecordManager::SavePoint, this);
//     thd.detach();
//     return 0;
// }



int RecordManager::RecordStartV1(int gno, int64_t tm_s, uint32_t ip){
    record_.group = gno;
    record_.tm_start = tm_s;
    record_.ip = ip;
    record_.is_legal = true;
    record_.param = CapacityCheck::GetInstance().GetParam(gno);

    std::string tm_str = Util::UtilTime::TimestampToString(tm_s,3);
    rcd_file_ = Config::ConfigSystem::GetInstance().GetCapCheckFilePath() + tm_str + ".xlsx";

    SPDLOG_INFO("cap_check record file creat:{0}", rcd_file_);

    XLDocument doc;
    doc.create(rcd_file_);
    auto wbk = doc.workbook();
    wbk.cloneSheet("Sheet1","Record");
    wbk.cloneSheet("Sheet1","Group");
    wbk.cloneSheet("Sheet1","Bat");
    wbk.deleteSheet("Sheet1");
    doc.save();
    doc.close();
    thread thd(&RecordManager::SavePointV1, this);
    thd.detach();
    return 0;
}

int RecordManager::RecordStart(int gno, int64_t tm_s, uint32_t ip){
    record_.group = gno;
    record_.tm_start = tm_s;
    record_.ip = ip;
    record_.is_legal = true;
    record_.param = CapacityCheck::GetInstance().GetParam(gno);

    std::string tm_str = Util::UtilTime::TimestampToString(tm_s,3);
    rcd_file_ = Config::ConfigSystem::GetInstance().GetCapCheckFilePath() + tm_str + ".xlsx";

    if (FileTool::FileExists(rcd_file_.c_str())) {
        FileTool::RemoveFile(rcd_file_.c_str());
    }
    SPDLOG_INFO("cap_check record file creat:{0}", rcd_file_);

    XLDocument doc;
    doc.create(rcd_file_);
    auto wbk = doc.workbook();
    wbk.cloneSheet("Sheet1",SHEET_CAP_DETAIL);
    wbk.cloneSheet("Sheet1",SHEET_GROUP_DATA);
    wbk.cloneSheet("Sheet1",SHEET_BAT_DATA);
    wbk.deleteSheet("Sheet1");
    doc.save();
    doc.close();
    thread thd(&RecordManager::SavePoint, this);
    thd.detach();
    return 0;
}

int RecordManager::RecordUpdate(uint32_t tm_len, uint32_t vol, float v_group, float v_bat){
    if (BAT_INT_MIN != tm_len){
        record_.tm_len = tm_len / 3600.0;
    }
    record_.volume = vol / 3600.0;
    record_.v_group_stop = v_group;
    record_.v_bat_min_stop = v_bat;
    return 0;
}

// int RecordManager::RecordComplete(int64_t tm_end, uint8_t rson){
//     if(true == record_.is_legal){
//         record_.tm_end = tm_end;
//         record_.reason = rson;
//         auto rd = make_shared<Record>(record_);
//         records_.push_back(rd);
//         SaveRecordXlsx();
//         record_.is_legal =false;
//     }
//     return 0;
// }

int RecordManager::RecordComplete(int64_t tm_end, uint8_t rson){
    if(true == record_.is_legal){
        record_.tm_end = tm_end;
        record_.reason = rson;
        record_.r_str = CapCheckFailedName[rson];
        auto rd = make_shared<Record>(record_);
        records_.push_back(rd);
        SaveRecordXlsx();
        record_.is_legal =false;
    }
    return 0;
}

int RecordManager::RecordCompleteV1(int64_t tm_end, uint8_t rson){
    if(true == record_.is_legal){
        record_.tm_end = tm_end;
        record_.reason = rson;
        auto rd = make_shared<Record>(record_);
        records_.push_back(rd);
        SaveRecordXlsxV1();
        record_.is_legal =false;
    }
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
    auto& cfg = Config::ConfigSystem::GetInstance();
    string file = cfg.GetCapCheckFilePath();

    if (!FileTool::PathExists(file.c_str())) {
        FileTool::MakeParentPath(file.c_str());
    }
    file += "CapcheckData.csv";
    std::ofstream outfile(file.c_str());
    auto writter = csv::make_csv_writer(outfile);
    writter << std::vector<std::string>({COL_GROUP, COL_TM_START, COL_TM_END, COL_TM_LEN, COL_VOLUME, COL_IP,
                COL_V_G_STOP,COL_V_B_STOP,COL_REASON,COL_PARAM_I,COL_PARAM_VOL,
                COL_PARAM_V_G,COL_PARAM_V_B,COL_PARAM_TEMP, COL_PARAM_TM});

    for( auto &item : records_){
        writter << std::make_tuple(item->group, item->tm_start, item->tm_end, item->tm_len,item->volume, (int64_t)item->ip, 
            item->v_group_stop,item->v_bat_min_stop, item->reason,item->param.i_discharge,item->param.vol_discharge,
            item->param.v_group_thr,item->param.v_bat_thr, item->param.t_bat_thr,item->param.time_discharge);
    }
}

void RecordManager::SaveRecordXlsx(){
    //记录开始就要有文件,还要核容过程中的组电压信息
    if (!FileTool::FileExists(rcd_file_.c_str())) {
        SPDLOG_ERROR("record file not exist file:{0}",rcd_file_);
        return;
    }
    SPDLOG_INFO("------ save record to file :{0}",rcd_file_);
    XLDocument doc;
    doc.open(rcd_file_);
    auto wks = doc.workbook().worksheet(SHEET_CAP_DETAIL);
    wks.cell(XLCellReference("A1")).value() = COL_GROUP;
    wks.cell(XLCellReference("B1")).value() = COL_TM_START;
    wks.cell(XLCellReference("C1")).value() = COL_TM_END;
    wks.cell(XLCellReference("D1")).value() = COL_TM_LEN;
    wks.cell(XLCellReference("E1")).value() = COL_VOLUME;
    wks.cell(XLCellReference("F1")).value() = COL_IP;
    wks.cell(XLCellReference("G1")).value() = COL_V_G_STOP;
    wks.cell(XLCellReference("H1")).value() = COL_V_B_STOP;
    wks.cell(XLCellReference("I1")).value() = COL_REASON;
    wks.cell(XLCellReference("J1")).value() = COL_PARAM_I;
    wks.cell(XLCellReference("K1")).value() = COL_PARAM_VOL;
    wks.cell(XLCellReference("L1")).value() = COL_PARAM_V_G;
    wks.cell(XLCellReference("N1")).value() = COL_PARAM_V_B;
    wks.cell(XLCellReference("O1")).value() = COL_PARAM_TEMP;
    wks.cell(XLCellReference("P1")).value() = COL_PARAM_TM;

    wks.row(2).values() = std::vector<double> {record_.group, record_.tm_start, record_.tm_end, record_.tm_len,
        record_.volume, record_.ip, record_.v_group_stop, record_.v_bat_min_stop, record_.reason, record_.param.i_discharge,
        record_.param.vol_discharge,record_.param.v_group_thr,record_.param.v_bat_thr, record_.param.t_bat_thr,
        record_.param.time_discharge};

    wks = doc.workbook().worksheet(SHEET_BAT_DATA);
    wks.cell(XLCellReference("A1")).value() = COL_INDEX;
    wks.cell(XLCellReference("B1")).value() = COL_V_BAT;

    GroupManager& grp_mgr = GroupManager::GetInstance();
    auto group = grp_mgr.GetGroup(record_.group);
    if(nullptr == group){
        doc.save();
        doc.close();
        return;
    }

    int b_size = group->GetBatsSize();
    for(int i = 1; i <= b_size; i++){
        auto bat = group->GetBattery(i);
        if(nullptr != bat){
            auto[vValue_, tValue_, rValue_, lastMeasureTime_, lastMeasureRTime_, rUpdate, tRate_] =
            bat->GetLegalMeasureData();
            // if(vValue_ <= ERROR_DATA_VALUE){
            //     continue;
            // }
            wks.row(i+1).values() = std::vector<double> {i, vValue_};
        }else{
            SPDLOG_ERROR("get bat nullptr group_no:{0}  bat_no:{1}",record_.group, i);
        }
    }

    doc.save();
    doc.close();
}

void RecordManager::SaveRecordXlsxV1(){
    //记录开始就要有文件,还要核容过程中的组电压信息
    if (!FileTool::FileExists(rcd_file_.c_str())) {
        SPDLOG_ERROR("record file not exist file:{0}",rcd_file_);
        return;
    }
    SPDLOG_INFO("------ save record to file :{0}",rcd_file_);
    std::lock_guard<std::mutex> lk(mtx_file_);
    XLDocument doc;
    doc.open(rcd_file_);
    auto wks = doc.workbook().worksheet(SHEET_CAP_DETAIL);
    int row_idx = 1;
    wks.row(row_idx++).values() = std::vector<std::string> {"核容信息"};
    wks.row(row_idx++).values() = std::vector<std::string> {"开始时间",Util::UtilTime::TimestampToString(record_.tm_start,0)};
    wks.row(row_idx++).values() = std::vector<std::string> {"结束时间",Util::UtilTime::TimestampToString(record_.tm_end,0)};
    std::string tmp_str = "蓄电池组" + std::to_string(record_.group + 1);
    wks.row(row_idx++).values() = std::vector<std::string> {"核容设备",tmp_str};
    wks.row(row_idx++).values() = std::vector<std::string> {"终止原因",record_.r_str};
    row_idx++;
    wks.row(row_idx++).values() = std::vector<std::string> {"核容参数"};
    tmp_str = fmt::format("{:.{}f}", record_.param.i_discharge, 3) + "A";
    wks.row(row_idx++).values() = std::vector<std::string> {"放电电流",tmp_str};
    tmp_str = fmt::format("{:.{}f}", record_.param.time_discharge, 3) + "小时";
    wks.row(row_idx++).values() = std::vector<std::string> {"放电时长", tmp_str};
    tmp_str = fmt::format("{:.{}f}", record_.param.vol_discharge, 3) + "Ah";
    wks.row(row_idx++).values() = std::vector<std::string> {"放电容量", tmp_str};
    tmp_str = fmt::format("{:.{}f}", record_.param.v_group_thr, 3) + "V";
    wks.row(row_idx++).values() = std::vector<std::string> {"组终止电压", tmp_str};
    tmp_str = fmt::format("{:.{}f}", record_.param.v_bat_thr, 3) + "V";
    wks.row(row_idx++).values() = std::vector<std::string> {"单体终止电压", tmp_str};
    tmp_str = fmt::format("{:.{}f}", record_.param.t_bat_thr, 3) + "℃";
    wks.row(row_idx++).values() = std::vector<std::string> {"单体温度上限", tmp_str};

    row_idx++;
    wks.row(row_idx++).values() = std::vector<std::string> {"核容数据"};
    tmp_str = fmt::format("{:.{}f}", record_.tm_len, 3) + "小时";
    wks.row(row_idx++).values() = std::vector<std::string> {"放电时长",tmp_str};
    tmp_str = fmt::format("{:.{}f}", record_.volume, 3) + "Ah";
    wks.row(row_idx++).values() = std::vector<std::string> {"已放容量", tmp_str};
    tmp_str = fmt::format("{:.{}f}", record_.v_group_stop, 3) + "V";
    wks.row(row_idx++).values() = std::vector<std::string> {"终止组电压", tmp_str};
    tmp_str = fmt::format("{:.{}f}", record_.v_bat_min_stop, 3) + "V";
    wks.row(row_idx++).values() = std::vector<std::string> {"终止单体电压", tmp_str};

    wks = doc.workbook().worksheet(SHEET_BAT_DATA);
    row_idx = 1;
    wks.row(row_idx++).values() = std::vector<std::string> {"电池编号","终止单体电压(V)"};


    GroupManager& grp_mgr = GroupManager::GetInstance();
    auto group = grp_mgr.GetGroup(record_.group);
    if(nullptr == group){
        doc.save();
        doc.close();
        return;
    }

    int b_size = group->GetBatsSize();
    for(int i = 1; i <= b_size; i++){
        auto bat = group->GetBattery(i);
        if(nullptr != bat){
            auto[vValue_, tValue_, rValue_, lastMeasureTime_, lastMeasureRTime_, rUpdate, tRate_] =
            bat->GetMeasureData();
            std::string id_str = std::to_string(i);
            std::string val_str =fmt::format("{:.{}f}", vValue_, 3);
            wks.row(row_idx++).values() = std::vector<std::string> {id_str,val_str};
        }else{
            SPDLOG_ERROR("get bat nullptr group_no:{0}  bat_no:{1}",record_.group, i);
        }
    }

    doc.save();
    doc.close();
}


// std::list<std::shared_ptr<Record>> RecordManager::GetRecords(int group, int size, int num,const std::string& lg){
//     std::list<std::shared_ptr<Record>> rt;

//     int iCount = 0;
//     int start = (num - 1) * size;
//     int end = num * size;

//     for(auto& item : records_){
//         if(item->group == group){
//             iCount++;
//             if (iCount <= start || iCount > end) {
//                 continue;
//             }
//             rt.push_back(item);
//         }
//     }
//     return rt;
// }


std::list<std::shared_ptr<Record>> RecordManager::GetRecords(int group, int size, int num,const std::string& lg){
    std::list<std::shared_ptr<Record>> rt;
    std::string r_path = Config::ConfigSystem::GetInstance().GetCapCheckFilePath();
    XLDocument doc;

    std::vector<std::string> files;
    struct dirent *diread;
 
    DIR* dir= opendir(r_path.c_str());
    if(dir != nullptr){
        while((diread = readdir(dir)) != nullptr){
            string f_n = diread->d_name;
            if("xlsx" != f_n.substr(f_n.find_last_of(".")+1)){
                continue;
            }
            files.push_back(diread->d_name);
        }
        closedir(dir);
    }

    for(auto& f : files){
        string f_path =r_path + f;
        if(std::string::npos != f_path.find("export") ){
            continue;
        }
        doc.open(f_path);
        if(false == doc.workbook().worksheetExists(SHEET_CAP_DETAIL)){
            continue;
        }
        auto wks = doc.workbook().worksheet(SHEET_CAP_DETAIL);
        int row_count = wks.rowCount();
        int col_count = wks.columnCount();
        if(row_count <2 || col_count < 15){
            SPDLOG_ERROR("record file:{0} Record is too short", f_path);
            continue;
        }
        Record record_tmp;
        auto cell = wks.cell(2, 1);
        if (OpenXLSX::XLValueType::Empty != cell.value().type()) {
            record_tmp.group = std::stoi(cell.value().getString());
        }
        cell = wks.cell(2, 2);
        if (OpenXLSX::XLValueType::Empty != cell.value().type()) {
            record_tmp.tm_start = std::stoll(cell.value().getString());
        }
        cell = wks.cell(2, 3);
        if (OpenXLSX::XLValueType::Empty != cell.value().type()) {
            record_tmp.tm_end = std::stoll(cell.value().getString());
        }
        cell = wks.cell(2, 4);
        if (OpenXLSX::XLValueType::Empty != cell.value().type()) {
            record_tmp.tm_len = std::stof(cell.value().getString());
        }
        cell = wks.cell(2, 5);
        if (OpenXLSX::XLValueType::Empty != cell.value().type()) {
            record_tmp.volume = std::stof(cell.value().getString());
        }
        cell = wks.cell(2, 6);
        if (OpenXLSX::XLValueType::Empty != cell.value().type()) {
            record_tmp.ip = std::stoll(cell.value().getString());
        }
        cell = wks.cell(2, 7);
        if (OpenXLSX::XLValueType::Empty != cell.value().type()) {
            record_tmp.v_group_stop = std::stof(cell.value().getString());
        }
        cell = wks.cell(2, 8);
        if (OpenXLSX::XLValueType::Empty != cell.value().type()) {
            record_tmp.v_bat_min_stop = std::stof(cell.value().getString());
        }
        cell = wks.cell(2, 9);
        if (OpenXLSX::XLValueType::Empty != cell.value().type()) {
            record_tmp.reason = std::stoi(cell.value().getString());
        }
        cell = wks.cell(2, 10);
        if (OpenXLSX::XLValueType::Empty != cell.value().type()) {
            record_tmp.param.i_discharge = std::stof(cell.value().getString());
        }
        cell = wks.cell(2, 11);
        if (OpenXLSX::XLValueType::Empty != cell.value().type()) {
            record_tmp.param.vol_discharge = std::stof(cell.value().getString());
        }
        cell = wks.cell(2, 12);
        if (OpenXLSX::XLValueType::Empty != cell.value().type()) {
            record_tmp.param.v_group_thr = std::stof(cell.value().getString());
        }
        cell = wks.cell(2, 13);
        if (OpenXLSX::XLValueType::Empty != cell.value().type()) {
            record_tmp.param.v_bat_thr = std::stof(cell.value().getString());
        }
        cell = wks.cell(2, 14);
        if (OpenXLSX::XLValueType::Empty != cell.value().type()) {
            record_tmp.param.t_bat_thr = std::stof(cell.value().getString());
        }
        cell = wks.cell(2, 15);
        if (OpenXLSX::XLValueType::Empty != cell.value().type()) {
            record_tmp.param.time_discharge = std::stof(cell.value().getString());
        }
        auto rd = make_shared<Record>(record_tmp);
        rt.push_back(rd);
    }
    rt.sort(sortStartTime);

    return rt;
}

//complete record special
std::shared_ptr<Record> RecordManager::GetRecordSpecial(int group, int64_t tm){
    std::shared_ptr<Record> rt = nullptr;

    std::string tm_str = Util::UtilTime::TimestampToString(tm,3);
    string file = Config::ConfigSystem::GetInstance().GetCapCheckFilePath() + tm_str + ".xlsx";
    if (!FileTool::FileExists(file.c_str())) {
        SPDLOG_ERROR("GetRecordSpecial, record file not exist file:{0}",file);
        return rt;
    }

    Record record_tmp;

    XLDocument doc;
    doc.open(file);
    if(false == doc.workbook().worksheetExists(SHEET_GROUP_DATA)){
        SPDLOG_ERROR("GetRecordSpecial, record sheet not exist SHEET_GROUP_DATA");
        return rt;
    }
    auto wks = doc.workbook().worksheet(SHEET_GROUP_DATA);
    int row_count = wks.rowCount();
    int col_count = wks.columnCount();

    for (int r = 2; r <= row_count; r++) {

        float v_group = 0;
        float v_bus = 0;
        int64_t tm = 0;
        auto cell1 = wks.cell(r, 1);//i_sheet->getCell(r, 1);
        if (cell1.value().type() != OpenXLSX::XLValueType::Empty) {
            v_group = std::stof(cell1.value().getString());
        }
        auto cell2 = wks.cell(r, 2);//i_sheet->getCell(r, 1);
        if (cell2.value().type() != OpenXLSX::XLValueType::Empty) {
            v_bus = std::stof(cell2.value().getString());
        }
        auto cell3 = wks.cell(r, 3);//i_sheet->getCell(r, 1);
        if (cell3.value().type() != OpenXLSX::XLValueType::Empty) {
            tm = strtoll(cell3.value().getString().c_str(),NULL,10);
        }

        std::shared_ptr<VoltagePoint> ptr = std::make_shared<VoltagePoint>(v_bus,v_group,tm);
        record_tmp.vg_list.push_back(ptr);
    }

    if(false == doc.workbook().worksheetExists(SHEET_BAT_DATA)){
        SPDLOG_ERROR("GetRecordSpecial, record sheet not exist SHEET_BAT_DATA");
        return rt;
    }
    wks = doc.workbook().worksheet(SHEET_BAT_DATA);
    row_count = wks.rowCount();
    col_count = wks.columnCount();
    for (int r = 2; r <= row_count ; r++) {
        int no = 0;
        float v = 0;
        auto cell1 = wks.cell(r, 1);//i_sheet->getCell(r, 1);
        if (cell1.value().type() != OpenXLSX::XLValueType::Empty) {
            no = std::stoi(cell1.value().getString());
        }
        auto cell2 = wks.cell(r, 2);//i_sheet->getCell(r, 1);
        if (cell2.value().type() != OpenXLSX::XLValueType::Empty) {
            v = std::stof(cell2.value().getString());
        }
        std::shared_ptr<VoltageBat> ptr = std::make_shared<VoltageBat>(no,v);
        record_tmp.vb_list.push_back(ptr);
    }

    if(false == doc.workbook().worksheetExists(SHEET_CAP_DETAIL)){
        SPDLOG_ERROR("GetRecordSpecial, record sheet not exist SHEET_CAP_DETAIL");
        return rt;
    }

    wks = doc.workbook().worksheet(SHEET_CAP_DETAIL);
    row_count = wks.rowCount();
    col_count = wks.columnCount();
    if(row_count <2 || col_count < 15){
        SPDLOG_ERROR("record file:{0} Detail Record too short", file);
        return rt;
    }

    auto cell = wks.cell(2, 1);
    if (OpenXLSX::XLValueType::Empty != cell.value().type()) {
        record_tmp.group = std::stoi(cell.value().getString());
    }
    cell = wks.cell(2, 2);
    if (OpenXLSX::XLValueType::Empty != cell.value().type()) {
        record_tmp.tm_start = std::stoll(cell.value().getString());
    }
    cell = wks.cell(2, 3);
    if (OpenXLSX::XLValueType::Empty != cell.value().type()) {
        record_tmp.tm_end = std::stoll(cell.value().getString());
    }
    cell = wks.cell(2, 4);
    if (OpenXLSX::XLValueType::Empty != cell.value().type()) {
        record_tmp.tm_len = std::stof(cell.value().getString());
    }
    cell = wks.cell(2, 5);
    if (OpenXLSX::XLValueType::Empty != cell.value().type()) {
        record_tmp.volume = std::stof(cell.value().getString());
    }
    cell = wks.cell(2, 6);
    if (OpenXLSX::XLValueType::Empty != cell.value().type()) {
        record_tmp.ip = std::stoll(cell.value().getString());
    }
    cell = wks.cell(2, 7);
    if (OpenXLSX::XLValueType::Empty != cell.value().type()) {
        record_tmp.v_group_stop = std::stof(cell.value().getString());
    }
    cell = wks.cell(2, 8);
    if (OpenXLSX::XLValueType::Empty != cell.value().type()) {
        record_tmp.v_bat_min_stop = std::stof(cell.value().getString());
    }
    cell = wks.cell(2, 9);
    if (OpenXLSX::XLValueType::Empty != cell.value().type()) {
        record_tmp.reason = std::stoi(cell.value().getString());
    }
    cell = wks.cell(2, 10);
    if (OpenXLSX::XLValueType::Empty != cell.value().type()) {
        record_tmp.param.i_discharge = std::stof(cell.value().getString());
    }
    cell = wks.cell(2, 11);
    if (OpenXLSX::XLValueType::Empty != cell.value().type()) {
        record_tmp.param.vol_discharge = std::stof(cell.value().getString());
    }
    cell = wks.cell(2, 12);
    if (OpenXLSX::XLValueType::Empty != cell.value().type()) {
        record_tmp.param.v_group_thr = std::stof(cell.value().getString());
    }
    cell = wks.cell(2, 13);
    if (OpenXLSX::XLValueType::Empty != cell.value().type()) {
        record_tmp.param.v_bat_thr = std::stof(cell.value().getString());
    }
    cell = wks.cell(2, 14);
    if (OpenXLSX::XLValueType::Empty != cell.value().type()) {
        record_tmp.param.t_bat_thr = std::stof(cell.value().getString());
    }
    cell = wks.cell(2, 15);
    if (OpenXLSX::XLValueType::Empty != cell.value().type()) {
        record_tmp.param.time_discharge = std::stof(cell.value().getString());
    }
    rt = make_shared<Record>(record_tmp);

    return rt;
}

std::shared_ptr<Record> RecordManager::GetLastRecord(){
    if(records_.empty()){
        return nullptr;
    }
    return records_.back();
}

std::string RecordManager::GetRecordFile(int64_t tm){
    std::string rt = rcd_file_;
    if(0 != tm){
        std::string tm_str = Util::UtilTime::TimestampToString(tm,3);
        rt = Config::ConfigSystem::GetInstance().GetCapCheckFilePath() + tm_str + ".xlsx";
    }
    return rt;
}


std::string RecordManager::GetRecordFileV1(int64_t tm){
    std::shared_ptr<Record> rcd = GetRecordSpecial(0, tm);
    if(nullptr == rcd){
        return "";
    }

    std::string file_exp = Config::ConfigSystem::GetInstance().GetCapCheckFilePath() + "export.xlsx";
    if (FileTool::FileExists(file_exp.c_str())) {
        FileTool::RemoveFile(file_exp.c_str());
    }

    XLDocument doc;
    doc.create(file_exp);
    auto wbk = doc.workbook();
    wbk.addWorksheet("核容明细");
    wbk.addWorksheet("电池组数据");
    wbk.addWorksheet("电池数据");
    wbk.deleteSheet("Sheet1");
    auto wks = doc.workbook().worksheet("核容明细");

    int row_idx = 1;
    wks.row(row_idx++).values() = std::vector<std::string> {"核容信息"};
    wks.row(row_idx++).values() = std::vector<std::string> {"开始时间",Util::UtilTime::TimestampToString(rcd->tm_start,0)};
    wks.row(row_idx++).values() = std::vector<std::string> {"结束时间",Util::UtilTime::TimestampToString(rcd->tm_end,0)};
    std::string tmp_str = "蓄电池组" + std::to_string(rcd->group + 1);
    wks.row(row_idx++).values() = std::vector<std::string> {"核容设备",tmp_str};
    wks.row(row_idx++).values() = std::vector<std::string> {"终止原因",Capacity::CapCheckFailedName[rcd->reason]};

    row_idx++;
    wks.row(row_idx++).values() = std::vector<std::string> {"核容参数"};
    tmp_str = fmt::format("{:.{}f}", rcd->param.i_discharge, 3) + "A";
    wks.row(row_idx++).values() = std::vector<std::string> {"放电电流",tmp_str};
    tmp_str = fmt::format("{:.{}f}", rcd->param.time_discharge, 3) + "小时";
    wks.row(row_idx++).values() = std::vector<std::string> {"放电时长", tmp_str};
    tmp_str = fmt::format("{:.{}f}", rcd->param.vol_discharge, 3) + "Ah";
    wks.row(row_idx++).values() = std::vector<std::string> {"放电容量", tmp_str};
    tmp_str = fmt::format("{:.{}f}", rcd->param.v_group_thr, 3) + "V";
    wks.row(row_idx++).values() = std::vector<std::string> {"组终止电压", tmp_str};
    tmp_str = fmt::format("{:.{}f}", rcd->param.v_bat_thr, 3) + "V";
    wks.row(row_idx++).values() = std::vector<std::string> {"单体终止电压", tmp_str};
    tmp_str = fmt::format("{:.{}f}", rcd->param.t_bat_thr, 3) + "℃";
    wks.row(row_idx++).values() = std::vector<std::string> {"单体温度上限", tmp_str};

    row_idx++;
    wks.row(row_idx++).values() = std::vector<std::string> {"核容数据"};
    tmp_str = fmt::format("{:.{}f}", rcd->tm_len, 3) + "小时";
    wks.row(row_idx++).values() = std::vector<std::string> {"放电时长",tmp_str};
    tmp_str = fmt::format("{:.{}f}", rcd->volume, 3) + "Ah";
    wks.row(row_idx++).values() = std::vector<std::string> {"已放容量", tmp_str};
    tmp_str = fmt::format("{:.{}f}", rcd->v_group_stop, 3) + "V";
    wks.row(row_idx++).values() = std::vector<std::string> {"终止组电压", tmp_str};
    tmp_str = fmt::format("{:.{}f}", rcd->v_bat_min_stop, 3) + "V";
    wks.row(row_idx++).values() = std::vector<std::string> {"终止单体电压", tmp_str};

    wks = doc.workbook().worksheet("电池组数据");
    row_idx = 1;
    wks.row(row_idx++).values() = std::vector<std::string> {"时间", "母线电压(V)", "组电压(V)"};
    // wks.row(row_idx++).values() = std::vector<std::string> {COL_TIME, COL_V_BUS, COL_V_GROUP};
    for(auto& vg_ptr : rcd->vg_list){
        if(nullptr == vg_ptr){
            continue;
        }
        std::string tm_str = Util::UtilTime::TimestampToString(vg_ptr->tm, 0);
        std::string vb_str = fmt::format("{:.{}f}", vg_ptr->v_bus, 3);
        std::string vg_str = fmt::format("{:.{}f}", vg_ptr->v_group, 3);
        wks.row(row_idx++).values() = std::vector<std::string> {tm_str, vg_str, vg_str};
    }

    wks = doc.workbook().worksheet("电池数据");
    row_idx = 1;
    wks.row(row_idx++).values() = std::vector<std::string> {"电池编号","终止单体电压(V)"};

    for(auto& vg_ptr : rcd->vb_list){
        if(nullptr == vg_ptr){
            continue;
        }
        std::string vb_str = fmt::format("{:.{}f}", vg_ptr->v, 3);
        wks.row(row_idx++).values() = std::vector<std::string> {std::to_string(vg_ptr->no), vb_str};
    }

    doc.save();
    doc.close();

    return file_exp;
}
// SaveRecordXlsxV1()

void RecordManager::SavePoint(){
    auto &ins = CapacityCheck::GetInstance();

    XLDocument doc;
    doc.open(rcd_file_);
    auto wks = doc.workbook().worksheet("Group");
    wks.cell(XLCellReference("A1")).value() = COL_V_GROUP;
    wks.cell(XLCellReference("B1")).value() = COL_V_BUS;
    wks.cell(XLCellReference("C1")).value() = COL_TIME;
    doc.save();
    doc.close();

    int index = 2;
    while (record_.is_legal){
        CapCheckInfo info =  ins.GetCheckInfo(record_.group);

        time_t tm = std::time(nullptr);
        doc.open(rcd_file_);
        auto wks = doc.workbook().worksheet("Group");
        wks.row(index++).values() = std::vector<double> {info.v_group, info.v_bus, (double)tm};
        doc.save();
        doc.close();
        std::this_thread::sleep_for(60000ms); //一分钟一个点
  }
}

void RecordManager::SavePointV1(){
    auto &ins = CapacityCheck::GetInstance();

    XLDocument doc;
    doc.open(rcd_file_);
    int index = 1;
    auto wks = doc.workbook().worksheet(SHEET_GROUP_DATA);

    wks.row(index++).values() = std::vector<std::string> {COL_TIME, COL_V_BUS, COL_V_GROUP};

    doc.save();
    doc.close();

    while (record_.is_legal){
        {
            CapCheckInfo info =  ins.GetCheckInfo(record_.group);

            time_t tm = std::time(nullptr);
            std::string tm_str = Util::UtilTime::TimestampToString(tm, 0);
            std::string vb_str = fmt::format("{:.{}f}", info.v_bus, 3);
            std::string vg_str = fmt::format("{:.{}f}", info.v_group, 3);
            std::lock_guard<std::mutex> lk(mtx_file_);
            doc.open(rcd_file_);
            auto wks = doc.workbook().worksheet(SHEET_GROUP_DATA);
            wks.row(index++).values() = std::vector<double> {(double)tm, info.v_bus, info.v_group};
            doc.save();
            doc.close();
        }
        std::this_thread::sleep_for(60000ms); //一分钟一个点
  }
}

// void RecordManager::SavePointV1(){
//     auto &ins = CapacityCheck::GetInstance();

//     XLDocument doc;
//     doc.open(rcd_file_);
//     auto wks = doc.workbook().worksheet(SHEET_GROUP_DATA);
//     int index = 1;
//     wks.row(index++).values() = std::vector<std::string> {COL_TIME, COL_V_BUS, COL_V_GROUP};
//     doc.save();
//     doc.close();

//     while (record_.is_legal){
//         CapCheckInfo info =  ins.GetCheckInfo(record_.group);

//         time_t tm = std::time(nullptr);
//         std::string tm_str = Util::UtilTime::TimestampToString(tm, 0);
//         std::string vb_str = fmt::format("{:.{}f}", info.v_bus, 3);
//         std::string vg_str = fmt::format("{:.{}f}", info.v_group, 3);
//         SPDLOG_TRACE("write group idx:{0}  tm:{1}  vb:{2}  vg:{3}", index, tm_str, vb_str, vg_str);
//         doc.open(rcd_file_);
//         wks = doc.workbook().worksheet(SHEET_GROUP_DATA);
//         wks.row(index++).values() = std::vector<std::string> {tm_str, vb_str, vg_str};
//         doc.save();
//         doc.close();
//         SPDLOG_TRACE("write group end");

//         std::this_thread::sleep_for(60000ms); //一分钟一个点
//   }
// }


std::list<std::shared_ptr<VoltagePoint>> RecordManager::GetGroupVPoints(int64_t tm){
    std::list<std::shared_ptr<VoltagePoint>> list;

    std::string tm_str = Util::UtilTime::TimestampToString(tm,3);
    string file = Config::ConfigSystem::GetInstance().GetCapCheckFilePath() + tm_str + ".xlsx";
    if (!FileTool::FileExists(file.c_str())) {
        SPDLOG_ERROR("get group v, record file not exist file:{0}",file);
        return list;
    }
    XLDocument doc;
    doc.open(file);
    if(false == doc.workbook().worksheetExists("Group")){
        return list;
    }
    auto wks = doc.workbook().worksheet("Group");
    int row_count = wks.rowCount();
    int col_count = wks.columnCount();
    for (int r = 2; r <= row_count; r++) {

        float v_group = 0;
        float v_bus = 0;
        int64_t tm = 0;
        auto cell1 = wks.cell(r, 1);//i_sheet->getCell(r, 1);
        if (cell1.value().type() != OpenXLSX::XLValueType::Empty) {
            v_group = std::stof(cell1.value().getString());
        }
        auto cell2 = wks.cell(r, 2);//i_sheet->getCell(r, 1);
        if (cell2.value().type() != OpenXLSX::XLValueType::Empty) {
            v_bus = std::stof(cell2.value().getString());
        }
        auto cell3 = wks.cell(r, 3);//i_sheet->getCell(r, 1);
        if (cell3.value().type() != OpenXLSX::XLValueType::Empty) {
            tm = strtoll(cell3.value().getString().c_str(),NULL,10);
        }
        if(0 == tm || 0 == v_group || 0 == v_bus) {
            break;
        }
        std::shared_ptr<VoltagePoint> ptr = std::make_shared<VoltagePoint>(v_bus,v_group,tm);
        list.push_back(ptr);
    }
    doc.close();
}

std::list<std::shared_ptr<VoltageBat>> RecordManager::GetBatVPoints(int64_t tm){
    std::list<std::shared_ptr<VoltageBat>> list;

    std::string tm_str = Util::UtilTime::TimestampToString(tm,3);
    string file = Config::ConfigSystem::GetInstance().GetCapCheckFilePath() + tm_str + ".xlsx";
    if (!FileTool::FileExists(file.c_str())) {
        SPDLOG_ERROR("get bat v,record file not exist file:{0}",file);
        return list;
    }
    XLDocument doc;
    doc.open(file);
    if(false == doc.workbook().worksheetExists(SHEET_BAT_DATA)){
        return list;
    }
    auto wks = doc.workbook().worksheet(SHEET_BAT_DATA);
    int row_count = wks.rowCount();
    int col_count = wks.columnCount();
    for (int r = 2; r <= row_count ; r++) {

        int no = 0;
        float v = 0;
        auto cell1 = wks.cell(r, 1);//i_sheet->getCell(r, 1);
        if (cell1.value().type() != OpenXLSX::XLValueType::Empty) {
            no = std::stoi(cell1.value().getString());
        }
        auto cell2 = wks.cell(r, 2);//i_sheet->getCell(r, 1);
        if (cell2.value().type() != OpenXLSX::XLValueType::Empty) {
            v = std::stof(cell2.value().getString());
        }
        std::shared_ptr<VoltageBat> ptr = std::make_shared<VoltageBat>(no,v);
        list.push_back(ptr);
    }
    doc.close();
}

// VoltagePoint
}  // namespace Xbat
//初始化流程：从配置文件中读取组的配置信息，创建组对象
}