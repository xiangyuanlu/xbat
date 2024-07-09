#include <BatManager/XbusHandler.h>
#include <Transfer/XbusManager.h>
#include <ConfigGlobal.h>
#include <ConfigLanguage.h>
#include <FirmwareManager.h>
#include <cinatra/nlohmann_json.hpp>
#include <UtilString.h>
#include <csvparser.h>
#include <UserLog.h>
#include <GroupManager.h>
#include <NorthManager.h>
#include <OpLog/OpLog.h>
#include <Capacity/Common.h>


using namespace nlohmann;
using namespace Xbat;
using namespace Xbat::Transfer;
using namespace Xbat::Config;
using namespace Xbat::XNorth;
static bool is_ssl = false;
//获取端口列表，包含模块数量、编址状态
void handlePortList(request& req, response& res) {
    json jsData;
    json listJson = json::array();
    auto& mng = XbusManager::GetInstance();
    for (int i = 0; i < XBAT_MAX_XBUS_NUM; i++) {
        auto xbus = mng.GetXbus(i);
        if (xbus) {
            auto js = xbus->GetInfo();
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

//自动编址
void handleAutoAddr(request& req, response& res) {
    auto body = req.body();
    string bodyStr = string(body.begin(), body.end());
    json js = json::parse(bodyStr.c_str());
    int32_t port = js["port"].get<int32_t>();

    string r_host = (true == is_ssl) ? req.get_conn<cinatra::SSL>()->remote_address() : req.get_conn<cinatra::NonSSL>()->remote_address();
    std::string r_addr = r_host.substr(0, r_host.find(":"));
    auto lgv = req.get_header_value("Accept-language");
    std::string lg = {lgv.begin(), lgv.end()};
    auto& language = ConfigLanguage::GetInstance();
    std::string r_testing = language.Get(lg, "R_TESTING");
    std::string m_sleeping = language.Get(lg, "SLEEPING_NO_ADDRESSING");

    //遍历组，当存在组进行内阻测试时，不进行自动编址
    auto& gMng = GroupManager::GetInstance();
    for (int i = 0; i < XBAT_MAX_GROUP_NUM; i++) {
        auto gPtr = gMng.GetGroup(i);
        if (gPtr && gPtr->ContainPort(port) && gPtr->GetRCollectStatus() != 0) {
            json rJson;
            rJson["error_code"] = "99";
            rJson["error_msg"] = r_testing;     //"内阻测试中";
            res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
            OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "BAT_MANAGE"), language.Get(lg, "MOD_GROUP"), r_addr,
                            language.Get(lg, "RE_ADDRESS"), language.Get(lg, "FAILED_ADDRESS_R_TESTING"), "");
            return;
        }
    }
    if ( NorthManager::GetInstance().GetSleepStatus() != 0) {
        json rJson;
        rJson["error_code"] = "99";
        rJson["error_msg"] = m_sleeping;        //"休眠状态下，无法编址";
        res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
        OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "BAT_MANAGE"), language.Get(lg, "MOD_GROUP"), r_addr,
                            language.Get(lg, "RE_ADDRESS"), language.Get(lg, "FAILED_ADDRESS_SLEEPING"), "");
        return;
    }

    auto& mng = XbusManager::GetInstance();
    auto xbus = mng.GetXbus(port);
    if (!xbus) {
        json rJson;
        rJson["error_code"] = "99";
        rJson["error_msg"] = "Port invalid";
        res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
        OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "BAT_MANAGE"), language.Get(lg, "MOD_GROUP"), r_addr,
                            language.Get(lg, "RE_ADDRESS"), language.Get(lg, "FAILED_ADDRESS_PORT_ILLEGAL"), "");
        return;
    }
    int rc = xbus->ExcAutoAddress();
    if (rc == 0) {
        auto updateGroupSensor = [&](int iPort) {
            auto xbusPtr = XbusManager::GetInstance().GetXbus(iPort);
            while (true) {
                if (xbusPtr->GetXbusStatus() != XBUS_ADDR) {
                    break;
                }
                this_thread::sleep_for(100ms);
            }
            //遍历组，刷新模块
            auto& gMng = GroupManager::GetInstance();
            for (int i = 0; i < XBAT_MAX_GROUP_NUM; i++) {
                auto gPtr = gMng.GetGroup(i);
                if (gPtr) {
                    gPtr->Start();
                }
            }
        };
        std::thread th(updateGroupSensor, port);
        th.detach();
        json rJson;
        rJson["error_code"] = "00";
        rJson["error_msg"] = "Succeed";
        res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
        OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "BAT_MANAGE"), language.Get(lg, "MOD_GROUP"), r_addr,
                            language.Get(lg, "RE_ADDRESS"), language.Get(lg, "SUCCESS"), "");
        return;
    }

    string msg = "Failed";
    if (rc == 1) msg = "Xbus is autoAddressing.";
    if (rc == 2) msg = "Xbus is busy.";
    json rJson;
    rJson["error_code"] = to_string(rc);
    rJson["error_msg"] = msg;
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
    OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "BAT_MANAGE"), language.Get(lg, "MOD_GROUP"), r_addr,
                            language.Get(lg, "RE_ADDRESS"),language.Get(lg, "FAILED_ADDRESS_XBUS_BUSY"), "");
    return;
    //编址中，无法再进行编址  内阻测试中，无法进行编址  波特率设置中，无法进行编址 端口忙，无法进行编址
    //直接编址并先返回已经启动自动编址
}

//根据端口获取电流编号
void handleIorVCountByPort(request& req, response& res) {
    string url = string(req.get_url());
    int32_t port = req.get_query_value<int32_t>("port");
    int32_t groupId = 0;
    if (url.find("i_count") != string::npos) {
        groupId = req.get_query_value<int32_t>("group");

    }

    int startAddr = 0x8000;
    if (url.find("v_count") != string::npos) {
        startAddr = 0x9000;
    }
    json jsList = json::array();
    auto& mng = XbusManager::GetInstance();
    auto xbus = mng.GetXbus(port);
    if (xbus) {
        //每个端口下一般最多只有10个电流模块，当前预留循环15个
        for (int iAddr = 1 + startAddr; iAddr < 15 + startAddr; iAddr++) {
            auto sensor = xbus->GetSensor(iAddr);
            if (sensor) {
                if (url.find("v_count") != string::npos) {
                    json js;
                    js["port"] = port;
                    js["i_index"] = iAddr - startAddr;
                    jsList.push_back(js);
                } else {
                    int gId = sensor->GetGroup();
                    if (gId < 0 || gId == groupId) {
                        json js;
                        js["port"] = port;
                        js["i_index"] = iAddr - startAddr;
                        js["status"] = gId == groupId ? 1 : 0;
                        jsList.push_back(js);
                    }
                }

            }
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

void handleBatRIndexList(request& req, response& res) {
    json jsList = json::array();
    int32_t port = req.get_query_value<int32_t>("port");
    auto& mng = XbusManager::GetInstance();
    auto xbus = mng.GetXbus(port);
    if (xbus) {
        for (int iAddr = 1; iAddr <= XBAT_MAX_BAT_NUM; iAddr++) {
            auto sensor = xbus->GetSensor(iAddr);
            if (sensor) {
                int gId = sensor->GetGroup();
                json js;
                js["r_index"] = iAddr;
                js["status"] = gId >= 0 ? 1 : 0;
                jsList.push_back(js);
            }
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

void handleXbusConfig(request& req, response& res) {
    json rJson;
    auto& mng = XbusManager::GetInstance();
    if (req.get_method() == "GET") {
        json jsData;
        string status = "";
        for (int i = 0; i < XBAT_MAX_XBUS_NUM; i++) {
            auto xbus = mng.GetXbus(i);
            if (xbus) {
                jsData["version"] = to_string(xbus->GetProtocol());
                jsData["xbus" + to_string(i+1)] = xbus->GetBaudrate();
                if (xbus->GetXbusStatus() != XBUS_FREE) {
                    if (status != "") status += ",";
                    status += to_string(i+1);
                }
            }
        }
        jsData["status"] = status;
        rJson["data"] = jsData;
    } else {
        if (NorthManager::GetInstance().GetSleepStatus() != 0) {
            auto lgv = req.get_header_value("Accept-language");
            std::string lg = {lgv.begin(), lgv.end()};
            auto& language = ConfigLanguage::GetInstance();
            std::string s_f = language.Get(lg, "SLEEPING_SOUTH_SET_F");

            json rJson;
            rJson["error_code"] = "99";
            rJson["error_msg"] = s_f;
            res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
            return;
        }
        for (int i = 0; i < XBAT_MAX_XBUS_NUM; i++) {
            auto xbus = mng.GetXbus(i);
            if (xbus) {
                if (xbus->GetXbusStatus() != XBUS_FREE) {
                    json rJson;
                    rJson["error_code"] = "99";
                    rJson["error_msg"] = "Xbus busy, set failed";
                    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
                    return;
                }
            }
        }

        auto body = req.body();
        string bodyStr = string(body.begin(), body.end());
        json js = json::parse(bodyStr.c_str());
        try {
            int32_t version = atoi(js["version"].get<string>().c_str());
            for (int i = 0; i < XBAT_MAX_XBUS_NUM; i++) {
                auto xbus = mng.GetXbus(i);
                if (xbus) {
                    xbus->SetProtocol((SensorVersion)version);
                    xbus->SetBaudrate(js["xbus" + to_string(i+1)].get<int32_t>());
                }
            }
        } catch (const std::exception& e) {
            json rJson;
            rJson["error_code"] = "99";
            rJson["error_msg"] = "Set Failed";
            res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
            return;
        }
    }

    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

void handleSensorIndex(request& req, response& res) {
    json rJson;
    int32_t port = req.get_query_value<int32_t>("port");
    int32_t group = req.get_query_value<int32_t>("group");
    int32_t sensor_type = req.get_query_value<int32_t>("sensor_type");

    auto xbus = XbusManager::GetInstance().GetXbus(port);
    if (xbus == nullptr) {
        rJson["error_code"] = "99";
        rJson["error_msg"] = "Failed";
        res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
    }

    json jsList = json::array();
    auto data = xbus->GetSensorNum();
    int addr = 1;
    int num = 0;
    if (sensor_type == 0) {
        num = std::get<0>(data);
    } else if (sensor_type == 1){
        num = std::get<1>(data) + 0x8000;
        addr = 0x8001;
    } else {
        num = std::get<2>(data) + 0x9000;
        addr = 0x9001;
    }
    for (addr; addr <= num; addr++) {
        auto sensor = xbus->GetSensor(addr);
        if (sensor && sensor->GetGroup() == group) {
            jsList.push_back(addr & 0x00ff);
        }
    }

    json jsData;
    jsData["list"] = jsList;
    rJson["data"] = jsData;
    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

void handleTest(request& req, response& res) {
    json rJson;
    auto body = req.body();
    string bodyStr = string(body.begin(), body.end());
    json js = json::parse(bodyStr.c_str());
    int32_t port = js["port"].get<int32_t>();
    int32_t group = js["group"].get<int32_t>();
    int32_t sensor_type = js["sensor_type"].get<int32_t>();
    int32_t addr = js["sensor_index"].get<int32_t>();
    int32_t cmd_type = js["cmd_type"].get<int32_t>();

    shared_ptr<Xbus> xbus = nullptr;
    if (port < 10){     //测试ai,port要用10以上
        xbus = XbusManager::GetInstance().GetXbus(port);
        if (xbus == nullptr) {
            rJson["error_code"] = "99";
            rJson["error_msg"] = "Failed";
            res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
        }
    }
    json jsData;
    int rc = -1;
    float value = 0;
    float bit = 0;
    if (sensor_type == 0) {
        auto sensor = xbus->GetSensor(addr);
        if (sensor) {
            if (cmd_type == 0) {
                rc = sensor->MeasureV(true);
                bit = 3;
                value = sensor->GetValueV();
            } else if (cmd_type == 1) {
                rc = sensor->MeasureR(true);
                bit = 2;
                value = sensor->GetValueR();
            } else {
                rc = sensor->MeasureT(true);
                bit = 1;
                value = sensor->GetValueT();
            }
        }
    } else if (sensor_type == 1){
        auto sensor = xbus->GetSensor(addr+0x8000);
        if (sensor) {
            rc = sensor->MeasureI(true);
            value = sensor->GetValueI();
            bit = 1;
        }
    } else if(2 == sensor_type){
        auto sensor = xbus->GetSensor(addr+0x9000);
        if (sensor) {
            rc = sensor->MeasureGV(true);
            value = sensor->GetValueGV();
            bit = 1;
        }
    }else if(3 == sensor_type){
        if(1== addr){
            rc = 0;
            value = Capacity::Tool::MeasureCurrentAi(group);
            bit = 1;
        }else if(2== addr){
            rc = 0;
            value = Capacity::Tool::MeasureCurrentAi(group);
            bit = 1;
        }
    }

    auto lgv = req.get_header_value("Accept-language");
    std::string lg = {lgv.begin(), lgv.end()};
    auto& language = ConfigLanguage::GetInstance();
    std::string r_test_f = language.Get(lg, "R_TEST_F") +" "+ language.Get(lg, "T_TOO_HIGH_OR_FREQUENTLY");
    std::string m_test_f = language.Get(lg, "MANUAL_TEST_F") ;
    string r_host = (true == is_ssl) ? req.get_conn<cinatra::SSL>()->remote_address() : req.get_conn<cinatra::NonSSL>()->remote_address();
    std::string r_addr = r_host.substr(0, r_host.find(":"));

    if (rc != 0 || value <= ERROR_DATA_VALUE + 1) {
        rJson["error_code"] = to_string(rc);
        if (rc == -9) {
            rJson["error_msg"] = r_test_f;      //"模块温度过高或测试频繁，内阻测试失败";
        } else {
            rJson["error_msg"] = m_test_f;      //"手动测试失败";

        }
        res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
        OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "BAT_MANAGE"), language.Get(lg, "MOD_TEST"), r_addr,
                            language.Get(lg, "MANUAL_TEST"), r_test_f, "");
        return;
    }

    jsData["value"] = Util::UtilString::FloatToString(value, bit);
    rJson["data"] = jsData;
    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
    OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "BAT_MANAGE"), language.Get(lg, "MOD_TEST"), r_addr,
                            language.Get(lg, "MANUAL_TEST"), language.Get(lg, "SUCCESS"), "");
}

void handleClearAlarm(request& req, response& res) {
    json rJson;
    auto body = req.body();
    string bodyStr = string(body.begin(), body.end());
    json js = json::parse(bodyStr.c_str());
    int32_t port = js["port"].get<int32_t>();

    auto xbus = XbusManager::GetInstance().GetXbus(port);
    if (xbus == nullptr) {
        rJson["error_code"] = "99";
        rJson["error_msg"] = "Failed";
        res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
    }
    auto sensor = xbus->GetSensor(0);
    if (sensor) {
        sensor->SetAlarm(0xB0);
    }

    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
    string r_host = (true == is_ssl) ? req.get_conn<cinatra::SSL>()->remote_address() : req.get_conn<cinatra::NonSSL>()->remote_address();
    std::string r_addr = r_host.substr(0, r_host.find(":"));
    auto lgv = req.get_header_value("Accept-language");
    std::string lg = {lgv.begin(), lgv.end()};
    auto& language = ConfigLanguage::GetInstance();
    OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "BAT_MANAGE"), language.Get(lg, "MOD_TEST"), r_addr,
                    language.Get(lg, "CLEAR_SENSOR_ALARM"), language.Get(lg, "SUCCESS"), "");

}


void handleSetSensor(request& req, response& res) {
    json rJson;
    auto body = req.body();
    string bodyStr = string(body.begin(), body.end());
    json js = json::parse(bodyStr.c_str());
    int32_t port = js["port"].get<int32_t>();
    int32_t type = js["type"].get<int32_t>();
    int32_t baudrate = js["baudrate"].get<int32_t>();
    int32_t index = js["index"].get<int32_t>();

    string r_host = (true == is_ssl) ? req.get_conn<cinatra::SSL>()->remote_address() : req.get_conn<cinatra::NonSSL>()->remote_address();
    std::string r_addr = r_host.substr(0, r_host.find(":"));
    auto lgv = req.get_header_value("Accept-language");
    std::string lg = {lgv.begin(), lgv.end()};
    auto& language = ConfigLanguage::GetInstance();

    int rc = 1;
    auto xbus = XbusManager::GetInstance().GetXbus(port);
    if((1000 == type || 1001 ==type) && xbus){
        auto sensor = xbus->GetSensor(index);
        if(0 == index){
            sensor = make_shared <Sensor>(port, 0);
        }
        if(sensor){
            if(1000 == type){
                sensor->SetSleepStatusSync(SENSOR_AWAKEN);
            }else{
                sensor->SetSleepStatusSync(SENSOR_SLEEP);
            }
            rJson["error_code"] = "00";
            rJson["error_msg"] = "Set port index sleep or weak Succeed";
            res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
            OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "BAT_MANAGE"), language.Get(lg, "MOD_TEST"), r_addr,
                    language.Get(lg, "MOD_SLEEP_UPDATE"), language.Get(lg, "SUCCESS"), "");
        }
        return;
    }

    if (xbus) {
        rc = xbus->SetSensorAddress(type, index, baudrate);
        if (rc == 0) {
            rJson["error_code"] = "00";
            rJson["error_msg"] = "Succeed";
            res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
            OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "BAT_MANAGE"), language.Get(lg, "MOD_TEST"), r_addr,
                        language.Get(lg, "MOD_INFO_UPDATE"), language.Get(lg, "SUCCESS"), "");
            return;
        }
    }

    rJson["error_code"] = to_string(rc);
    rJson["error_msg"] = "Failed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
    OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "BAT_MANAGE"), language.Get(lg, "MOD_TEST"), r_addr,
                language.Get(lg, "MOD_INFO_UPDATE"), language.Get(lg, "FAILED"), "");
}

void handleFirmware(request &req, response &res) {
    json rJs;

    string r_host = (true == is_ssl) ? req.get_conn<cinatra::SSL>()->remote_address() : req.get_conn<cinatra::NonSSL>()->remote_address();
    std::string r_addr = r_host.substr(0, r_host.find(":"));
    auto lgv = req.get_header_value("Accept-language");
    std::string lg = {lgv.begin(), lgv.end()};
    auto& language = ConfigLanguage::GetInstance();
    std::string op_str = "SUCCESS";

    if (req.get_content_type() == content_type::multipart) {
        auto &files = req.get_upload_files();
        string filePath = ConfigGlobal::GetInstance().GetUploadPath() + "/firmware.bin";
        if (access(filePath.c_str(), F_OK) == 0) {
            ::remove(filePath.c_str());
        }
        for (auto &file : files) {
            std::string full_file = file.get_file_path();
            auto type_pos = full_file.find_last_of(".");
            std::string file_type = full_file.substr(type_pos+1);

            struct stat s_info;
            stat(full_file.c_str(), &s_info);

            if("bin" != file_type || s_info.st_size > 1024*1024) {
                rJs["error_code"] = "99";
                rJs["error_msg"] = "upgrade file type != bin or size > 1M";
                res.set_status_and_content(status_type::ok, rJs.dump(), req_content_type::json);
                ::remove(full_file.c_str());
                OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "BAT_MANAGE"), language.Get(lg, "MOD_UPGRADE"), r_addr,
                                  "firmware.bin", language.Get(lg, "FAILED_UPGRADE_LARGE_NOT_BIN"), "");
                return;
            }
            rename( file.get_file_path().c_str(), filePath.c_str());
        }

        if (access(filePath.c_str(), F_OK) != 0) {
            rJs["error_code"] = "99";
            rJs["error_msg"] = "upgrade file cannot access";
            res.set_status_and_content(status_type::ok, rJs.dump(), req_content_type::json);
            OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "BAT_MANAGE"), language.Get(lg, "MOD_UPGRADE"), r_addr,
                                  "firmware.bin", language.Get(lg, "FAILED_UPGRADE_NOT_READ"), "");
            return;
        }

        auto& fir = FirmwareManager::GetInstance();
        int rc = fir.Reload(filePath);
        if (rc == 0) {
            rJs["error_code"] = "00";
            rJs["error_msg"] = "Okay";
        } else {
            rJs["error_code"] = to_string(rc);
            rJs["error_msg"] = "upgrade file check fail.";
            op_str = "FAILED";
        }
    } else {
        rJs["error_code"] = "99";
        rJs["error_msg"] = "Failed";
        op_str = "FAILED";
    }

    res.set_status_and_content(status_type::ok, rJs.dump(), req_content_type::json);
    OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "BAT_MANAGE"), language.Get(lg, "MOD_UPGRADE"), r_addr,
                                  "firmware.bin", op_str, "");
}

void handleUpgrade(request& req, response& res) {
    json rJson;
    auto body = req.body();
    string bodyStr = string(body.begin(), body.end());
    json js = json::parse(bodyStr.c_str());
    int32_t port = js["port"].get<int32_t>();
    int32_t type = js["type"].get<int32_t>();
    int32_t addr = js["addr"].get<int32_t>();

    string r_host = (true == is_ssl) ? req.get_conn<cinatra::SSL>()->remote_address() : req.get_conn<cinatra::NonSSL>()->remote_address();
    std::string r_addr = r_host.substr(0, r_host.find(":"));
    auto lgv = req.get_header_value("Accept-language");
    std::string lg = {lgv.begin(), lgv.end()};
    auto& language = ConfigLanguage::GetInstance();

    std::string op_str = "SUCCESS";

    auto xbus = XbusManager::GetInstance().GetXbus(port);
    if (xbus == nullptr) {
        rJson["error_code"] = "99";
        rJson["error_msg"] = "Port error, upgrade failed";
        res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
        OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "BAT_MANAGE"), language.Get(lg, "MOD_UPGRADE"), r_addr,
                                language.Get(lg, "UPGRADE"), language.Get(lg, "FAILED_PORT_ERR"), "");
        return;
    }

    auto protocol = xbus->GetProtocol();
    if (protocol < SensorVersion::V_2_2) {
        rJson["error_code"] = "99";
        rJson["error_msg"] = "Protocol < 2, upgrade failed";
        res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
        OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "BAT_MANAGE"), language.Get(lg, "MOD_UPGRADE"), r_addr,
                                language.Get(lg, "UPGRADE"), language.Get(lg, "FAILED_PROTOCOL_LOW"), "");
        return;
    }

    int status = xbus->GetXbusStatus();
    if (status != XBUS_FREE) {
        rJson["error_code"] = "99";
        rJson["error_msg"] = "Xbus BUSY, upgrade failed";
        res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
        OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "BAT_MANAGE"), language.Get(lg, "MOD_UPGRADE"), r_addr,
                                language.Get(lg, "UPGRADE"), language.Get(lg, "FAILED_XBUS_BUSY"), "");
        return;
    }

    if (addr != 0) {
        if (type == 1) {
            addr += 0x8000;
        } else if (type == 2) {
            addr += 0x9000;
        }
    }

    auto sensor = xbus->GetSensor(addr);
    if (sensor == nullptr) {
        rJson["error_code"] = "99";
        rJson["error_msg"] = "addr error, upgrade failed";
        res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
        OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "BAT_MANAGE"), language.Get(lg, "MOD_UPGRADE"), r_addr,
                            language.Get(lg, "UPGRADE"), language.Get(lg, "FAILED_ADDRESS_ERROR"), "");
        return;
    }

    //将波特率改为9600
    list<string> errList;
//    int curBaudrate = xbus->GetBaudrate();
//    xbus->SetBaudrate(9600, addr);
    int iCount = 180;
    while (iCount-- > 0) {
        if (xbus->GetXbusStatus() == XBUS_FREE) {
            break;
        }
        std::this_thread::sleep_for(1000ms);
    }
    xbus->SetXbusStatus(XBUS_UPGRADE);
    int rc = 0;
    if (type == 0) {
        rc = sensor->Upgrade(0xFE);
    } else if (type == 1) {
        rc = sensor->Upgrade(0xFD);
    } else {
        rc = -1;
    }

    if (rc == 0) {
        rJson["error_code"] = "00";
        rJson["error_msg"] = "Succeed";
    } else {
        rJson["error_code"] = to_string(rc);
        rJson["error_msg"] = "Failed";
        op_str = "FAILED";
    }
    FirmwareManager::GetInstance().SetUpgradeSensor(port, addr, type);
    xbus->SetXbusStatus(XBUS_FREE);

    //将波特率改回原值
//    xbus->SetBaudrate(curBaudrate, addr);
//    iCount = 180;
//    while (iCount-- > 0) {
//        if (xbus->GetXbusStatus() == XBUS_FREE) {
//            break;
//        }
//        std::this_thread::sleep_for(1000ms);
//    }
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
    OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "BAT_MANAGE"), language.Get(lg, "MOD_UPGRADE"),r_addr,
                language.Get(lg, "UPGRADE"), op_str, "");
}

void handleResult(request& req, response& res) {
    json rJson;
    int32_t size = 0;
    if (!req.get_query_value("size").empty()) {
        size = req.get_query_value<int32_t>("size");
    }

    int32_t index = 0;
    if (!req.get_query_value("index").empty()) {
        index = req.get_query_value<int32_t>("index");
    }

    int32_t status = 0;
    if (!req.get_query_value("status").empty()) {
        status = req.get_query_value<int32_t>("status");
    }

    list<std::tuple<int, int, int>> reList;
    auto& fir = FirmwareManager::GetInstance();
    auto[port, addr, type] = fir.GetUpgradeSensor();
    int version = fir.GetVsersion();

    auto xbus = XbusManager::GetInstance().GetXbus(port);
    if (xbus) {
        json jsData;
        json jsList = json::array();
        int iCount = 1;

        auto sensorNum = xbus->GetSensorNum();
        int sCount = 0;
        int sensorStartAddr = 0;
        if (type == 0) {// 内阻
            sCount = std::get<0>(sensorNum);
        } else if (type == 1) {// 组电流
            sCount = std::get<1>(sensorNum);
            sensorStartAddr = 0x8000;
        } else {// 组电压
            sCount = std::get<2>(sensorNum);
            sensorStartAddr = 0x9000;
        }

        for (int i = 1; i <= sCount; i++) {
            if (addr != 0 && i != addr - sensorStartAddr) {
                continue;
            }
            auto sensor = xbus->GetSensor(i + sensorStartAddr);
            if (sensor) {
                int ver = sensor->GetVersion();
                json js;
                js["addr"] = i;
                if (ver > 0) {
                    unsigned char* t = (unsigned char*)&ver;
                    string vStr = "V" + to_string(t[1]) + "." + to_string(t[0]);
                    vStr.insert(2, ".");
                    js["version"] = vStr;
                } else {
                    js["version"] = "--";
                }
                js["status"] = 1;
                if (ver != version) {
                    js["status"] = 0;
                }
                //参数与YAPI不符，当前参数未使用
                if ((status == 1 && ver == version) || (status == 2 && ver != version)) {
                    continue;
                }
                if (size == 0 || (iCount > (index-1)*size && iCount <= (index * size))) {
                    jsList.push_back(js);
                }
                iCount++;
            }
        }
        jsData["list"] = jsList;
        rJson["data"] = jsData;
    }

    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

void handleSensorList(request& req, response& res) {
    json rJson;
    json jsData;

    int32_t port = req.get_query_value<int32_t>("port");
    int32_t type = req.get_query_value<int32_t>("type");
    auto xbus = XbusManager::GetInstance().GetXbus(port);
    if (xbus) {
        auto data = xbus->GetSensorNum();
        int num = 0;
        if (type == 0) {
            num = std::get<0>(data);
        } else if (type == 1) {
            num = std::get<1>(data);
        } else {
            num = std::get<2>(data);
        }
        json jsList = json::array();
        for (int i = 1; i <= num; i++) {
            jsList.push_back(i);
        }
        jsData["list"] = jsList;

    }
    rJson["data"] = jsData;
    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

void handleSensorVersion(request& req, response& res) {
    json rJson;
    json jsData;

    int32_t port = req.get_query_value<int32_t>("port");
    int32_t addr = req.get_query_value<int32_t>("addr");
    int32_t type = req.get_query_value<int32_t>("type");

    int32_t size = 0;
    if (!req.get_query_value("size").empty()) {
        size = req.get_query_value<int32_t>("size");
    }

    int32_t index = 0;
    if (!req.get_query_value("index").empty()) {
        index = req.get_query_value<int32_t>("index");
    }

    auto xbus = XbusManager::GetInstance().GetXbus(port);
    if (xbus) {
        json jsList = json::array();
        auto sensorNum = xbus->GetSensorNum();
        int sCount = 0;
        int startAddr = 0;

        if (type == 0) {// 内阻
            sCount = std::get<0>(sensorNum);
        } else if (type == 1) {// 组电流
            sCount = std::get<1>(sensorNum);
            startAddr = 0x8000;
        } else {// 组电压
            sCount = std::get<2>(sensorNum);
            startAddr = 0x9000;
        }

        int iCount = 1;
        for (int i = 1; i <= sCount; i++) {
            if (addr != 0 && addr != i) {
                continue;
            }
            auto sensor = xbus->GetSensor(i+startAddr);
            if (sensor) {
                int version = sensor->GetVersion();
                json js;
                js["addr"] = i & 0x00FF;
                if (version <= 0) {
                    js["version"] = "--";
                } else {
                    unsigned char* t = (unsigned char*)&version;
                    string vStr = "V" + to_string(t[1]) + "." + to_string(t[0]);
                    vStr.insert(2, ".");
                    js["version"] = vStr;
                }
                if (size == 0 || (iCount > (index-1)*size && iCount <= (index * size))) {
                    jsList.push_back(js);
                }
                iCount++;
            }
        }
        jsData["list"] = jsList;
    }

    rJson["data"] = jsData;
    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}


void handleSensorCali(request& req, response& res) {
    json rJson;
    auto body = req.body();
    string bodyStr = string(body.begin(), body.end());
    json js = json::parse(bodyStr.c_str());
    int32_t port = js["port"].get<int32_t>();
    int32_t group = js["group"].get<int32_t>();
    int32_t sensor_type = js["sensor_type"].get<int32_t>();
    int32_t addr = js["sensor_index"].get<int32_t>();
    int32_t cmd_type = js["cali_type"].get<int32_t>();
    float caliValue = 0;
    float rtValue = 0;
    int bit = 0;
    if (js.find("value") != js.end()) {
        caliValue = js["value"].get<float>();
    }

    string r_host = (true == is_ssl) ? req.get_conn<cinatra::SSL>()->remote_address() : req.get_conn<cinatra::NonSSL>()->remote_address();
    std::string r_addr = r_host.substr(0, r_host.find(":"));
    auto lgv = req.get_header_value("Accept-language");
    std::string lg = {lgv.begin(), lgv.end()};
    auto& language = ConfigLanguage::GetInstance();

    auto xbus = XbusManager::GetInstance().GetXbus(port);
    if (xbus == nullptr) {
        rJson["error_code"] = "99";
        rJson["error_msg"] = "Failed";
        res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
        OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "BAT_MANAGE"), language.Get(lg, "MOD_CALI"), r_addr,
                        language.Get(lg, "CALIBRATE"), language.Get(lg, "FAILED"), "");
    }

    string errMsg = "";
    if (sensor_type == 0) {//内阻校准，对值进行限制
        switch (cmd_type) {
            case 0:
            {
                if (caliValue <= 0 || caliValue >= 60) {
                    errMsg = language.Get(lg, "PLEAST_INPUT") +"0-60" + language.Get(lg, "RANGE_CALI") ;//"请输入0~60之内的值进行校准";
                }
                break;
            }
            case 1:
            {
                if (caliValue <= 0 || caliValue >= 100) {
                    errMsg =language.Get(lg, "PLEAST_INPUT") +"0-100" + language.Get(lg, "RANGE_CALI") ;// "请输入0~100之内的值进行校准";
                }
                break;
            }
            case 2:
            {
                if (caliValue <= -100 || caliValue >= 100) {
                    errMsg = language.Get(lg, "PLEAST_INPUT") +"-100-100" + language.Get(lg, "RANGE_CALI") ;//"请输入-100~100之内的值进行校准";
                }
                break;
            }
            default:
                break;
        }

        if (!errMsg.empty()) {
            rJson["error_code"] = "99";
            rJson["error_msg"] = errMsg;
            res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
            OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "BAT_MANAGE"), language.Get(lg, "MOD_CALI"), r_addr,
                        language.Get(lg, "CALIBRATE"), errMsg, "");
            return;
        }
    }


    json jsData;
    int rc = 0;
    int caliNum = 0;
    int unCaliNum = 0;
    if (sensor_type == 0) {//校准全部模块
        if (addr == 0) {
            auto sensorNum = xbus->GetSensorNum();
            int rNum = std::get<0>(sensorNum);
            for (int i = 1; i <= rNum; i++) {
                auto sensor = xbus->GetSensor(i);
                if (sensor && sensor->GetGroup() == group) {
                    switch (cmd_type) {
                        case 0:
                            rc = sensor->CaliV(caliValue); break;
                        case 1:
                            rc = sensor->CaliR(caliValue); break;
                        case 2:
                            rc = sensor->CaliT(caliValue); break;
                        default:
                            rc = sensor->RestoreR(); break;
                    }

                    if (rc == 0) {
                        caliNum++;
                    } else {
                        unCaliNum++;
                    }
                    std::this_thread::sleep_for(10ms);
                }
            }
        } else {//校准单个模块
            auto sensor = xbus->GetSensor(addr);
            if (sensor) {
                switch (cmd_type) {
                    case 0:
                        rc = sensor->CaliV(caliValue);
                        if (rc == 0) {
                            std::this_thread::sleep_for(1000ms);
                            sensor->MeasureV(true);
                            rtValue = sensor->GetValueV();
                            bit = 3;
                            if (fabs(caliValue - rtValue) > 0.1) {
                                std::this_thread::sleep_for(2000ms);
                                sensor->MeasureV(true);
                                rtValue = sensor->GetValueV();
                            }
                        }
                        break;
                    case 1:
                        rc = sensor->CaliR(caliValue);
                        if (rc == 0) {
//                            std::this_thread::sleep_for(3100ms);
                            //sensor->MeasureR(true);
                            bit = 2;
                            rtValue = sensor->GetValueR();
                        }
                        break;
                    case 2:
                        rc = sensor->CaliT(caliValue);
                        if (rc == 0) {
                            std::this_thread::sleep_for(1000ms);
                            sensor->MeasureT(true);
                            rtValue = sensor->GetValueT();
                            bit = 1;
                            if (fabs(caliValue - rtValue) > 0.1) {
                                std::this_thread::sleep_for(2000ms);
                                sensor->MeasureT(true);
                                rtValue = sensor->GetValueT();
                            }
                        }
                        break;
                    default:
                        sensor->RestoreR();
                        break;
                }
            }
        }

    } else if (sensor_type == 1) {
        auto sensor = xbus->GetSensor(addr + 0x8000);
        if (sensor) {
            if (cmd_type == 0 || cmd_type == 1) {
                rc = sensor->CaliI(cmd_type, caliValue);
            } else {
                rc = sensor->RestoreI();
            }
            if (rc == 0) {
                rtValue = sensor->GetValueI();
                bit = 1;
            }
        }
    } else {
        auto sensor = xbus->GetSensor(addr + 0x9000);
        if (sensor) {
            if (cmd_type == 0 || cmd_type == 1) {
                rc = sensor->CaliGV(cmd_type, caliValue);
            } else {
                rc = sensor->RestoreGV();
            }
            if (rc == 0) {
                rtValue = sensor->GetValueGV();
                bit = 1;
            }
        }
    }
    if ((rc != 0 || rtValue <= ERROR_DATA_VALUE+1) && addr != 0) {
        if (sensor_type == 0 && cmd_type == 1 && rc >= -2) {
            rJson["error_msg"] = language.Get(lg, "INTERVAL_SHORT_OR_TMP_HIGH_TYR_LATER");//"内阻校准时间间隔过短或温度过高，请稍后再试";
        } else {
            rJson["error_msg"] = "Failed";
        }
        rJson["error_code"] = to_string(rc);
        res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
        OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "BAT_MANAGE"), language.Get(lg, "MOD_CALI"), r_addr,
                language.Get(lg, "CALIBRATE"), language.Get(lg, "INTERVAL_SHORT_OR_TMP_HIGH_TYR_LATER"), "");

        return;
    }

    if (addr == 0 && sensor_type == 0) {//校准全部内阻模块
        jsData["cali"] = caliNum;
        jsData["n_cali"] = unCaliNum;
    } else {
        jsData["value"] = Util::UtilString::FloatToString(rtValue, bit);
    }

    if (sensor_type == 0 && cmd_type == 1) {//内阻校准，将校准后的值写入文件
        auto gPtr = GroupManager::GetInstance().GetGroup(group);
        if (gPtr) {
            gPtr->SaveAllBatRValue();
        }
    }
    rJson["data"] = jsData;
    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
    OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "BAT_MANAGE"), language.Get(lg, "MOD_CALI"), r_addr,
                language.Get(lg, "CALIBRATE"), language.Get(lg, "SUCCESS"), "");
}

void handleTestStatus(request& req, response& res) {
    json rJs;
    json data;
    auto& mng = XbusManager::GetInstance();
    XbusState status = XBUS_FREE;
    for (int i = 0; i < XBAT_MAX_XBUS_NUM; i++) {
        auto xbus = mng.GetXbus(i);
        if (xbus) {
            auto s = xbus->GetXbusStatus();
            if (s != XBUS_FREE) {
                status = s;
                break;
            }
        }
    }
    if (status == XBUS_ADDR) {
        data["status"] = 0;     //支持4条bus同时编址,返回值从1改为0
    } else if (status == XBUS_RTEST) {
        data["status"] = 2;
    } else {
        data["status"] = status;
    }
    rJs["data"] = data;
    rJs["error_code"] = "00";
    rJs["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJs.dump(), req_content_type::json);
}

void handleSensorSleep(request& req, response& res) {
    json rJson;
    auto& mng = XbusManager::GetInstance();
    if (req.get_method() == "GET") {
        int32_t port = req.get_query_value<int32_t>("port");
        int32_t addr = req.get_query_value<int32_t>("addr");
        auto xbus = mng.GetXbus(port);
        if (xbus) {
            json jsData;
            auto sensor = xbus->GetSensor(addr);
            if (sensor) {
                int rc = sensor->GetSleepStatus();
                jsData["status"] = rc;
            }
            rJson["data"] = jsData;
        }
    } else {
        auto body = req.body();
        string bodyStr = string(body.begin(), body.end());
        json js = json::parse(bodyStr.c_str());
        int32_t port = js["port"].get<int32_t>();
        int32_t addr = js["addr"].get<int32_t>();
        int32_t status = js["status"].get<int32_t>();

        auto xbus = mng.GetXbus(port);
        if (xbus) {
            json jsData;
            auto sensor = xbus->GetSensor(addr);
            if (sensor) {
                int rc = sensor->SetSleepStatus((SensorSleepStatus)status);
                jsData["status"] = rc;
            }
            rJson["data"] = jsData;
        }
    }

    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}


void handleSetXbusSleep(request& req, response& res) {
    int32_t port = -1;
    int32_t status = 0;

    auto body = req.body();
    if (!body.empty()) {
        string bodyStr = string(body.begin(), body.end());
        json js = json::parse(bodyStr.c_str());
        auto tempJ = js.find("xbus");
        if (tempJ != js.end()) {
            port = js["xbus"].get<int32_t>();
        }

        tempJ = js.find("status");
        if (tempJ != js.end()) {
            status = js["status"].get<int32_t>();
        }
    }

    auto& mng = XbusManager::GetInstance();
    for (int i = 0; i < XBAT_MAX_XBUS_NUM; i++) {
        if (port >= 0 && i != port) {
            continue;
        }

        auto xbus = mng.GetXbus(i);
        if (xbus == nullptr) {
            continue;
        }

        json jsData;
        auto sensor = xbus->GetSensor(0);
        if (sensor) {
            sensor->SetSleepStatus((SensorSleepStatus)status);//广播设置休眠状态
        }

        for (int addr = 1; addr <= XBAT_MAX_BAT_NUM; addr++) {
            sensor = xbus->GetSensor(addr);
            if (sensor == nullptr) {
                break;//地址必然是从1开始连续的
            }

            //查询模块休眠状态
            int rc = sensor->GetSleepStatus();
            if (rc != status) {//如果与需设置状态不同，则下发指令进行设置
                sensor->SetSleepStatus((SensorSleepStatus)status);
            }
        }
    }

    json rJson;
    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

void handleSetSleep(request& req, response& res) {
    NorthManager::GetInstance().SetLastNorthTime();
    std::this_thread::sleep_for(2000ms);
    json rJson;
    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

void InitXbusHandler(std::shared_ptr<cinatra::http_server> server) {
    if(nullptr == server){
        SPDLOG_ERROR("init server null");
        return;
    }
    is_ssl = false;
    server->set_http_handler<GET>("/api/v3/bat/port/list", handlePortList, check_host{});//获取端口列表
    server->set_http_handler<POST>("/api/v3/bat/port/autoaddress", handleAutoAddr, check_host{}, log_user{});//端口 - 自动编址
    server->set_http_handler<GET>("/api/v3/bat/group/r_num_list", handleBatRIndexList, check_host{});//查询内阻模块编号列表
    server->set_http_handler<GET>("/api/v3/bat/port/i_count", handleIorVCountByPort, check_host{});//根据端口获取电流编号
    server->set_http_handler<GET>("/api/v3/bat/port/v_count", handleIorVCountByPort, check_host{});//根据端口获取电压编号
    server->set_http_handler<GET, POST>("/api/v3/system/xbus", handleXbusConfig, check_host{}, log_user{});//xbus南向配置
    server->set_http_handler<GET>("/api/v3/xbat/test/mod_index", handleSensorIndex, check_host{});//根据端口、组号、模块类型获取模块地址列表
    server->set_http_handler<POST>("/api/v3/xbat/test", handleTest, check_host{}, log_user{});//采集模块测试
    server->set_http_handler<POST>("/api/v3/xbat/test/clear_alarm", handleClearAlarm, check_host{}, log_user{});//清除传感器告警
    server->set_http_handler<POST>("/api/v3/bat/test/setModIndex", handleSetSensor, check_host{}, log_user{});//设置传感器地址和波特率
    server->set_http_handler<POST>("/api/v3/upgrade/firmware", handleFirmware, check_host{}, log_user{});//上传模块升级文件
    server->set_http_handler<POST>("/api/v3/upgrade/update", handleUpgrade, check_host{}, log_user{});//升级模块
    server->set_http_handler<GET>("/api/v3/upgrade/result", handleResult, check_host{});//查询模块升级结果
    server->set_http_handler<GET>("/api/v3/upgrade/list", handleSensorList, check_host{});//获取端口下模块模块列表
    server->set_http_handler<GET>("/api/v3/upgrade/version", handleSensorVersion, check_host{});//查询模块版本
    server->set_http_handler<GET>("/api/v3/bat/data/test_status", handleTestStatus, check_host{});//获取自动编址和内阻测试状态列表
    server->set_http_handler<GET, POST>("/api/v3/system/sensor/sleep", handleSensorSleep, check_host{}, log_user{});//模块休眠设置、查询(自检用)
    server->set_http_handler<POST>("/api/v3/bat/cali", handleSensorCali, check_host{}, log_user{});//校准
    server->set_http_handler<POST>("/api/v3/test/setxbussleep", handleSetXbusSleep, check_host{}, log_user{});//设置模块唤醒、休眠(自检用)
    server->set_http_handler<POST>("/api/v3/test/setsleep", handleSetSleep, check_host{}, log_user{});//一键唤醒
}

void InitXbusHandlerSsl(std::shared_ptr<cinatra::http_ssl_server> server){
    if(nullptr == server){
        SPDLOG_ERROR("init server null");
        return;
    }
    is_ssl = true;
    server->set_http_handler<GET>("/api/v3/bat/port/list", handlePortList, check_host{});//获取端口列表
    server->set_http_handler<POST>("/api/v3/bat/port/autoaddress", handleAutoAddr, check_host{}, log_user{});//端口 - 自动编址
    server->set_http_handler<GET>("/api/v3/bat/group/r_num_list", handleBatRIndexList, check_host{});//查询内阻模块编号列表
    server->set_http_handler<GET>("/api/v3/bat/port/i_count", handleIorVCountByPort, check_host{});//根据端口获取电流编号
    server->set_http_handler<GET>("/api/v3/bat/port/v_count", handleIorVCountByPort, check_host{});//根据端口获取电压编号
    server->set_http_handler<GET, POST>("/api/v3/system/xbus", handleXbusConfig, check_host{}, log_user{});//xbus南向配置
    server->set_http_handler<GET>("/api/v3/xbat/test/mod_index", handleSensorIndex, check_host{});//根据端口、组号、模块类型获取模块地址列表
    server->set_http_handler<POST>("/api/v3/xbat/test", handleTest, check_host{}, log_user{});//采集模块测试
    server->set_http_handler<POST>("/api/v3/xbat/test/clear_alarm", handleClearAlarm, check_host{}, log_user{});//清除传感器告警
    server->set_http_handler<POST>("/api/v3/bat/test/setModIndex", handleSetSensor, check_host{}, log_user{});//设置传感器地址和波特率
    server->set_http_handler<POST>("/api/v3/upgrade/firmware", handleFirmware, check_host{}, log_user{});//上传模块升级文件
    server->set_http_handler<POST>("/api/v3/upgrade/update", handleUpgrade, check_host{}, log_user{});//升级模块
    server->set_http_handler<GET>("/api/v3/upgrade/result", handleResult, check_host{});//查询模块升级结果
    server->set_http_handler<GET>("/api/v3/upgrade/list", handleSensorList, check_host{});//获取端口下模块模块列表
    server->set_http_handler<GET>("/api/v3/upgrade/version", handleSensorVersion, check_host{});//查询模块版本
    server->set_http_handler<GET>("/api/v3/bat/data/test_status", handleTestStatus, check_host{});//获取自动编址和内阻测试状态列表
    server->set_http_handler<GET, POST>("/api/v3/system/sensor/sleep", handleSensorSleep, check_host{}, log_user{});//模块休眠设置、查询(自检用)
    server->set_http_handler<POST>("/api/v3/bat/cali", handleSensorCali, check_host{}, log_user{});//校准
    server->set_http_handler<POST>("/api/v3/test/setxbussleep", handleSetXbusSleep, check_host{}, log_user{});//设置模块唤醒、休眠(自检用)
    server->set_http_handler<POST>("/api/v3/test/setsleep", handleSetSleep, check_host{}, log_user{});//一键唤醒
}
