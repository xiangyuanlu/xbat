#include <BatManager/GroupHandler.h>
#include <GroupManager.h>
#include <G3000Manager.h>
#include <Transfer/XbusManager.h>
#include <UtilString.h>
#include <UtilTime.h>
#include <cinatra/nlohmann_json.hpp>
#include <csvparser.h>
#include <ConfigGlobal.h>
#include <AlarmManager.h>
#include <UserLog.h>
#include <ConfigNorth.h>
#include <HistoryDataManager.h>
#include "fmt/format.h"
#include <cmrc/cmrc.hpp>
#include <G3000Manager.h>
#include <ConfigSOC.h>
#include <NorthManager.h>
#include <ConfigLanguage.h>
#include <DischargeManager.h>
#include <RTestRecordManager.h>
#include "Capacity/CapacityCheck.h"
#include "Capacity/RecordManager.h"

#include <spdlog/spdlog.h>
#include <OpLog/OpLog.h>
#include <array>
#include <cerrno>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <stdexcept>
#include "fmt/format.h"

CMRC_DECLARE(csv);

using namespace nlohmann;
using namespace Xbat;
using namespace Xbat::Util;
using namespace Xbat::Config;

static bool is_ssl = false;

namespace {

using ThresholdValidator = bool (GroupThreshold::*)();

struct ThresholdField {
    const char* name;
    float GroupThreshold::*member;
    ThresholdValidator validator;
};

enum class ThresholdParseResult {
    Skipped,
    Updated,
    Cleared,
    Invalid,
};

constexpr float kClearedThresholdValue = -99999.0f;

constexpr std::array<ThresholdField, 14> kThresholdFields = {{
    {"group_v_max", &GroupThreshold::max_vol, &GroupThreshold::max_vol_isValid},
    {"group_v_min", &GroupThreshold::min_vol, &GroupThreshold::min_vol_isValid},
    {"v_fc_max", &GroupThreshold::max_fc_vol, &GroupThreshold::max_fc_vol_isValid},
    {"v_fc_min", &GroupThreshold::min_fc_vol, &GroupThreshold::min_fc_vol_isValid},
    {"v_charge_max", &GroupThreshold::max_c_vol, &GroupThreshold::max_c_vol_isValid},
    {"v_discharge_min", &GroupThreshold::min_dc_vol, &GroupThreshold::min_dc_vol_isValid},
    {"v_equilibrium_max", &GroupThreshold::max_equ_vol, &GroupThreshold::max_equ_vol_isValid},
    {"t_max", &GroupThreshold::max_temp, &GroupThreshold::max_temp_isValid},
    {"t_min", &GroupThreshold::min_temp, &GroupThreshold::min_temp_isValid},
    {"t_change_max", &GroupThreshold::max_t_change, &GroupThreshold::max_t_change_isValid},
    {"i_charge_max", &GroupThreshold::max_c_cur, &GroupThreshold::max_c_cur_isValid},
    {"i_discharge_max", &GroupThreshold::max_dc_cur, &GroupThreshold::max_dc_cur_isValid},
    {"r_change_max", &GroupThreshold::max_rc_ir, &GroupThreshold::max_rc_ir_isValid},
    {"r_equilibrium_max", &GroupThreshold::max_equ_ir, &GroupThreshold::max_equ_ir_isValid},
}};

ThresholdParseResult ParseThresholdField(const json& js, const ThresholdField& field,
                                         GroupThreshold& threshold) {
    auto it = js.find(field.name);
    if (it == js.end()) {
        return ThresholdParseResult::Skipped;
    }
    if (it->is_null()) {
        threshold.*(field.member) = kClearedThresholdValue;
        return ThresholdParseResult::Cleared;
    }

    float value = 0.0f;
    if (it->is_number()) {
        value = it->get<float>();
    } else if (it->is_string()) {
        const string text = it->get<string>();
        const char* begin = text.c_str();
        while (*begin != '\0' && std::isspace(static_cast<unsigned char>(*begin))) {
            ++begin;
        }
        if (*begin == '\0') {
            threshold.*(field.member) = kClearedThresholdValue;
            return ThresholdParseResult::Cleared;
        }

        errno = 0;
        char* end = nullptr;
        value = std::strtof(begin, &end);
        while (end != nullptr && *end != '\0' &&
               std::isspace(static_cast<unsigned char>(*end))) {
            ++end;
        }
        if (end == begin || end == nullptr || *end != '\0' || errno == ERANGE) {
            return ThresholdParseResult::Invalid;
        }
    } else {
        return ThresholdParseResult::Invalid;
    }

    if (!std::isfinite(value)) {
        return ThresholdParseResult::Invalid;
    }

    threshold.*(field.member) = value;
    return ThresholdParseResult::Updated;
}

}  // namespace

//获取全部组的概要信息
void handleGroupList(request& req, response& res) {
    json jsData;
    json listJson = json::array();

    //调用GroupManager获取对应组，然后调用接口获取
    GroupManager& groupMgr = GroupManager::GetInstance();
    for (int i = 0; i < XBAT_MAX_GROUP_NUM; i++) {
        auto group = groupMgr.GetGroup(i);
        if (group) {
            auto js = group->GetInfo();
            listJson.push_back(js);
        }
    }
    json rJson;
    jsData["list"] = listJson;
    rJson["data"] = jsData;
    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

//组的添加或修改
void handleAddGroup(request& req, response& res) {
    auto body = req.body();
    string bodyStr = string(body.begin(), body.end());
    json js = json::parse(bodyStr.c_str());
    GroupInfo info;
    int groupId;
    int i_port_index = 0;
    list<int> iSensorList;

    int v_port_index = 0;
    int v_index = 0;

    string r_host = (true == is_ssl) ? req.get_conn<cinatra::SSL>()->remote_address() : req.get_conn<cinatra::NonSSL>()->remote_address();
    std::string r_addr = r_host.substr(0, r_host.find(":"));

    auto lgv = req.get_header_value("Accept-language");
    std::string lg = {lgv.begin(), lgv.end()};
    auto &language = ConfigLanguage::GetInstance();

    list<tuple<int, int, int>> portBatList;
    try {
        groupId = js["group"].get<int>();
        //获取参数
        info.brand = js["brand"].get<string>();
        info.model = js["model"].get<string>();
        info.std_vol = js["v_std"].get<float>();
        info.std_fc_vol = js["v_std_fc"].get<float>();
        info.std_cap = js["vol_std"].get<float>();
        info.cur_range = js["i_range"].get<float>();
        info.vol_range = js["v_range"].get<float>();
        info.ir_bm = js["r_base"].get<float>();

        //解析组电流模块数据
        auto tempJ = js.find("i_index");
        if (tempJ != js.end()) {
            i_port_index = js["i_port_index"].get<int>();
            string i_index = js["i_index"].get<string>();
            if (i_index.size() > 0) {
                vector<string> vct = UtilString::splitString(i_index, ",");
                for (auto s : vct) {
                    iSensorList.push_back(atoi(s.c_str()));
                }
                if (vct.empty()) {
                    iSensorList.push_back(atoi(i_index.c_str()));
                }
            }
        }

        tempJ = js.find("v_index");
        if (tempJ != js.end()) {
            v_port_index = js["v_port_index"].get<int>();
            v_index = js["v_index"].get<int>();
        }

        //校验电流和电压模块
        string msg = "";
        if (i_port_index < 0 || i_port_index > XBAT_MAX_XBUS_NUM ||
            v_port_index < 0 || v_port_index > XBAT_MAX_XBUS_NUM) {
            msg = language.Get(lg, "GROUP_ADD_XBUS_PORT_ERROR");
            // msg = "Add failed, xbus port error";
        }

        //获取电池列表
        auto portList = js["port_list"];
        int batSize = 0;
        for (int i = 0; i < portList.size(); i++) {
            auto tempJs = portList[i];
            int port = tempJs["port"].get<int>();
            int start_addr = tempJs["start_addr"].get<int>();
            int size = tempJs["size"].get<int>();
            portBatList.push_back({port, start_addr, size});
            batSize += size;
            auto xbus = XbusManager::GetInstance().GetXbus(port);
            if (!xbus) {//校验端口是否正确
                msg = language.Get(lg, "GROUP_ADD_XBUS_PORT_ERROR");
                break;
            }

            auto sensorNum = xbus->GetSensorNum();
            if (start_addr + size - 1> std::get<0>(sensorNum)) {//校验模块数量是否超过端口下传感器数量
                msg = language.Get(lg, "ADD_FAILED") + ", xbus"+ to_string(port+1) + language.Get(lg, "BAT_NUM_ERROR");
                // msg = "Add failed, xbus" + to_string(port+1) + "bat num error";
                break;
            }

            for (int j = start_addr; j < start_addr + size; j++) {//校验模块地址是否被使用，或为空
                auto sensor = xbus->GetSensor(j);
                if (sensor) {
                    int sg = sensor->GetGroup();
                    if (sg >= 0 && sg != groupId) {
                        msg = language.Get(lg, "ADD_FAILED") + ", xbus"+ to_string(port+1) +"bat:" + to_string(j) + language.Get(lg, "IS_USED");
                        // msg = "Add failed, xbus" + to_string(port+1) + " bat:" + to_string(j) + "is used";
                        break;
                    }
                } else {
                    msg = language.Get(lg, "ADD_FAILED") + ", xbus"+ to_string(port+1) +"bat:" + to_string(j) + language.Get(lg, "IS_NULL");
                    // msg = "Add failed, xbus" + to_string(port+1) + " bat:" + to_string(j) + "is null";
                    break;
                }
            }
        }

        if (v_index == 0 && iSensorList.empty() && batSize == 0) {//校验全部模块数量是否为0
            msg = language.Get(lg, "ADD_FAILED") + ", sensor "+ language.Get(lg, "IS_NULL");
            // msg = "Add failed, sensor is null";
        }

        if (msg != "") {
            json rJson;
            rJson["error_code"] = "99";
            rJson["error_msg"] = msg;
            res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
            OpLog::GetInstance().WriteOpLog("admin", "BAT_MANAGE", "MOD_GROUP", r_addr,msg, "FAILED", "",lg);
            return;
        }

    } catch (const std::exception& e) {
        json rJson;
        rJson["error_code"] = "99";
        rJson["error_msg"] = language.Get(lg, "ADD_FAILED") + " "+ language.Get(lg, "PARAM_ERROR");
        OpLog::GetInstance().WriteOpLog("admin", "BAT_MANAGE", "MOD_GROUP", r_addr,"PARAM_ERROR","FAILED", "",lg);
        res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
        return;
    }

    auto i_load = js.find("i_load");
    if (i_load != js.end()) {
        info.load_cur = js["i_load"].get<float>();
        if (info.load_cur > 0) {
            info.soc_file = "";
            //check file
            string errMsg = "";
            string filePath = ConfigGlobal::GetInstance().GetUploadPath() + "/group_param.xlsx";
            string paramFileDir = ConfigGlobal::GetInstance().GetGroupParamFilePath();
            //如果没有group配置文件路径，要先创建
            if (access(paramFileDir.c_str(), F_OK) != 0) {
                mkdir(paramFileDir.c_str(), S_IRWXU | S_IRWXG | S_IRWXO);
            }
            string paramFilePath = paramFileDir + "Group" + to_string(groupId) + ".xlsx";

            // 确定实际使用的文件路径：优先使用上传的文件，否则使用已有的参数文件
            string actualFilePath = filePath;
            bool needMoveFile = true;
            if (access(filePath.c_str(), F_OK) != 0) {
                // 上传文件不存在，尝试使用已有的参数文件
                if (access(paramFilePath.c_str(), F_OK) == 0) {
                    actualFilePath = paramFilePath;
                    needMoveFile = false;
                }
            }

            do {
                //0--解析出参数和参数文件
                if (access(actualFilePath.c_str(), F_OK) != 0) {
                    errMsg = "LACK_DISCHARGE_PARAM_FILE";
                    break;
                }

                if (info.std_vol <= 0 || info.load_cur <= 0) {
                    errMsg = "LACK_CAP_OR_I";
                    break;
                }

                //获取环境温度
                auto data = G3000Manager::GetInstance().GetEnvData();
                float fT = std::get<0>(data);
                if (fT <= ERROR_DATA_VALUE) {
                    fT = 25;
                }

                //校验soc文件
                ConfigSOC soc(actualFilePath);
                if (!soc.GetParseResult(errMsg)) {
                    break;
                }

                //计算放电容量
                float fCe = soc.CountAllVolV1(info.std_vol, info.load_cur, fT);
                SPDLOG_INFO("soc count fce:{0}  std_cap:{1}", fCe, info.std_cap);

                if (fCe <= 0.000001) {
                    errMsg = "CHECK_FAILED_CANNOT_CALC_DISCHARGE_CAP";
                    break;
                }

                if ((fabs(info.std_cap - fCe) / info.std_cap) > 0.3) {
                    // errMsg = "校验失败，放电容量与标准容量相差超出30%";
                    errMsg = "CHECK_FAILED_CAP_DISTANCE_BIG";
                    break;
                }
            } while (false);

            if (errMsg != "") {
                json rJson;
                rJson["error_code"] = "99";
                rJson["error_msg"] = language.Get(lg,errMsg);
                res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
                OpLog::GetInstance().WriteOpLog("admin", "BAT_MANAGE", "MOD_GROUP", r_addr,errMsg, "FAILED", "",lg);
                return;
            }

            // 只有当使用上传文件时才需要移动
            if (needMoveFile) {
                string cmd = "mv " + filePath + " " + paramFilePath;
                system(cmd.c_str());
            }
            info.soc_file = paramFilePath;
        } else {
            info.soc_file = "";
        }
    }

    auto& configGroup = ConfigGroup::GetInstance();
    configGroup.AddGroup(groupId);
    configGroup.SetGroupInfo(groupId, info);
    vector<tuple<int, int>> delVct;
    int vctIndex = 0;
    //删除电流模块
    int iNum = configGroup.GetGroupISensorNum(groupId);
    for (int i = 0; i < iNum; i++) {
        bool isFind = false;
        auto[tp, ta] = configGroup.GetGroupISensor(groupId, i);
        for (auto iAddr : iSensorList) {
            if (i_port_index == tp && iAddr == ta) {
                isFind = true;
                break;
            }
        }
        if (!isFind) delVct.push_back({tp, ta});
    }
    for (; vctIndex < delVct.size(); vctIndex++) {//为了不影响遍历，此处等遍历完后再进行删除
        configGroup.DelGroupISensor(groupId, std::get<0>(delVct[vctIndex]), std::get<1>(delVct[vctIndex]));
    }

    //添加电流模块
    for (auto iAddr : iSensorList) {
        configGroup.AddGroupISensor(groupId, i_port_index, iAddr);
    }

    //删除电压模块
    iNum = configGroup.GetGroupVSensorNum(groupId);
    for (int i = 0; i < iNum; i++) {
        bool isFind = false;
        auto[tp, ta] = configGroup.GetGroupVSensor(groupId, i);
        if (v_port_index == tp && v_index == ta) {
            isFind = true;
        }
        if (!isFind) delVct.push_back({tp, ta});
    }
    for (; vctIndex < delVct.size(); vctIndex++) {
        configGroup.DelGroupVSensor(groupId, std::get<0>(delVct[vctIndex]), std::get<1>(delVct[vctIndex]));
    }

    //添加电压模块
    if (v_index > 0) {
        configGroup.AddGroupVSensor(groupId, v_port_index, v_index);
    }

    //删除内阻模块
    iNum = configGroup.GetGroupBatNum(groupId);
    for (int i = 0; i < iNum; i++) {
        auto data = configGroup.GetGroupBattery(groupId, i);
        int sPort = std::get<0>(data);
        int addr = std::get<1>(data);
        bool isFind = false;
        for (auto listItem : portBatList) {
            auto[port, start_addr, size] = listItem;
            if (port == sPort && addr >= start_addr && addr < start_addr + size) {
                isFind = true;
                break;
            }
        }
        if (isFind) continue;
        delVct.push_back({sPort, addr});
    }

    for (; vctIndex < delVct.size(); vctIndex++) {
        configGroup.DelGroupBattery(groupId, std::get<0>(delVct[vctIndex]), std::get<1>(delVct[vctIndex]));
    }

    //添加内阻模块
    for (auto listItem : portBatList) {
        auto[port, start_addr, size] = listItem;
        for (int j = start_addr; j < start_addr + size; j++) {
            configGroup.AddGroupBattery(groupId, port, j);
        }
    }
    configGroup.FileChange();
    configGroup.Save();

    GroupManager::GetInstance().AddGroup(groupId);

    auto& aMng = AlarmManager::GetInstance();
    for (auto &item : delVct) {
        aMng.DelAlarm(std::get<0>(item), std::get<1>(item));
        aMng.SaveAlarm();
    }

    json rJson;
    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
    OpLog::GetInstance().WriteOpLog("admin", "BAT_MANAGE", "MOD_GROUP", r_addr,"EDIT_GROUP","SUCCESS", "",lg);
}

void handleGroup(request& req, response& res) {
    json rJson;

    auto lgv = req.get_header_value("Accept-language");
    std::string lg = {lgv.begin(), lgv.end()};
    auto &language = ConfigLanguage::GetInstance();

    if (req.get_method() != "GET") {
        if (XNorth::NorthManager::GetInstance().GetSleepStatus() != 0) {
            json rJson;
            rJson["error_code"] = "99";
            // rJson["error_msg"] = "休眠状态下，编辑组失败";
            rJson["error_msg"] = language.Get(lg, "EDIT_GROUP_FAILED_SLEEP");
            res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
            return;
        }
    }

    if (req.get_method() == "GET") {
        json jsData;
        int32_t groupId = req.get_query_value<int32_t>("group");
        GroupManager& groupMgr = GroupManager::GetInstance();
        auto group = groupMgr.GetGroup(groupId);
        if (group) {
            jsData = group->GetInfo(true);
        }
        rJson["data"] = jsData;
    } else if (req.get_method() == "POST") {
        handleAddGroup(req, res);
        return;
    } else {
        int32_t groupId = req.get_query_value<int32_t>("group");
        GroupManager& groupMgr = GroupManager::GetInstance();
        groupMgr.DelGroup(groupId);
        AlarmManager::GetInstance().DelAlarm(groupId);

        string r_host = (true == is_ssl) ? req.get_conn<cinatra::SSL>()->remote_address() : req.get_conn<cinatra::NonSSL>()->remote_address();
        std::string r_addr = r_host.substr(0, r_host.find(":"));
        OpLog::GetInstance().WriteOpLog("admin", "BAT_MANAGE",  "MOD_GROUP", r_addr,"DEL_GROUP","SUCCESS", "",lg);
    }
    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}
//参数导入
void handleImportParam(request& req, response& res) {
    auto lgv = req.get_header_value("Accept-language");
    std::string lg = {lgv.begin(), lgv.end()};
    auto &language = ConfigLanguage::GetInstance();

    json rJson;
    string r_host = (true == is_ssl) ? req.get_conn<cinatra::SSL>()->remote_address() : req.get_conn<cinatra::NonSSL>()->remote_address();
    std::string r_addr = r_host.substr(0, r_host.find(":"));
    std::string op_str = "成功";
    //0--解析出参数和参数文件
    auto &files = req.get_upload_files();
    string vol_std = req.get_multipart_value_by_key1("vol_std");
    string i_load = req.get_multipart_value_by_key1("i_load");
    string filePath = ConfigGlobal::GetInstance().GetUploadPath() + "/group_param.xlsx";
    if (access(filePath.c_str(), F_OK) == 0) {
        remove(filePath.c_str());
    }

    for (auto &file : files) {
        std::string full_file = file.get_file_path();
        auto type_pos = full_file.find_last_of(".");
        std::string file_type = full_file.substr(type_pos+1);

        struct stat s_info;
        stat(full_file.c_str(), &s_info);
        if("xlsx" != file_type || s_info.st_size >= 1024*1024){
            rJson["error_code"] = "99";
            rJson["error_msg"] = "upgrade file type != xlsx or file size bigger than 1M";
            res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
            ::remove(full_file.c_str());
            OpLog::GetInstance().WriteOpLog("admin", "BAT_MANAGE", "DISCHARGE_PARAM", r_addr,"GROUP_PARAM_IMPORT", "FILE_NOT_XLSX", "",lg);
            return;
        }
        rename( file.get_file_path().c_str(), filePath.c_str());
    }

    if (vol_std == "" || i_load == "") {
        rJson["error_code"] = "99";
        rJson["error_msg"] = language.Get(lg, "LACK_STDV_LOAD");
        res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
        OpLog::GetInstance().WriteOpLog("admin", "BAT_MANAGE", "DISCHARGE_PARAM", r_addr,"GROUP_PARAM_IMPORT", "LACK_STDV_LOAD", "",lg);
        return;
    }
    float fV = atof(vol_std.c_str());//标称容量
    float fI = atof(i_load.c_str());//负载电流

    if (fV <= 0 || fI <= 0) {
        rJson["error_code"] = "99";
        rJson["error_msg"] = language.Get(lg, "LACK_STDV_LOAD");
        res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
        OpLog::GetInstance().WriteOpLog("admin", "BAT_MANAGE",  "DISCHARGE_PARAM", r_addr, "GROUP_PARAM_IMPORT", "LACK_STDV_LOAD", "",lg);
        return;
    }

    //获取环境温度
    auto data = G3000Manager::GetInstance().GetEnvData();
    float fT = std::get<0>(data);
    if (fT <= ERROR_DATA_VALUE) {
        fT = 25;
    }

    //校验soc文件
    ConfigSOC soc(filePath);
    string eStr = "";
    if (!soc.GetParseResult(eStr)) {
        rJson["error_code"] = "99";
        rJson["error_msg"] = eStr;
        res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
            OpLog::GetInstance().WriteOpLog("admin",  "BAT_MANAGE", "DISCHARGE_PARAM", r_addr,"GROUP_PARAM_IMPORT", "FAILED", "",lg);
        return;
    }

    //计算放电容量
    float fCe = soc.CountAllVol(fV, fI, fT);
    if (fCe <= 0.000001) {
        rJson["error_code"] = "99";
        rJson["error_msg"] = language.Get(lg, "FAILED_CALC_DISCHARGE_V");
        res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
        OpLog::GetInstance().WriteOpLog("admin", "BAT_MANAGE", "DISCHARGE_PARAM", r_addr, "GROUP_PARAM_IMPORT", "FAILED_CALC_DISCHARGE_V", "",lg);
        return;
    }

    if ((fabs(fV - fCe) / fV) > 0.3) {
        rJson["error_code"] = "99";
        rJson["error_msg"] = language.Get(lg, "DISCHARGE_STD_V_GAP_LARGER");
        res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
        OpLog::GetInstance().WriteOpLog("admin", "BAT_MANAGE", "DISCHARGE_PARAM", r_addr,"GROUP_PARAM_IMPORT", "DISCHARGE_STD_V_GAP_LARGER", "",lg);
        return;
    }

    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
    OpLog::GetInstance().WriteOpLog("admin", "BAT_MANAGE", "DISCHARGE_PARAM", r_addr,"PARAM_IMPORT", "SUCCESS", "",lg);
}

static int64_t last_param_d = 0;
//参数导出
void handleExportParam(request& req, response& res) {
    int32_t gId = req.get_query_value<int32_t>("group");

    string fileDir = ConfigSystem::GetInstance().CurrentDir() + "www/download/";
    if (access(fileDir.c_str(), F_OK) != 0) {
        mkdir(fileDir.c_str(), S_IRWXU | S_IRGRP | S_IXGRP);
    }

    int64_t tm_now = std::time(NULL);
    if(0!= last_param_d && tm_now - last_param_d <3){
        return;
    }
    last_param_d = tm_now;

    fileDir += "group_param.xlsx";
    if (access(fileDir.c_str(), F_OK) == 0) {
        remove(fileDir.c_str());
    }
    // if(nullptr == req.get_session().lock()){
    //     return ;
    // }
    if (gId < 0 || gId >= XBAT_MAX_GROUP_NUM) {
        return;
    }

    string paramFileDir = ConfigGlobal::GetInstance().GetGroupParamFilePath();
    if (access(paramFileDir.c_str(), F_OK) != 0) {
        mkdir(paramFileDir.c_str(), S_IRWXU | S_IRGRP | S_IXGRP);
    }

    string paramFile =  paramFileDir + "Group" + to_string(gId) + ".xlsx";
    if (access(paramFile.c_str(), F_OK) != 0) {
        paramFile =  paramFileDir + "Group.xlsx";
        if (access(paramFile.c_str(), F_OK) != 0) {
            auto fs = cmrc::csv::get_filesystem();
            auto cfgYaml = fs.open("csv/Group.xlsx");
            int fd = open(paramFile.c_str(), O_RDWR | O_CREAT, 0660);
            if (fd >= 0) {
                write(fd, cfgYaml.cbegin(), cfgYaml.size());
                ::close(fd);
                system("sync");
            }
        }
    }

    string cmd = "cp " + paramFile + " " + fileDir;
    system(cmd.c_str());

    auto lgv = req.get_header_value("Accept-language");
    std::string lg = {lgv.begin(), lgv.end()};
    auto &language = ConfigLanguage::GetInstance();
    string r_host = (true == is_ssl) ? req.get_conn<cinatra::SSL>()->remote_address() : req.get_conn<cinatra::NonSSL>()->remote_address();
    std::string r_addr = r_host.substr(0, r_host.find(":"));
    OpLog::GetInstance().WriteOpLog("admin", "BAT_MANAGE", "MOD_GROUP", r_addr,"SOC_PARAM_EXPORT", "SUCCESS", "",lg);
}

//获取端口下有哪些组ID
void handleGroupIdByPort(request& req, response& res) {
    json jsList = json::array();
    int32_t port = req.get_query_value<int32_t>("port");
    GroupManager& groupMgr = GroupManager::GetInstance();
    for (int i = 0; i < XBAT_MAX_GROUP_NUM; i++) {
        auto group = groupMgr.GetGroup(i);
        if (group && group->ContainPort(port)) {
            jsList.push_back(i);
        }
    }

    json rJson;
    json jsData;
    jsData["list"] = jsList;
    rJson["data"] = jsData;
    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);

}

void handleGroupCollectR(request& req, response& res) {
    json rJson;
    GroupManager& groupMgr = GroupManager::GetInstance();
    if (req.get_method() == "GET") {
        int32_t groupid = -2;
        if (!req.get_query_value("group").empty()) {
            groupid = req.get_query_value<int32_t>("group");
        }

        json jsList = json::array();
        for (int i = 0; i < XBAT_MAX_GROUP_NUM; i++) {
            auto group = groupMgr.GetGroup(i);
            if (group &&(-2 == groupid || groupid == group->GetGroupIndex())) {
                jsList.push_back(group->GetParam());
            }
        }
        json jsData;
        jsData["list"] = jsList;
        rJson["data"] = jsData;
    } else {
        auto body = req.body();
        string bodyStr = string(body.begin(), body.end());
        json js = json::parse(bodyStr.c_str());
        int groupId = js["group"].get<int>();
        auto group = groupMgr.GetGroup(groupId);
        if (group) {
            int32_t plan_period = js["plan_period"].get<int32_t>();
            int32_t plan_time = js["plan_time"].get<int32_t>();
            group->SetParam(plan_period, plan_time);
        }
        auto lgv = req.get_header_value("Accept-language");
        std::string lg = {lgv.begin(), lgv.end()};
        auto &language = ConfigLanguage::GetInstance();
        string r_host = (true == is_ssl) ? req.get_conn<cinatra::SSL>()->remote_address() : req.get_conn<cinatra::NonSSL>()->remote_address();
        std::string r_addr = r_host.substr(0, r_host.find(":"));
        OpLog::GetInstance().WriteOpLog("admin", "BAT_MANAGE",  "MOD_GROUP", r_addr,"SOC_PARAM_EXPORT", "SUCCESS", "",lg);
    }

    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

void handleGroupCollectH(request& req, response& res) {
    json rJson;
    GroupManager& groupMgr = GroupManager::GetInstance();
    if (req.get_method() == "GET") {
        json jsList = json::array();
        for (int i = 0; i < XBAT_MAX_GROUP_NUM; i++) {
            auto group = groupMgr.GetGroup(i);
            if (group) {
                jsList.push_back(group->GetParam());
            }
        }
        json jsData;
        jsData["list"] = jsList;
        rJson["data"] = jsData;
    } else {
        auto body = req.body();
        string bodyStr = string(body.begin(), body.end());
        json js = json::parse(bodyStr.c_str());
        int32_t groupId = js["group"].get<int32_t>();
        auto group = groupMgr.GetGroup(groupId);
        if (group) {
            float c_cur = js["condition_for_charge"].get<float>();
            float dc_cur = 0 - c_cur;
            int32_t fc_cycle = js["period_fc"].get<int32_t>();
            int32_t dc_cycle = js["period_dc"].get<int32_t>();
            int32_t c_cycle = dc_cycle;
            int32_t try_cnt = js["retry_count"].get<int32_t>();
            group->SetParam(c_cur, dc_cur, c_cycle, fc_cycle, dc_cycle, try_cnt);
        }
        auto lgv = req.get_header_value("Accept-language");
        std::string lg = {lgv.begin(), lgv.end()};
        auto &language = ConfigLanguage::GetInstance();

        string r_host = (true == is_ssl) ? req.get_conn<cinatra::SSL>()->remote_address() : req.get_conn<cinatra::NonSSL>()->remote_address();
        std::string r_addr = r_host.substr(0, r_host.find(":"));
        OpLog::GetInstance().WriteOpLog("admin", "BAT_MANAGE",  "MOD_GROUP", r_addr, "ADVANCE_SET", "SUCCESS", "",lg);
    }

    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

static int64_t last_th_d = 0;
void handleExportThreshold(request& req, response& res,const std::string&lg) {
    int64_t tm_now = std::time(NULL);
    if(0!= last_th_d && tm_now - last_th_d <3){
        return;
    }
    last_th_d = tm_now;

    auto& gMsg = GroupManager::GetInstance();
    string fileDir = ConfigGroup::GetInstance().CurrentDir() + "/www/download/";

    if (access(fileDir.c_str(), F_OK) != 0) {
        mkdir(fileDir.c_str(), S_IRWXU | S_IRGRP | S_IXGRP);
    }
    fileDir += "alarm_threshold.csv";

    if (access(fileDir.c_str(), F_OK) == 0) {
        remove(fileDir.c_str());
    }
    // if(nullptr == req.get_session().lock()) {
    //     return;
    // }
    //string content = "组号,组电压上限,组电压下限,浮充电压上限,浮充电压下限,均充电压上限,放电电压下限,电压均衡度门限,温度上限,温度下限,";
    auto &language = ConfigLanguage::GetInstance();
    string content = language.Get(lg, "G_ALARM_THRESHOLD_A");

    if (XbusManager::GetInstance().GetXbus(0)->GetProtocol() >= SensorVersion::V_3_1) {
        // content += "温度变化率上限,";
        content += language.Get(lg, "G_ALARM_THRESHOLD_B");
    }
    // content += "充电电流上限,放电电流上限,内阻变化率上限,内阻均衡度门限\n";
    content += language.Get(lg, "G_ALARM_THRESHOLD_C");
    for (int i = 0; i < XBAT_MAX_GROUP_NUM; i++) {
        auto group = gMsg.GetGroup(i);
        if (!group) {
            continue;
        }
        group->GetThreshold(content);
    }

    int fd = open(fileDir.c_str(), O_RDWR | O_CREAT, 0660);
    if (fd >= 0) {
        write(fd, content.c_str(), content.size());
        ::close(fd);
        system("sync");
    }
    string r_host = (true == is_ssl) ? req.get_conn<cinatra::SSL>()->remote_address() : req.get_conn<cinatra::NonSSL>()->remote_address();
    std::string r_addr = r_host.substr(0, r_host.find(":"));

    OpLog::GetInstance().WriteOpLog("admin", "BAT_MANAGE",  "ALARM_SET", r_addr,"PARAM_EXPORT", "SUCCESS", "",lg);
}

void handleGroupThreshold(request& req, response& res) {
    json rJson;

    if (req.get_method() == "GET") {
        json jsData;
        json jsList = json::array();
        GroupManager& groupMgr = GroupManager::GetInstance();
        for (int i = 0; i < XBAT_MAX_GROUP_NUM; i++) {
            auto group = groupMgr.GetGroup(i);
            if (group) {
                json js;
                string temp;
                group->GetThreshold(temp, &js);
                jsList.push_back(js);
            }
        }
        jsData["list"] = jsList;

        auto[t_max, t_min] = G3000Manager::GetInstance().GetTempThreshold();
        int relay = G3000Manager::GetInstance().GetRelayConfig();
        json nul;

        auto floatToString = [&](float f) {
            string str = fmt::format("{:.{}f}", f, 2);  //两位精度
            while (true) {
                int endPos = str.size() - 1;
                if (str[endPos] == '0' ) {
                    str = str.substr(0, endPos);
                } else if (str[endPos] == '.') {
                    str = str.substr(0, endPos);
                    break;
                } else {
                    break;
                }
            }
            return str;
        };

        if (t_max > -100) {
            jsData["t_max"] = floatToString(t_max);
        } else {
            jsData["t_max"] = nul;
        }
        if (t_min > -100) {
            jsData["t_min"] = floatToString(t_min);
        } else {
            jsData["t_min"] = nul;
        }
        jsData["relay_alarm"] = relay;
        std::tuple<int, int> durtime = G3000Manager::GetInstance().GetRelayCycleConfig();
        jsData["relay_on"] = std::get<0>(durtime) / 60;
        jsData["relay_off"] = std::get<1>(durtime) / 3600;
        jsData["relay_mute_press"] = G3000Manager::GetInstance().GetMuteTimestamp();
        rJson["data"] = jsData;
    } else if (req.get_method() == "POST") {
        auto body = req.body();
        string bodyStr = string(body.begin(), body.end());
        try {
            json js = json::parse(bodyStr.c_str());
            if (!js.is_object()) {
                throw std::invalid_argument("request body must be a JSON object");
            }

            int groupId;
            groupId = js["group"].get<int>();
            auto group = GroupManager::GetInstance().GetGroup(groupId);
            if (!group) {
                json rJson;
                rJson["error_code"] = "99";
                rJson["error_msg"] = "Add failed, param group illegal";
                res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
                return;
            }

            GroupThreshold threshold =
                ConfigGroup::GetInstance().GetGroupThreshold(groupId);
            std::array<bool, kThresholdFields.size()> updated{};
            std::array<bool, kThresholdFields.size()> changed{};
            bool hasUpdate = false;

            for (size_t i = 0; i < kThresholdFields.size(); ++i) {
                auto result = ParseThresholdField(js, kThresholdFields[i], threshold);
                if (result == ThresholdParseResult::Invalid) {
                    json rJson;
                    rJson["error_code"] = "99";
                    rJson["error_msg"] =
                        string("Add failed, param data error: ") + kThresholdFields[i].name;
                    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
                    return;
                }
                if (result == ThresholdParseResult::Updated) {
                    updated[i] = true;
                    changed[i] = true;
                    hasUpdate = true;
                } else if (result == ThresholdParseResult::Cleared) {
                    changed[i] = true;
                    hasUpdate = true;
                }
            }

            for (size_t i = 0; i < kThresholdFields.size(); ++i) {
                if (updated[i] &&
                    !(threshold.*(kThresholdFields[i].validator))()) {
                    json rJson;
                    rJson["error_code"] = "99";
                    rJson["error_msg"] =
                        string("Add failed, param data error: ") + kThresholdFields[i].name;
                    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
                    return;
                }
            }

            const bool invalidVolOrder =
                (changed[0] || changed[1]) &&
                threshold.max_vol_isValid() &&
                threshold.min_vol_isValid() &&
                threshold.max_vol <= threshold.min_vol;
            const bool invalidFcVolOrder =
                (changed[2] || changed[3]) &&
                threshold.max_fc_vol_isValid() &&
                threshold.min_fc_vol_isValid() &&
                threshold.max_fc_vol <= threshold.min_fc_vol;
            const bool invalidTempOrder =
                (changed[7] || changed[8]) &&
                threshold.max_temp_isValid() &&
                threshold.min_temp_isValid() &&
                threshold.max_temp <= threshold.min_temp;
            if (invalidVolOrder || invalidFcVolOrder || invalidTempOrder) {
                json rJson;
                rJson["error_code"] = "99";
                rJson["error_msg"] = "Add failed, param data error";
                res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
                return;
            }

            if (hasUpdate) {
                group->SetThreshold(threshold);
            }
        } catch (const std::exception& e) {
            json rJson;
            rJson["error_code"] = "99";
            rJson["error_msg"] = "Add failed, param error";
            res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
            return;
        }
    }else{  //method = DELETE
        int32_t g_id = -2;
        if (!req.get_query_value("group").empty()) {
            g_id = req.get_query_value<int32_t>("group");
            auto group = GroupManager::GetInstance().GetGroup(g_id);
            if(nullptr != group){
                group->DelThreshold();
            }else{
                rJson["error_code"] = "99";
                rJson["error_msg"] = "Dekete failed, param group illegal";
                res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
            }

        }else{
            rJson["error_code"] = "99";
            rJson["error_msg"] = "Dekete failed, no group param";
            res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
            return;
        }

    }

    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

void handleImportThreshold(request& req, response& res) {
    json rJson;
    string r_host = (true == is_ssl) ? req.get_conn<cinatra::SSL>()->remote_address() : req.get_conn<cinatra::NonSSL>()->remote_address();
    std::string r_addr = r_host.substr(0, r_host.find(":"));
    auto lgv = req.get_header_value("Accept-language");
    std::string lg = {lgv.begin(), lgv.end()};
    auto &language = ConfigLanguage::GetInstance();

    auto &files = req.get_upload_files();
    string filePath = ConfigGlobal::GetInstance().GetUploadPath() + "/alarm_threshold.csv";
    if (access(filePath.c_str(), F_OK) == 0) {
        ::remove(filePath.c_str());
    }

    if(files.empty()){
        rJson["error_code"] = "99";
        rJson["error_msg"] = "upgrade file do not exist";
        res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
        OpLog::GetInstance().WriteOpLog("admin", "BAT_MANAGE", "ALARM_SET", r_addr,"ALARM_PARAM_IMPORT",  "FAILED", "",lg);
        return;
    }

    for (auto &file : files) {
        std::string full_file = file.get_file_path();
        auto type_pos = full_file.find_last_of(".");
        std::string file_type = full_file.substr(type_pos+1);

        struct stat s_info;
        stat(full_file.c_str(), &s_info);
        if("csv" != file_type || s_info.st_size >= 1024*1024) {
            rJson["error_code"] = "99";
            rJson["error_msg"] = "upgrade file type != csv or file size bigger than 1M";
            res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
            ::remove(full_file.c_str());
            OpLog::GetInstance().WriteOpLog("admin", "BAT_MANAGE", "ALARM_SET", r_addr,
                                  "ALARM_PARAM_IMPORT", "FAILED", "",lg);
            return;
        }

        rename( file.get_file_path().c_str(), filePath.c_str());
    }
    auto& gMsg = GroupManager::GetInstance();
    bool file_legal = true;
    do {
        CsvParser *csvparser = CsvParser_new(filePath.c_str(), ",", 1);
        if (csvparser == nullptr) {
            break;
        }
        const CsvRow *header = CsvParser_getHeader(csvparser);
        if (header == NULL) {
            CsvParser_destroy(csvparser);
            break;
        }
        CsvParser_getFields(header);
        CsvRow *row = nullptr;
        int groupId = -1;
        while ((row = CsvParser_getRow(csvparser))) {
            const char **rowFields = CsvParser_getFields(row);
            int rowCount = CsvParser_getNumFields(row);
            if (rowFields == nullptr) {
                CsvParser_destroy_row(row);
                break;
            }
            if (rowFields[0] == nullptr) {
                CsvParser_destroy_row(row);
                break;
            }
            groupId = atoi(rowFields[0]) -1; //导入时组号要减1 导出时组号要加1

            int rowCountMin = 14;
            if(XbusManager::GetInstance().GetXbus(0)->GetProtocol() >= SensorVersion::V_3_1){
                rowCountMin = 15;
            }

            if(-1 == groupId || rowCount < rowCountMin){
                file_legal = false;
                break;
            }
            auto checkData = [&](const char *c, float &f) {
                if (c == nullptr || strlen(c) == 0 || strlen(c) > 8) {
                    return;
                }
                f = atof(c);
                return;
            };

            int index = 1;
            GroupThreshold data;
            checkData(rowFields[index++], data.max_vol);
            checkData(rowFields[index++], data.min_vol);
            checkData(rowFields[index++], data.max_fc_vol);
            checkData(rowFields[index++], data.min_fc_vol);
            checkData(rowFields[index++], data.max_c_vol);
            checkData(rowFields[index++], data.min_dc_vol);
            checkData(rowFields[index++], data.max_equ_vol);
            checkData(rowFields[index++], data.max_temp);
            checkData(rowFields[index++], data.min_temp);
            if (XbusManager::GetInstance().GetXbus(0)->GetProtocol() >= SensorVersion::V_3_1) {
                checkData(rowFields[index++], data.max_t_change);
            } else {
                data.max_t_change = -9999;
            }

            checkData(rowFields[index++], data.max_c_cur);
            checkData(rowFields[index++], data.max_dc_cur);
            checkData(rowFields[index++], data.max_rc_ir);
            checkData(rowFields[index++], data.max_equ_ir);

            CsvParser_destroy_row(row);

            //校验值是否符号范围要求
            if (data.CheckGroupThreshold() == false) continue;
            auto group = gMsg.GetGroup(groupId);
            if (group) group->SetThreshold(data);
        }

        CsvParser_destroy(csvparser);
    } while (false);
    std::string opStr = "SUCCESS";
    if(false == file_legal){
        rJson["error_code"] = "99";
        rJson["error_msg"] = "csv file is not legal";
        opStr = "FAILED";
    }else{
        rJson["error_code"] = "00";
        rJson["error_msg"] = "Succeed";
    }
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
    OpLog::GetInstance().WriteOpLog("admin", "BAT_MANAGE", "ALARM_SET", r_addr,"PARAM_IMPORT", opStr, "",lg);
}

//获取全部组的实时数据概览
void handleGroupSummary(request& req, response& res) {
    json jsData;
    json listJson = json::array();
    GroupManager& groupMgr = GroupManager::GetInstance();

    // auto& mgr = CheckCapacity::GetInstance();
    // int gno = mgr.GetCapCheckGno();
    // float iai = mgr.GetIAi();

    for (int i = 0; i < XBAT_MAX_GROUP_NUM; i++) {
        auto group = groupMgr.GetGroup(i);
        if (group) {
            // if(mgr.HasCapCheckDevice()){
            //     if(i == gno){
            //         group->SetGroupIAndSwitch(true, iai);
            //     }else{
            //         group->SetGroupIAndSwitch(true, 1.0);   //1.0 is dummy
            //     }
            // }
            auto js = group->GetData();
            listJson.push_back(js);
        }
    }

    json rJson;
    jsData["list"] = listJson;
    rJson["data"] = jsData;
    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

void handleGroupDetail(request& req, response& res) {
    json rJson;
    if (req.get_method() == "GET") {
        int32_t group = -1;
        if (!req.get_query_value("group").empty()){
            group = req.get_query_value<int32_t>("group");
        }
        int32_t number = req.get_query_value<int32_t>("number");
        int32_t size = req.get_query_value<int32_t>("size");

        int32_t bat_index = 0;
        if (!req.get_query_value("bat_index").empty()) {
            bat_index = req.get_query_value<int32_t>("bat_index");
        }

        int32_t r_only_flag = 0;
        if (!req.get_query_value("r_only").empty()) {
            r_only_flag = req.get_query_value<int32_t>("r_only");
        }
        bool r_only = r_only_flag > 0 ? true : false;
        GroupManager& groupMgr = GroupManager::GetInstance();
        auto groupPtr = groupMgr.GetGroup(group);
        if (groupPtr) {
            rJson["data"] = groupPtr->GetBatDataDetail(number, size, bat_index, r_only);
        }

        rJson["error_code"] = "00";
        rJson["error_msg"] = "Succeed";
    }else if (req.get_method() == "POST"){
        auto body = req.body();
        string bodyStr = string(body.begin(), body.end());

        json js = json::parse(bodyStr.c_str());
        try{
            auto& configGroup = ConfigGroup::GetInstance();
            GroupManager& groupMgr = GroupManager::GetInstance();
            json js_data = js["data"];
            for(int i = 0; i < js_data.size(); i++){
                json js = js_data[i];
                int gup_idx = js["group"].get<int>();
                int bat_idx = js["bat_index"].get<int>();
                float r_init = js["r_init"].get<float>();
                SPDLOG_TRACE("r_init gp :{0}  bat:{1}  r_init:{2}", gup_idx,bat_idx, r_init);
                //group start form 0,but battery start form 1
                configGroup.SetRSensorRValue(gup_idx,bat_idx -1,r_init, true);
                auto group = groupMgr.GetGroup(gup_idx);
                if(nullptr != group){
                    auto bat = group->GetBattery(bat_idx);{
                        if (nullptr != bat){
                            bat->SetRInit(r_init);
                        }
                    }
                }
            }
                            configGroup.FileChange();
                configGroup.Save();
        }
        catch (const std::exception& e) {
            rJson["error_code"] = "99";
            rJson["error_msg"] = "Set Failed, param error";
            res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
            return;
        }
        rJson["error_code"] = "00";
        rJson["error_msg"] = "Succeed";
    }
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

void handleGroupRinit(request& req, response& res) {
    json rJson;
    GroupManager& groupMgr = GroupManager::GetInstance();
    auto& configGroup = ConfigGroup::GetInstance();

    if (req.get_method() == "POST"){
        for (int i = 0; i < XBAT_MAX_GROUP_NUM; i++) {
            auto group = groupMgr.GetGroup(i);
            if(nullptr != group){
                auto size = group->GetBatsSize();
                for(int j = 0; j < size;j++){
                    auto bat = group->GetBattery(j+1);{
                    if (nullptr != bat){
                        float dummy = 1.0f;
                        bat->SetRInit(dummy, true);
                        auto rinfo = bat->GetRInfo();
                        SPDLOG_TRACE("r_init set :{0}  bat:{1}  r_init:{2}", i,j, std::get<1>(rinfo));
                        configGroup.SetRSensorRValue(i,j,std::get<1>(rinfo), true);
                        }
                    }
                }
            }
        }
        configGroup.FileChange();
        configGroup.Save();

        rJson["error_code"] = "00";
        rJson["error_msg"] = "Succeed";
    }
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

void handleGroupNum(request& req, response& res) {
    json jsData;
    json listJson = json::array();
    GroupManager& groupMgr = GroupManager::GetInstance();
    for (int i = 0; i < XBAT_MAX_GROUP_NUM; i++) {
        auto group = groupMgr.GetGroup(i);
        if (group) {
            listJson.push_back(i);
        }
    }

    json rJson;
    jsData["list"] = listJson;
    rJson["data"] = jsData;
    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

void handleGroupDelByPort(request& req, response& res) {
    json jsData;
    int32_t port = req.get_query_value<int32_t>("port");

    GroupManager& groupMgr = GroupManager::GetInstance();
    for (int i = 0; i < XBAT_MAX_GROUP_NUM; i++) {
        auto group = groupMgr.GetGroup(i);
        if (group && group->ContainPort(port)) {
            groupMgr.DelGroup(i);
        }
    }

    json rJson;
    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}


void handleGroupRTest(request& req, response& res) {
//    if (XNorth::NorthManager::GetInstance().GetSleepStatus() != 0) {
//        json rJson;
//        rJson["error_code"] = "99";
//        rJson["error_msg"] = "休眠状态下，手动测试内阻失败";
//        res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
//        return;
//    }
    auto lgv = req.get_header_value("Accept-language");
    std::string lg = {lgv.begin(), lgv.end()};
    auto &language = ConfigLanguage::GetInstance();
    string r_host = (true == is_ssl) ? req.get_conn<cinatra::SSL>()->remote_address() : req.get_conn<cinatra::NonSSL>()->remote_address();
    std::string r_addr = r_host.substr(0, r_host.find(":"));

    auto body = req.body();
    string bodyStr = string(body.begin(), body.end());
    json js = json::parse(bodyStr.c_str());
    int groupId = js["group"].get<int>();
    GroupManager& groupMgr = GroupManager::GetInstance();
    auto groupPtr = groupMgr.GetGroup(groupId);
    if (groupPtr) {
        string errMsg = "";
        int rc = groupPtr->MeasureAllR(1, errMsg,true,lg);
        if (rc != 0) {
            json rJson;
            rJson["error_code"] = to_string(rc);
            rJson["error_msg"] = errMsg;
            res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
        }
    }

    json rJson;
    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
    OpLog::GetInstance().WriteOpLog("admin",  "BAT_MANAGE", "COLLECT_PARAM_SET", r_addr, "MANUAL_XBUS_RTEST", "SUCCESS", "",lg);
}

void handleGroupBatList(request& req, response& res) {
    json jsData;
    GroupManager& groupMgr = GroupManager::GetInstance();
    for (int i = 0; i < XBAT_MAX_GROUP_NUM; i++) {
        auto group = groupMgr.GetGroup(i);
        if (group) {
            json gJs;
            json batList = json::array();
            gJs["group"] = i;
            int batNum = std::get<0>(group->GetGroupData());
            for (int j = 1; j <= batNum; j++) {
                batList.push_back(j);
            }
            gJs["bat_list"] = batList;
            jsData.push_back(gJs);
        }
    }


    json rJson;
    rJson["data"] = jsData;
    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}


void handleHistroyData(request& req, response& res) {
    json rJson;
    int32_t time_start = req.get_query_value<int32_t>("time_start");
    int32_t time_end = req.get_query_value<int32_t>("time_end");
    int32_t type = req.get_query_value<int32_t>("type");
    if (time_start >= time_end || type < 0 || type > 4) {
        rJson["error_code"] = "99";
        rJson["error_msg"] = "Param error";
        res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
        return;
    }

    switch (type) {
        case 0://组电压
        case 1://组电流
        {
            auto s = req.get_query_value("group_list");
            string groupStr = string(s.begin(), s.end());
            if (groupStr.empty()) {
                rJson["error_code"] = "99";
                rJson["error_msg"] = "Param group_list error";
                res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
                return;
            }
            vector <string> vStr;
            vStr = UtilString::splitString(groupStr, "-");
            if (vStr.size() == 0) {
                vStr.push_back(groupStr);
            }
            std::list<std::pair<int, int>> spotList;
            for (auto &s : vStr) {
                spotList.push_back(make_pair(atoi(s.c_str()), 0));
            }

            res.set_status_and_content(status_type::ok,
                                       HistoryDataManager::GetInstance().SearchRecData(time_start, time_end, type, spotList),
                                       req_content_type::json);
            return;
        }
        case 2://电压
        case 3://内阻
        case 4://温度
        {
            auto s = req.get_query_value("bat_list");
            string batStr = string(s.begin(), s.end());
            if (batStr.empty()) {
                rJson["error_code"] = "99";
                rJson["error_msg"] = "Param bat_list error";
                res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
                return;
            }

            vector <string> vStr;
            vStr = UtilString::splitString(batStr, "-");
            if (vStr.size() == 0) {
                vStr.push_back(batStr);
            }

            std::list<std::pair<int, int>> spotList;
            for (auto &s : vStr) {
                int group = atoi(s.substr(0, s.find("_")).c_str());
                int bat = atoi(s.substr(s.rfind("_") + 1).c_str());
                spotList.push_back(make_pair(group, bat));
            }

            res.set_status_and_content(status_type::ok,
                    HistoryDataManager::GetInstance().SearchRecData(time_start, time_end, type, spotList),
                    req_content_type::json);
            return;
        }
        default:
            rJson["error_code"] = "99";
            rJson["error_msg"] = "Param error";
            res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
            return;
    }
}

void HandleExportCapCheckRecord(request& req, response& res, const std::string&lg) {
    json rJson;

    int64_t tm = req.get_query_value<int64_t>("time_start");

    std::string rcd_file = Capacity::RecordManager::GetInstance().GetRecordFile(tm);
    SPDLOG_ERROR("++++++++++++++++ record file:{0}", rcd_file);

    if (access(rcd_file.c_str(), F_OK) != 0) {
        rJson["error_code"] = "99";
        rJson["error_msg"] = "record file does not exit";
        res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
        return;
    }


    string fileDir = ConfigSystem::GetInstance().CurrentDir() + "www/download/";
    if (access(fileDir.c_str(), F_OK) != 0) {
        mkdir(fileDir.c_str(), S_IRWXU | S_IRGRP | S_IXGRP);
    }
    std::string dst_file = fileDir + "cap_check_record.xlsx";
    if (access(dst_file.c_str(), F_OK) == 0) {
        remove(fileDir.c_str());
    }

    std::ifstream src(rcd_file.c_str() , std::ios::binary);
    std::ofstream dst(dst_file.c_str(), std::ios::binary);
    dst << src.rdbuf();
    rJson["error_code"] = "00";
    rJson["error_msg"] = "success";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

static int64_t tm_ex_his = 0;
void HandleExportHistory(request& req, response& res, const std::string&lg) {
    int64_t tm_now = std::time(NULL);
    if(0!= tm_ex_his && tm_now - tm_ex_his <3){
        return;
    }
    tm_ex_his = tm_now;

    json rJson;
    int32_t time_start = req.get_query_value<int32_t>("time_start");
    int32_t time_end = req.get_query_value<int32_t>("time_end");
    int32_t type = req.get_query_value<int32_t>("type");
    if (time_start >= time_end || type < 0 || type > 4) {
        rJson["error_code"] = "99";
        rJson["error_msg"] = "Param error";
        res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
        return;
    }

    string fileDir = ConfigSystem::GetInstance().CurrentDir() + "www/download/";

    if (access(fileDir.c_str(), F_OK) != 0) {
        mkdir(fileDir.c_str(), S_IRWXU | S_IRGRP | S_IXGRP);
    }
    fileDir += "history_data.csv";
    if (access(fileDir.c_str(), F_OK) == 0) {
        remove(fileDir.c_str());
    }
    // if(nullptr == req.get_session().lock()){
    //     return;
    // }
    string context = "";

    auto &language = ConfigLanguage::GetInstance();
    string r_host = (true == is_ssl) ? req.get_conn<cinatra::SSL>()->remote_address() : req.get_conn<cinatra::NonSSL>()->remote_address();
    std::string r_addr = r_host.substr(0, r_host.find(":"));

    auto SaveFile = [&] () {
        fstream out(fileDir, ios::out | ios::binary | ios::app);
        if (out.is_open()) {
            out.write(context.c_str(), context.size());
            out.close();
            context = "";
        }
    };

    switch (type) {
        case 0://组电压
        case 1://组电流
        {
            auto s = req.get_query_value("group_list");
            string groupStr = string(s.begin(), s.end());
            if (groupStr.empty()) {
                rJson["error_code"] = "99";
                rJson["error_msg"] = "Param group_list error";
                res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
                OpLog::GetInstance().WriteOpLog("admin", "HISTORY_DATA", "HISTORY_DATA", r_addr,"EXPORT",  "FAILED", "",lg);
                return;
            }
            vector <string> vStr;
            vStr = UtilString::splitString(groupStr, "-");
            if (vStr.size() == 0) {
                vStr.push_back(groupStr);
            }

            context = type == 0 ? (language.Get(lg,"V") + "\n") : (language.Get(lg,"I") +"\n");//"电压\n" : "电流\n ";

            std::list<std::pair<int, int>> spotList;
            for (auto &s : vStr) {
                int iGroup = atoi(s.c_str());
                context += ","+language.Get(lg,"GROUP") + to_string(iGroup + 1);   //",组"
                spotList.push_back(make_pair(iGroup, 0));
            }
            context += "\n";

            map<int, map<int, float>> dataMap;
            HistoryDataManager::GetInstance().SearchRecData(time_start, time_end, type, spotList, dataMap);

            for (auto &m : dataMap) {
                int t = m.first;
                context += UtilTime::TimestampToString((time_t)t, 0);
                for (auto &p : spotList) {
                    context += ",";
                    auto r = m.second.find(p.first);
                    if (r != m.second.end() && r->second > ERROR_DATA_VALUE+1) {
                        if (type == 0) {
                            context += fmt::format("{:.{}f}", r->second, 3);
                        } else {
                            context += fmt::format("{:.{}f}", r->second, 2);
                        }
                    }
                }
                context += "\n";

                if (context.size() > 4194304) {//4k
                    SaveFile();
                    context = "";
                }
            }
            if (context != "") {
                SaveFile();
            }
            return;
        }
        case 2://电压
        case 3://内阻
        case 4://温度
        {
            auto s = req.get_query_value("bat_list");
            string batStr = string(s.begin(), s.end());
            if (batStr.empty()) {
                rJson["error_code"] = "99";
                rJson["error_msg"] = "Param bat_list error";
                res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
                OpLog::GetInstance().WriteOpLog("admin", "HISTORY_DATA", "HISTORY_DATA", r_addr,"EXPORT", "FAILED", "",lg);
                return;
            }

            vector <string> vStr;
            vStr = UtilString::splitString(batStr, "-");
            if (vStr.size() == 0) {
                vStr.push_back(batStr);
            }

            if (type == 2) {
                context = language.Get(lg,"V") + "\n";//"电压\n";
            } else if (type == 3) {
                context =language.Get(lg,"R") + "\n";  // "内阻\n";
            } else {
                context = language.Get(lg,"TEMP") + "\n"; //"温度\n";
            }

            std::list<std::pair<int, int>> spotList;
            for (auto &s : vStr) {
                int group = atoi(s.substr(0, s.find("_")).c_str());
                int bat = atoi(s.substr(s.rfind("_") + 1).c_str());
//                context += ",组" + to_string(group + 1) + "-编号" + to_string(bat);
                context += "," + language.Get(lg,"GROUP") + to_string(group + 1) + "-" + language.Get(lg,"NUMBER") + to_string(bat);
                spotList.push_back(make_pair(group, bat));
            }
            context += "\n";

            map<int, map<int, float>> dataMap;
            HistoryDataManager::GetInstance().SearchRecData(time_start, time_end, type, spotList, dataMap);

            for (auto &m : dataMap) {
                int t = m.first;
                context += UtilTime::TimestampToString((time_t)t, 0);
                for (auto &p : spotList) {
                    context += ",";
                    int id = (p.first << 16) | p.second;
                    auto r = m.second.find(id);
                    if (r != m.second.end() && r->second > ERROR_DATA_VALUE+1) {
                        switch (type) {
                            case 2://电压
                                context += fmt::format("{:.{}f}", r->second, 3);
                                break;
                            case 3://内阻
                                context += fmt::format("{:.{}f}", r->second, 2);
                                break;
                            case 4://温度
                                context += fmt::format("{:.{}f}", r->second, 1);
                                break;
                        }
                    }
                }
                context += "\n";

                if (context.length() > 4194304) {//4k
                    SaveFile();
                    context = "";
                }
            }

            if (context != "") {
                SaveFile();
            }
            return;
        }
        default:
            rJson["error_code"] = "99";
            rJson["error_msg"] = "Param error";
            res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
            OpLog::GetInstance().WriteOpLog("admin",  "HISTORY_DATA", "HISTORY_DATA", r_addr,"EXPORT", "FAILED", "",lg);
            return;
    }
    // OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "HISTORY_DATA"), language.Get(lg, "HISTORY_DATA"), r_addr,
    //                         language.Get(lg, "EXPORT"), language.Get(lg, "SUCCESS"), "");
}

static int64_t last_calif = 0;
void handleCaliFile(request& req, response& res, const std::string&lg) {
    int64_t tm_now = std::time(NULL);
    if(0!= last_calif && tm_now - last_calif <3){
        return;
    }
    last_calif = tm_now;

    string fileDir = ConfigGlobal::GetInstance().CurrentDir() + "/www/download/";
    if (access(fileDir.c_str(), F_OK) != 0) {
        mkdir(fileDir.c_str(), S_IRWXU | S_IRGRP | S_IXGRP);
    }
    fileDir += "sensor_cali.csv";

    if (access(fileDir.c_str(), F_OK) == 0) {
        remove(fileDir.c_str());
    }

    // if(nullptr == req.get_session().lock()){
    //     return;
    // }
    auto stamp2time = [=] (int ts) {
        time_t tick = (time_t) (ts);
        struct tm tm;
        char s[40] = {0};
        tm = *localtime(&tick);
        strftime(s, sizeof(s), "%Y-%m-%d %H:%M:%S", &tm);
        string str(s);
        return str;
    };
    //string content = "端口号,电池组号,模块类型,模块编号,校准内容,导出值,导出时间,导入值\n";
    auto &language = ConfigLanguage::GetInstance();
    string content = language.Get(lg, "CALI_CSV_HEAD");

    GroupManager& groupMgr = GroupManager::GetInstance();
    for (int i = 0; i < XBAT_MAX_GROUP_NUM; i++) {
        auto group = groupMgr.GetGroup(i);
        if (group) {
            auto data = group->GetGroupData();
            auto batNum = std::get<0>(data);
            for (int j = 1; j <= batNum; j++) {
                auto bat = group->GetBattery(j);
                if (bat) {
                    auto[v, t, r, vTime, rTime, rUpdate, tRate] = bat->GetMeasureData();
                    string vStr = v < ERROR_DATA_VALUE + 1 ? "-" : fmt::format("{:.{}f}", v, 3);
                    string tStr = t < ERROR_DATA_VALUE + 1 ? "-" : fmt::format("{:.{}f}", t, 1);
                    string rStr = r < ERROR_DATA_VALUE + 1 ? "-" : fmt::format("{:.{}f}", r, 3);

                    string msTime = stamp2time(vTime);
                    string msRTime = stamp2time(rTime);
                    string gStr = "XBUS" + to_string(bat->GetPort()+1) + "," + to_string(i+1);
                    // content += gStr + ",内阻采集模块," + to_string(j) + ",电压0," + vStr + "," + msTime + ",\n";
                    // content += gStr + ",内阻采集模块," + to_string(j) + ",内阻1," + rStr + "," + msRTime + ",\n";
                    // content += gStr + ",内阻采集模块," + to_string(j) + ",温度2," + tStr + "," + msTime + ",\n";
                    content += gStr + ","+ language.Get(lg,"R_MODEL") +"," + to_string(j) + "," + language.Get(lg,"V") +"0," + vStr + "," + msTime + ",\n";
                    content += gStr + ","+ language.Get(lg,"R_MODEL") +"," + to_string(j) + "," + language.Get(lg,"R") + "1," + rStr + "," + msRTime + ",\n";
                    content += gStr + ","+ language.Get(lg,"R_MODEL") +"," + to_string(j) + "," + language.Get(lg,"TEMP") +"2," + tStr + "," + msTime + ",\n";
                }
            }

        }
    }

    int fd = open(fileDir.c_str(), O_RDWR | O_CREAT, 0660);
    if (fd >= 0) {
        write(fd, content.c_str(), content.size());
        ::close(fd);
        system("sync");
    }
    // string r_host = (true == is_ssl) ? req.get_conn<cinatra::SSL>()->remote_address() : req.get_conn<cinatra::NonSSL>()->remote_address();
    // std::string r_addr = r_host.substr(0, r_host.find(":"));
    // OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "BAT_MANAGE"), language.Get(lg, "MOD_CALI"), r_addr,
    //                         language.Get(lg, "BATCH_EXPORT"), language.Get(lg, "SUCCESS"), "");

}

void handleCaliFileImport(request& req, response& res) {
    json rJson;
    string r_host = (true == is_ssl) ? req.get_conn<cinatra::SSL>()->remote_address() : req.get_conn<cinatra::NonSSL>()->remote_address();
    std::string r_addr = r_host.substr(0, r_host.find(":"));
    std::string op_str = "SUCCESS";
    auto &language = ConfigLanguage::GetInstance();
    auto lgv = req.get_header_value("Accept-language");
    std::string lg = {lgv.begin(), lgv.end()};

    //保存文件
    auto &files = req.get_upload_files();
    string filePath = ConfigGlobal::GetInstance().GetUploadPath() + "/sensor_cali.csv";
    if (access(filePath.c_str(), F_OK) == 0) {
        ::remove(filePath.c_str());
    }

    for (auto &file : files) {
        std::string full_file = file.get_file_path();
        auto type_pos = full_file.find_last_of(".");
        std::string file_type = full_file.substr(type_pos+1);
        struct stat s_info;
        stat(full_file.c_str(), &s_info);
        if("csv" != file_type || s_info.st_size >= 1024*1024) {
            rJson["error_code"] = "99";
            rJson["error_msg"] = "upgrade file type != csv or file bigger than 1M";
            res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
            ::remove(full_file.c_str());
            // OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "BAT_MANAGE"), language.Get(lg, "MOD_CALI"), r_addr,
            //                 language.Get(lg, "BATCH_EXPORT")+"sensor_cali.csv", language.Get(lg, "FAILED_NOT_CSV"), "");
            return;
        }
        rename( file.get_file_path().c_str(), filePath.c_str());
    }

    int successNum = 0;//校准成功数量
    int rowIndex = 0;//行号
    list<int> fIndexList;//校准失败行数
    GroupManager& groupMgr = GroupManager::GetInstance();

    list<tuple<int, float, shared_ptr<Sensor>, int>> caliList;
    int groupArr[XBAT_MAX_GROUP_NUM] = {0};//记录内阻校准的组，将校准后的值写入文件
    do {
        //解析csv
        CsvParser *csvparser = CsvParser_new(filePath.c_str(), ",", 1);
        if (csvparser == nullptr) {
            break;
        }
        //解析字段名称
        const CsvRow *header = CsvParser_getHeader(csvparser);
        if (header == NULL) {
            CsvParser_destroy(csvparser);
            break;
        }
        CsvParser_getFields(header);
        CsvRow *row = nullptr;
        while (row = CsvParser_getRow(csvparser)) {
            rowIndex++;
            const char **rowFields = CsvParser_getFields(row);
            int fieldCount = CsvParser_getNumFields(row);
            if (rowFields == nullptr) {
                CsvParser_destroy_row(row);
                break;
            }
            if(fieldCount < 8){
                break;
            }
            if (rowFields[1] == nullptr || rowFields[3] == nullptr || rowFields[4] == nullptr
                || rowFields[7] == nullptr) {//字段名称参考上面导出时格式内容
                CsvParser_destroy_row(row);
                fIndexList.push_back(rowIndex);
                continue;
            }

            int groupId = atoi(rowFields[1]) -1; //导入时组号要减1 导出时端口号要加1
            if(-1 == groupId) {
                break;
            }

            int index = atoi(rowFields[3]);
            if (index > 255 || index <= 0) {
                CsvParser_destroy_row(row);
                fIndexList.push_back(rowIndex);
                continue;
            }

            string tStr = rowFields[4];
            if(tStr.empty()) {
                CsvParser_destroy_row(row);
                fIndexList.push_back(rowIndex);
                continue;
            }
            tStr = tStr.substr(tStr.size()-1);
            int cmd_type = atoi(tStr.c_str());

            tStr = rowFields[7];
            if(tStr.empty()) {
                CsvParser_destroy_row(row);
                fIndexList.push_back(rowIndex);
                continue;
            }
            float caliValue = atof(tStr.c_str());//Util::UtilString::StringToFloat(tStr);

            shared_ptr<Sensor> sensor = nullptr;
            auto group = groupMgr.GetGroup(groupId);
            if (group) {
                auto bat = group->GetBattery(index);
                if (bat) {
                    sensor = bat->GetSensor();
                }
            }
            if (!sensor) {
                CsvParser_destroy_row(row);
                fIndexList.push_back(rowIndex);
                continue;
            }

            if (cmd_type == 0 && caliValue >= 0 && caliValue <= 60) {//电压校准
                caliList.push_back(make_tuple(cmd_type, caliValue, sensor, 0));
            }
            if (cmd_type == 1 && caliValue >= 0 && caliValue < 100) {
                caliList.push_back(make_tuple(cmd_type, caliValue, sensor, 0));
                string gStr = rowFields[1];
                if (gStr != "-") {
                    int g = atoi(gStr.c_str());
                    if (g >= 0 && g < XBAT_MAX_GROUP_NUM) {
                        groupArr[g-1] = 1;
                    }
                }
            }
            if (cmd_type == 2 && caliValue >= -100 && caliValue <= 100) {
                caliList.push_back(make_tuple(cmd_type, caliValue, sensor, 0));
            }
            CsvParser_destroy_row(row);
        }
        CsvParser_destroy(csvparser);
    } while (false);

    successNum = caliList.size();
    for (auto &item : caliList) {
        auto[cmd_type, caliValue, sensor, rc] = item;
        std::this_thread::sleep_for(10ms);
        switch (cmd_type) {
            case 0: rc = sensor->Restore(0x20); break;
            case 1: rc = sensor->Restore(0x21); break;//TODO 此处没有对内阻校准做限制（温度、时间）
            case 2: rc = sensor->Restore(0x22); break;
            default: break;
        }
        std::get<3>(item) = rc;
    }

    std::this_thread::sleep_for(3000ms);
    for (auto &item : caliList) {
        auto[cmd_type, caliValue, sensor, rc] = item;
        if (rc != 0) continue;//恢复出厂设置失败的，则不进行校准
        std::this_thread::sleep_for(10ms);
        switch (cmd_type) {
            case 0: sensor->CaliV(caliValue, false); break;
            case 1: sensor->CaliR(caliValue, false); break;
            case 2: sensor->CaliT(caliValue, false); break;
            default: break;
        }
    }

    std::this_thread::sleep_for(1000ms);
    for (auto &item : caliList) {
        auto[cmd_type, caliValue, sensor, rc] = item;
        if (rc != 0) continue;//恢复出厂设置失败的，则不进行校准
        std::this_thread::sleep_for(10ms);
        switch (cmd_type) {
            case 0: sensor->MeasureV(true); break;
            case 2: sensor->MeasureT(true); break;
            default: break;
        }
    }

    for (int i=0; i<XBAT_MAX_GROUP_NUM; i++) {
        auto gPtr = groupMgr.GetGroup(i);
        if (gPtr && groupArr[i] == 1) {
            gPtr->SaveAllBatRValue();
        }
    }

    if (successNum > 0) {
        rJson["error_code"] = "00";
        rJson["error_msg"] = "Succeed";
    } else {
        rJson["error_code"] = "99";
        rJson["error_msg"] = "Failed, csv file illegal";
        op_str = "FAILED";
    }

    json data;
    data["successNum"] = successNum;
    json jList = json::array();
    for (auto i : fIndexList) {
        jList.push_back(i);
    }
    data["fail_list"] = jList;

    rJson["data"] = data;
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
    // OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "BAT_MANAGE"), language.Get(lg, "MOD_CALI"), r_addr,
    //                         language.Get(lg, "BATCH_EXPORT")+"sensor_cali.csv", language.Get(lg, op_str), "");
}

void handleDischarge(request& req, response& res) {
    int32_t number = req.get_query_value<int32_t>("page");
    int32_t size = req.get_query_value<int32_t>("size");
    int32_t group = req.get_query_value<int32_t>("group");

    int64_t start_time = 0;
    if (!req.get_query_value("time_start").empty()) {
        start_time = req.get_query_value<int64_t>("time_start");
    }
    int64_t end_time = 0;
    if (!req.get_query_value("time_end").empty()) {
        end_time = req.get_query_value<int64_t>("time_end");
    }

    auto lgv = req.get_header_value("Accept-language");
    std::string lg = {lgv.begin(), lgv.end()};

    json rJson;
    // if (time_end < time_start) {
    //     rJson["error_code"] = "99";
    //     rJson["error_msg"] = "Time param error";
    //     res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
    //     return;
    // }
    int action = 0;
    if (!req.get_query_value("action").empty()) {
        action = req.get_query_value<int>("action");
    }

    auto& mgr = DischargeManager::GetInstance();
    //增加手动删除放电记录的后门url,以便不时之需
    if(2 == action){
        mgr.DelDischarge (group, start_time);
    }else{
        rJson["data"] = mgr.GetJson(group, size, number, start_time, end_time);
    }
    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

void handleRTestRecord(request& req, response& res) {
    int32_t page = req.get_query_value<int32_t>("page");
    int32_t size = req.get_query_value<int32_t>("size");
    int32_t group = req.get_query_value<int32_t>("group");


    auto lgv = req.get_header_value("Accept-language");
    std::string lg = {lgv.begin(), lgv.end()};

    json rJson;

    int action = 0;
    if (!req.get_query_value("action").empty()) {
        action = req.get_query_value<int>("action");
    }
    int64_t start_time = 0;
    if (!req.get_query_value("start_time").empty()) {
        start_time = req.get_query_value<int64_t>("start_time");
    }

    auto& mgr = RTestRecordManager::GetInstance();
    //增加手动删除放录的后门url,以便不时之需
    if(2 == action){
        mgr.DeleteRecord(group, start_time);
    }else{
        rJson["data"] = mgr.GetJson(group,size, page);
    }
    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}


void handleCheckCap(request& req, response& res) {
    auto lgv = req.get_header_value("Accept-language");
    std::string lg = {lgv.begin(), lgv.end()};

    json rJson;

    auto& mgr = Capacity::CapacityCheck::GetInstance();
    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}


void handleCapCheckKdTest(request& req, response& res) {
    auto lgv = req.get_header_value("Accept-language");
    std::string lg = {lgv.begin(), lgv.end()};

    int32_t group = req.get_query_value<int32_t>("group");

    json rJson;
    auto[aa,bb] = Capacity::DcManager::GetInstance().GetDcCount();
    int dc_cc = aa + bb;
    if(0 == dc_cc){
        rJson["error_code"] = "-98";
        rJson["error_msg"] = "no dcdc detect";
        res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
        return;
    }

    auto& mgr = Capacity::CapacityCheck::GetInstance();
    mgr.KdCheck(group);
    // if(false == mgr.PreCheck(group)){
    //     rJson["error_code"] = "99";
    //     rJson["error_msg"] = "PreCheck failed!!!";
    // }else{
        // mgr.StartKdCheck(group);
        rJson["error_code"] = "00";
        rJson["error_msg"] = "Succeed";
    // }

    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}


void handleCapCheckStart(request& req, response& res) {
    json rJson;
    auto[aa,bb] = Capacity::DcManager::GetInstance().GetDcCount();
    int dc_cc = aa + bb;
    if(0 == dc_cc){
        rJson["error_code"] = "-98";
        rJson["error_msg"] = "no dcdc detect";
        res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
        return;
    }

    auto lgv = req.get_header_value("Accept-language");
    std::string lg = {lgv.begin(), lgv.end()};

    int32_t group = req.get_query_value<int32_t>("group");

    string r_host = (true == is_ssl) ? req.get_conn<cinatra::SSL>()->remote_address() : req.get_conn<cinatra::NonSSL>()->remote_address();
    std::string r_addr = r_host.substr(0, r_host.find(":"));

    auto& mgr = Capacity::CapacityCheck::GetInstance();
    mgr.CapCheck(group, r_addr);
    // if(false == mgr.PreCheck(group)){
    //     rJson["error_code"] = "99";
    //     rJson["error_msg"] = "PreCheck failed!!!";
    // }else{
        rJson["error_code"] = "00";
        rJson["error_msg"] = "Succeed";
    // }
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

void handleCapCheckStop(request& req, response& res) {
    json rJson;
    auto[aa,bb] = Capacity::DcManager::GetInstance().GetDcCount();
    int dc_cc = aa + bb;
    if(0 == dc_cc){
        rJson["error_code"] = "-98";
        rJson["error_msg"] = "no dcdc detect";
        res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
        return;
    }
    auto lgv = req.get_header_value("Accept-language");
    std::string lg = {lgv.begin(), lgv.end()};

    int32_t group = req.get_query_value<int32_t>("group");

    auto& mgr = Capacity::CapacityCheck::GetInstance();
    mgr.StopCheck(group);
    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

void handleCapCheckDebugParam(request& req, response& res) {
    auto lgv = req.get_header_value("Accept-language");
    std::string lg = {lgv.begin(), lgv.end()};

    float i_target = req.get_query_value<float>("i_target");
    float v_step = req.get_query_value<float>("v_step");
    Capacity::DebugParam pm;
    pm.i_target = i_target;
    pm.v_step = v_step;

    json rJson;

    // Capacity::CapacityCheck::GetInstance().SetDebugParam(pm);
    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

void handleCapCheckParam(request& req, response& res) {
    json rJson;
    auto[aa,bb] = Capacity::DcManager::GetInstance().GetDcCount();
    int dc_cc = aa + bb;
    if(0 == dc_cc){
        rJson["error_code"] = "-98";
        rJson["error_msg"] = "no dcdc detect";
        res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
        return;
    }

    Capacity::CapacityCheck& cap_mgr = Capacity::CapacityCheck::GetInstance();

    if (req.get_method() == "GET") {
        auto[aa,bb] = Capacity::DcManager::GetInstance().GetDcCount();
        if((aa+bb) == 0){
            rJson["error_code"] = "99";
            rJson["error_msg"] = "no support";
            res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
            return;
        }

        int32_t groupid = -2;
        if (!req.get_query_value("group").empty()) {
            groupid = req.get_query_value<int32_t>("group");
        }
        Capacity::CheckParam param = cap_mgr.GetParam(groupid);
        rJson["group"] = param.group ;
        rJson["i_discharge"] = fmt::format("{:.3f}", param.i_discharge);
        rJson["vol_discharge"] = fmt::format("{:.3f}", param.vol_discharge);
        rJson["v_group_thr"] = fmt::format("{:.3f}", param.v_group_thr);
        rJson["v_bat_thr"] = fmt::format("{:.3f}", param.v_bat_thr);
        rJson["t_bat_thr"] = fmt::format("{:.3f}", param.t_bat_thr);
        rJson["time_discharge"] = fmt::format("{:.3f}", param.time_discharge);
    } else {
        auto body = req.body();
        string bodyStr = string(body.begin(), body.end());
        json js = json::parse(bodyStr.c_str());
        int gid = js["group"].get<int>();
        float i_dis = js["i_discharge"].get<float>();
        float vol_dis = js["vol_discharge"].get<float>();
        float v_grp_thr = js["v_group_thr"].get<float>();
        float v_bat_thr = js["v_bat_thr"].get<float>();
        float t_bat_thr = js["t_bat_thr"].get<float>();
        float time_dis = js["time_discharge"].get<float>();

        Capacity::CheckParam param = {gid, i_dis, vol_dis, v_grp_thr, v_bat_thr, t_bat_thr, time_dis};
        cap_mgr.SetParam(param);
        // auto lgv = req.get_header_value("Accept-language");
        // std::string lg = {lgv.begin(), lgv.end()};
        // auto &language = ConfigLanguage::GetInstance();
        // string r_host = (true == is_ssl) ? req.get_conn<cinatra::SSL>()->remote_address() : req.get_conn<cinatra::NonSSL>()->remote_address();
        // std::string r_addr = r_host.substr(0, r_host.find(":"));
        // OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "BAT_MANAGE"), language.Get(lg, "MOD_GROUP"), r_addr,
        //                             language.Get(lg, "SOC_PARAM_EXPORT"), language.Get(lg, "SUCCESS"), "");
    }

    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

void handleCapCheckDetail(request& req, response& res) {
    json rJson;
    GroupManager& group_mgr = GroupManager::GetInstance();
    auto[aa,bb] = Capacity::DcManager::GetInstance().GetDcCount();
    int dc_cc = aa + bb;
    if(0 == dc_cc){
        rJson["error_code"] = "-98";
        rJson["error_msg"] = "no dcdc detect";
        res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
        return;
    }
    Capacity::CapacityCheck& cap_mgr = Capacity::CapacityCheck::GetInstance();

    if (req.get_method() == "GET") {
        int32_t groupid = -2;
        if (!req.get_query_value("group").empty()) {
            groupid = req.get_query_value<int32_t>("group");
        }

        json groupJson;
        json devJson;
        json dataJson;
        auto group = group_mgr.GetGroup(groupid);
        if(nullptr != group) {
            Capacity::CapCheckInfo info = cap_mgr.GetCheckInfo(groupid);
            // Capacity::CapCheckInfo info;
            groupJson["time_start"] = info.time_start;
            groupJson["time_stop"] = info.time_stop;
            groupJson["time_len"] = info.tm_dis / 3600.0;
            if(-99999 == info.tm_dis){
                groupJson["time_len"] = info.tm_dis;
            }
            groupJson["volume_total"] = info.volume;
            groupJson["volume_dis"] = info.volume_dis / 3600;
            groupJson["v_group"] = info.v_group;
            groupJson["i_group"] = info.i_group;
            groupJson["v_bat_min"] = info.v_bat_min;
            groupJson["t_bat_max"] = info.t_bat_max;
            groupJson["v_bus"] = info.v_bus;
            groupJson["soh"] =  info.soh;
            groupJson["i_load"] = info.i_load;
            groupJson["error"] = Capacity::CapCheckFailedName[info.check_failed];
            //
            int g_c_s = group->GetGroupChargeStatus();
            switch (g_c_s){
                case 0:
                case 1:
                case 2:
                case 3:
                case 4:
                    devJson["k1_status"] = 1;       //闭合
                    devJson["k2_k3_status"] = 0;    //段开
                    break;
                case 5:
                    devJson["k2_k3_status"] = 1;
                    if(Capacity::CapCheckStates::K1K2 == info.check_status){
                        devJson["k1_status"] = 1;       //闭合
                    }else{
                        devJson["k1_status"] = 0;
                    }
                    break;
                case 6:
                case 8:
                    devJson["k1_status"] = 0;       //开
                    devJson["k2_k3_status"] = 1;    //合
                    break;
                case 7:
                    devJson["k1_status"] = 0;
                    devJson["k2_k3_status"] = 0;
                    break;
                default:
                    devJson["k1_status"] = 0;       //开
                    devJson["k2_k3_status"] = 1;    //合
                    break;
            }

            devJson["status"] = group->GetGroupChargeStatus();
            devJson["temperature"] = info.temp_inner;
            devJson["r_k1"] = info.r_k1;
            devJson["i_k1"] = info.i_k1;
            if("-" == info.alarm_k1){
                devJson["alarm_k1"] = -99999;
            }else{
                devJson["alarm_k1"] = (info.alarm_k1 == "正常") ? 0:1;
            }
            devJson["v_d1"] = info.v_d1;
            devJson["i_d1"] = info.i_d1;
            if("-" == info.alarm_d1){
                devJson["alarm_d1"] = -99999;
            }else{
                devJson["alarm_d1"] = (info.alarm_d1 == "正常") ? 0:1;
            }
            dataJson["group_info"] = groupJson;
            dataJson["cap_check_device"] = devJson;
            rJson["data"] = dataJson;
            rJson["error_code"] = "00";
            rJson["error_msg"] = "Succeed";
        }else{
            rJson["error_code"] = "-99";
            rJson["error_msg"] = "Group null";            
        }
    }
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}



void handleCapCheckCali(request& req, response& res) {
    json rJson;
    auto[aa,bb] = Capacity::DcManager::GetInstance().GetDcCount();
    int dc_cc = aa + bb;
    if(0 == dc_cc){
        rJson["error_code"] = "-98";
        rJson["error_msg"] = "no dcdc detect";
        res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
        return;
    }
    GroupManager& groupMgr = GroupManager::GetInstance();
    if (req.get_method() == "GET") {
        // int32_t groupid = -2;
        // if (!req.get_query_value("group").empty()) {
        //     groupid = req.get_query_value<int32_t>("group");
        // }
        // //0: 0点校准 1 恢复出厂  2 二次校准
        // int32_t type = 0;
        // type = req.get_query_value("type");

        // json jsList = json::array();
        // for (int i = 0; i < XBAT_MAX_GROUP_NUM; i++) {
        //     auto group = groupMgr.GetGroup(i);
        //     if (group &&(-2 == groupid || groupid == group->GetGroupIndex())) {
        //         jsList.push_back(group->GetParam());
        //     }
        // }
    } else {
        auto body = req.body();
        string bodyStr = string(body.begin(), body.end());
        json js = json::parse(bodyStr.c_str());
        int32_t gid = js["group"].get<int32_t>();
        int32_t type = js["type"].get<int32_t>();
        int32_t index = js["index"].get<int32_t>();
        float value = 0;
        float value_new = 0;

        if (js.find("value") != js.end()) {
            value = js["value"].get<float>();
        }
        // int32_t gid = req.get_query_value<int32_t>("group");
        // //0: 0点校准 1 恢复出厂  2 二次校准
        // int32_t type = req.get_query_value<int32_t>("cali_type");
        // float value = req.get_query_value<float>("value");
        auto group = groupMgr.GetGroup(gid);
        if(nullptr != group){
            value_new = group->CaliAi(type, value);
        }else{
            rJson["error_code"] = "-99";
            rJson["error_msg"] = "Failed to get group";
            rJson["data"] = js;
        }
        js["value"] = value_new;
        rJson["data"] = js;
    }

    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

void handleCapCheckRecordList(request& req, response& res) {
    json rJson;
    auto[aa,bb] = Capacity::DcManager::GetInstance().GetDcCount();
    int dc_cc = aa + bb;
    if(0 == dc_cc){
        rJson["error_code"] = "-98";
        rJson["error_msg"] = "no dcdc detect";
        res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
        return;
    }

    int32_t page = req.get_query_value<int32_t>("page");
    int32_t size = req.get_query_value<int32_t>("size");
    int32_t group = req.get_query_value<int32_t>("group");


    auto lgv = req.get_header_value("Accept-language");
    std::string lg = {lgv.begin(), lgv.end()};

    json jsData;
    json jsList = json::array();

    int action = 0;
    if (!req.get_query_value("action").empty()) {
        action = req.get_query_value<int>("action");
    }
    int64_t start_time = 0;
    if (!req.get_query_value("start_time").empty()) {
        start_time = req.get_query_value<int64_t>("start_time");
    }

    auto& mgr = Capacity::RecordManager::GetInstance();
    //增加手动删除放录的后门url,以便不时之需
    if(2 == action){
        mgr.DeleteRecord(group, start_time);
    }else{
        auto rds = mgr.GetRecords(group,size, page);
        for(auto &r : rds){
            json js;
            json record;
            record["group"] = r->group;
            record["time_start"] = r->tm_start;
            record["time_stop"] = r->tm_end;
            record["time_len"] = fmt::format("{:.3f}", r->tm_len);
            record["volume"] =fmt::format("{:.3f}", r->volume);
            record["ip"] = Util::UtilString::IpToStr(r->ip);
            record["v_group_stop"] = fmt::format("{:.3f}", r->v_group_stop );
            record["v_bat_stop"] = fmt::format("{:.3f}", r->v_bat_min_stop );
            record["reason"] =r->reason < 28 ? Capacity::CapCheckFailedName[r->reason] : Capacity::CapCheckFailedName[0];
            json param;
            param["i_discharge"] = fmt::format("{:.3f}", r->param.i_discharge);
            param["vol_discharge"] = fmt::format("{:.3f}", r->param.vol_discharge);
            param["v_group_thr"] = fmt::format("{:.3f}", r->param.v_group_thr);
            param["v_bat_thr"] = fmt::format("{:.3f}", r->param.v_bat_thr);
            param["t_bat_thr"] = fmt::format("{:.3f}", r->param.t_bat_thr);
            param["time_discharge"] = fmt::format("{:.3f}", r->param.time_discharge);

            js["record"] = record;
            js["param"] = param;
            jsList.push_back(js);
        }
    }
    jsData["list"] = jsList;
    rJson["data"] = jsData;
    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

void handleCapCheckRecordDetail(request& req, response& res) {
    json rJson;
    auto[aa,bb] = Capacity::DcManager::GetInstance().GetDcCount();
    int dc_cc = aa + bb;
    if(0 == dc_cc){
        rJson["error_code"] = "-98";
        rJson["error_msg"] = "no dcdc detect";
        res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
        return;
    }

    int64_t tm = req.get_query_value<int64_t>("time");

    auto lgv = req.get_header_value("Accept-language");
    std::string lg = {lgv.begin(), lgv.end()};

    json jsData;
    json jsGroupList = json::array();
    json jsBatList = json::array();

    auto& mgr = Capacity::RecordManager::GetInstance();
    auto groupvs = mgr.GetGroupVPoints(tm);
    for(auto &r : groupvs){
        json js;
        js["v_bus"] = r->v_bus;
        js["v_group"] = r->v_group;
        js["time"] = r->tm;
        jsGroupList.push_back(js);
    }

    auto batvs = mgr.GetBatVPoints(tm);
    for(auto &r : batvs){
        json js;
        js["index"] = r->no;
        js["v"] = r->v;
        jsBatList.push_back(js);
    }

    jsData["GroupList"] = jsGroupList;
    jsData["BatList"] = jsBatList;

    rJson["data"] = jsData;
    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}


void InitGroupManager(std::shared_ptr<cinatra::http_server> server) {
    if(nullptr == server){
        SPDLOG_ERROR("init server null");
        return;
    }
    is_ssl = false;
    server->set_http_handler<GET>("/api/v3/bat/group/list", handleGroupList,check_host{});//电池组 - 获取列表
    server->set_http_handler<GET, POST, DEL>("/api/v3/bat/group", handleGroup, check_host{}, log_user{});//电池组 - 获取单个电池组信息/新增/更改/删除
    server->set_http_handler<POST>("/api/v3/bat/group/param_import", handleImportParam, check_host{}, log_user{});//电池组 - 导入放电参数
    server->set_http_handler<GET>("/api/v3/bat/group/param_export", handleExportParam,check_host{});//电池组 - 导出放电参数
    server->set_http_handler<GET>("/api/v3/bat/group/number_list", handleGroupIdByPort,check_host{});//获取端口号下当前组号列表
    server->set_http_handler<GET, POST>("/api/v3/bat/param/r_collect", handleGroupCollectR, check_host{}, log_user{});//内阻参数
    server->set_http_handler<GET, POST>("/api/v3/bat/param/h_collect", handleGroupCollectH, check_host{}, log_user{});//高级参数
    server->set_http_handler<POST>("/api/v3/bat/param/collect/r_test", handleGroupRTest, check_host{}, log_user{});//手动内阻测试
    server->set_http_handler<GET, POST, DEL>("/api/v3/bat/alarm/threshold", handleGroupThreshold, check_host{}, log_user{});//告警阈值
    server->set_http_handler<POST>("/api/v3/bat/alarm/import", handleImportThreshold, check_host{}, log_user{});//导入告警文件
    server->set_http_handler<GET>("/api/v3/bat/data/group/summary", handleGroupSummary,check_host{});//电池组 - 概要信息
    server->set_http_handler<GET, POST>("/api/v3/bat/data/group/detail", handleGroupDetail,check_host{});//电池组 - 详细信息
    server->set_http_handler<GET>("/api/v3/bat/data/group_num", handleGroupNum,check_host{});//获取电池组号
    server->set_http_handler<DEL>("/api/v3/bat/port/group", handleGroupDelByPort, check_host{}, log_user{});//清除端口下组
    server->set_http_handler<GET>("/api/v3/bat/history_data/all_bat", handleGroupBatList,check_host{});//获取网关组和电池节
    server->set_http_handler<GET>("/api/v3/bat/history_data", handleHistroyData,check_host{});//set all sleep status
    server->set_http_handler<POST>("/api/v3/bat/cali/import", handleCaliFileImport, check_host{}, log_user{});//批量校准
    server->set_http_handler<POST>("/api/v3/bat/data/group/r_init", handleGroupRinit,check_host{});//初始值设置
    //discharge
    server->set_http_handler<GET>("/api/v4/bat/data/group/discharge", handleDischarge, check_host{},log_user{});  //放电记录
    server->set_http_handler<GET>("/api/v4/bat/data/group/r_test_record", handleRTestRecord, check_host{},log_user{});
//for cap_check test only
    server->set_http_handler<GET>("/api/v4/bat/group/cap_check/test", handleCheckCap, check_host{},log_user{});
    server->set_http_handler<GET, POST>("/api/v4/bat/group/cap_check/debug_param", handleCapCheckDebugParam, check_host{},log_user{});

    server->set_http_handler<GET, POST>("/api/v4/bat/group/cap_check/param", handleCapCheckParam, check_host{},log_user{});
    server->set_http_handler<GET, POST>("/api/v4/bat/group/cap_check/kd_test", handleCapCheckKdTest, check_host{},log_user{});
    server->set_http_handler<GET, POST>("/api/v4/bat/group/cap_check/start", handleCapCheckStart, check_host{},log_user{});
    server->set_http_handler<GET, POST>("/api/v4/bat/group/cap_check/stop", handleCapCheckStop, check_host{},log_user{});
    server->set_http_handler<GET, POST>("/api/v4/bat/group/cap_check/detail", handleCapCheckDetail, check_host{},log_user{});
    server->set_http_handler<GET, POST>("/api/v4/bat/group/cap_check/history/list", handleCapCheckRecordList, check_host{},log_user{});
    server->set_http_handler<GET, POST>("/api/v4/bat/group/cap_check/history/detail", handleCapCheckRecordDetail, check_host{},log_user{});
    server->set_http_handler<GET, POST>("/api/v4/bat/group/cap_check/Cali", handleCapCheckCali, check_host{},log_user{});
}

void InitGroupManagerSsl(std::shared_ptr<cinatra::http_ssl_server> server){
    if(nullptr == server){
        SPDLOG_ERROR("init server null");
        return;
    }
    is_ssl = true;
    server->set_http_handler<GET>("/api/v3/bat/group/list", handleGroupList,check_host{});//电池组 - 获取列表
    server->set_http_handler<GET, POST, DEL>("/api/v3/bat/group", handleGroup, check_host{}, log_user{});//电池组 - 获取单个电池组信息/新增/更改/删除
    server->set_http_handler<POST>("/api/v3/bat/group/param_import", handleImportParam, check_host{}, log_user{});//电池组 - 导入放电参数
    server->set_http_handler<GET>("/api/v3/bat/group/param_export", handleExportParam,check_host{});//电池组 - 导出放电参数
    server->set_http_handler<GET>("/api/v3/bat/group/number_list", handleGroupIdByPort,check_host{});//获取端口号下当前组号列表
    server->set_http_handler<GET, POST>("/api/v3/bat/param/r_collect", handleGroupCollectR, check_host{}, log_user{});//内阻参数
    server->set_http_handler<GET, POST>("/api/v3/bat/param/h_collect", handleGroupCollectH, check_host{}, log_user{});//高级参数
    server->set_http_handler<POST>("/api/v3/bat/param/collect/r_test", handleGroupRTest, check_host{}, log_user{});//手动内阻测试
    server->set_http_handler<GET, POST>("/api/v3/bat/alarm/threshold", handleGroupThreshold, check_host{}, log_user{});//告警阈值
    server->set_http_handler<POST>("/api/v3/bat/alarm/import", handleImportThreshold, check_host{}, log_user{});//导入告警文件
    server->set_http_handler<GET>("/api/v3/bat/data/group/summary", handleGroupSummary,check_host{});//电池组 - 概要信息
    server->set_http_handler<GET, POST>("/api/v3/bat/data/group/detail", handleGroupDetail,check_host{});//电池组 - 详细信息
    server->set_http_handler<GET>("/api/v3/bat/data/group_num", handleGroupNum,check_host{});//获取电池组号
    server->set_http_handler<DEL>("/api/v3/bat/port/group", handleGroupDelByPort, check_host{}, log_user{});//清除端口下组
    server->set_http_handler<GET>("/api/v3/bat/history_data/all_bat", handleGroupBatList,check_host{});//获取网关组和电池节
    server->set_http_handler<GET>("/api/v3/bat/history_data", handleHistroyData,check_host{});//set all sleep status
    server->set_http_handler<POST>("/api/v3/bat/cali/import", handleCaliFileImport, check_host{}, log_user{});//批量校准
    server->set_http_handler<POST>("/api/v3/bat/data/group/r_init", handleGroupRinit,check_host{});//初始值设置
    //discharge
    server->set_http_handler<GET>("/api/v4/bat/data/group/discharge", handleDischarge, check_host{},log_user{});  //放电记录
    server->set_http_handler<GET>("/api/v4/bat/data/group/r_test_record", handleRTestRecord, check_host{},log_user{});

    server->set_http_handler<GET>("/api/v4/bat/group/cap_check/test", handleCheckCap, check_host{},log_user{});
    server->set_http_handler<GET, POST>("/api/v4/bat/group/cap_check/debug_param", handleCapCheckDebugParam, check_host{},log_user{});

    server->set_http_handler<GET, POST>("/api/v4/bat/group/cap_check/param", handleCapCheckParam, check_host{},log_user{});
    server->set_http_handler<GET, POST>("/api/v4/bat/group/cap_check/kd_test", handleCapCheckKdTest, check_host{},log_user{});
    server->set_http_handler<GET, POST>("/api/v4/bat/group/cap_check/start", handleCapCheckStart, check_host{},log_user{});
    server->set_http_handler<GET, POST>("/api/v4/bat/group/cap_check/stop", handleCapCheckStop, check_host{},log_user{});
    server->set_http_handler<GET, POST>("/api/v4/bat/group/cap_check/detail", handleCapCheckDetail, check_host{},log_user{});
    server->set_http_handler<GET, POST>("/api/v4/bat/group/cap_check/history/list", handleCapCheckRecordList, check_host{},log_user{});
    server->set_http_handler<GET, POST>("/api/v4/bat/group/cap_check/history/detail", handleCapCheckRecordDetail, check_host{},log_user{});
    server->set_http_handler<GET, POST>("/api/v4/bat/group/cap_check/Cali", handleCapCheckCali, check_host{},log_user{});
}
