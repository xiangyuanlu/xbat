#include <ConfigGlobal.h>
#include <ConfigNorth.h>
#include <ConfigSystem.h>
#include <ConfigLanguage.h>
#include <ConfigFriend.h>
#include <Exec.h>
#include <G3000Manager.h>
#include <Network.h>
#include <NorthManager.h>
#include <System/SystemHandler.h>
#include <UserLog.h>
#include <spdlog/spdlog.h>
#include <AlarmManager.h>

#include <cinatra/nlohmann_json.hpp>
#include <OpLog/OpLog.h>
#include "Capacity/Common.h"
#include <ConfigGpio.h>

using namespace nlohmann;
using namespace Xbat;
using namespace Xbat::Config;
using namespace Xbat::Util;
using namespace Xbat::XNorth;

static string ip_self = "-";
static bool is_ssl = false;

void handleWhitelist(request& req, response& res) {
  json rJson;
  auto& config = ConfigSystem::GetInstance();
  int rc = 0;
  if (req.get_method() == "GET") {
    json jsData;
    json jsList = json::array();
    int num = config.GetWhiteListNum();
    for (int i = 0; i < num; i++) {
      auto data = config.GetWhiteList(i);
      json js;
      js["start_ip"] = std::get<0>(data);
      js["end_ip"] = std::get<1>(data);
      jsList.push_back(js);
    }
    jsData["list"] = jsList;
    jsData["total"] = num;
    rJson["data"] = jsData;
  } else if (req.get_method() == "POST") {
    auto body = req.body();
    string bodyStr = string(body.begin(), body.end());
    json js = json::parse(bodyStr.c_str());
    string new_startip = js["new_startip"].get<string>();
    string new_endip = js["new_endip"].get<string>();
    string old_startip = js["old_startip"].get<string>();
    string old_endip = js["old_endip"].get<string>();

    if (old_startip != "") {
      rc = config.ModWhiteList(new_startip, new_endip, old_startip, old_endip);
    } else {
      rc = config.AddWhiteList(new_startip, new_endip);
    }
    NorthManager::GetInstance().CheckIPWhiteList();
  } else {
    string start_ip = string(req.get_query_value("start_ip"));
    string end_ip = string(req.get_query_value("end_ip"));
    rc = config.DelWhiteList(start_ip, end_ip);
  }
  std::string op_rst = "SUCCESS";
  if (rc == 0) {
    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
  } else {
    rJson["error_code"] = to_string(rc);
    rJson["error_msg"] = "Failed";
    op_rst = "FAILED";
  }
  res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);

  string r_host = (true == is_ssl) ? req.get_conn<cinatra::SSL>()->remote_address() : req.get_conn<cinatra::NonSSL>()->remote_address();
  std::string r_addr = r_host.substr(0, r_host.find(":"));
  auto lgv = req.get_header_value("Accept-language");
  std::string lg = {lgv.begin(), lgv.end()};
  auto& language = ConfigLanguage::GetInstance();
  OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "NET_CONFIG"), language.Get(lg, "IP_WHITE"), r_addr,
                                  language.Get(lg, "IP_WHITE_CONFIG"), op_rst, "");
}

void handleNetWork(request& req, response& res) {
  json rJson;
  auto& config = ConfigSystem::GetInstance();
  bool bRet = true;
  if (req.get_method() == "GET") {
    json jsData;
    if(0 == access("/proc/net/can",F_OK)){
      auto GetNetConfig = [&](const string &name) {
        json ethJs;
        ethJs["name"] = name;
        // Network::CheckFile(name.c_str());
        auto network = Network::GetNetWorkByName(name.c_str());
        ethJs["ip"] = std::get<0>(network);
        ethJs["mask"] = std::get<1>(network);
        ethJs["gateway"] = std::get<2>(network);
        ethJs["mac"] = std::get<3>(network);
        jsData.push_back(ethJs);
      };

      GetNetConfig("bond0");
      GetNetConfig("eth0");
      GetNetConfig("eth1");
      rJson["status"] = Network::GetBondStatus();
      rJson["data"] = jsData;
    }else{
      auto data = Network::GetNetWork();
      jsData["name"] = "eth0";
      jsData["ip"] = std::get<0>(data);
      jsData["mask"] = std::get<1>(data);
      jsData["gateway"] = std::get<2>(data);
      jsData["mac"] = std::get<3>(data);
      rJson["data"] = jsData;
    }

  } else {
    string r_host = (true == is_ssl) ? req.get_conn<cinatra::SSL>()->remote_address() : req.get_conn<cinatra::NonSSL>()->remote_address();
    std::string r_addr = r_host.substr(0, r_host.find(":"));
    auto lgv = req.get_header_value("Accept-language");
    std::string lg = {lgv.begin(), lgv.end()};
    auto& language = ConfigLanguage::GetInstance();

    auto body = req.body();
    string bodyStr = string(body.begin(), body.end());
    json js = json::parse(bodyStr.c_str());
    try {
        string sInterfaceId = js["name"];
        string address = js["ip"];
        string netmask = js["mask"];
        string gateway = js["gateway"];
        int status = js["status"];
        if (sInterfaceId == "" || address == "" || netmask == "") {
          rJson["error_code"] = "-1";
          rJson["error_msg"] = "Failed";
          res.set_status_and_content(status_type::ok, rJson.dump(),
                                    req_content_type::json);
          return;
        }
        if (Network::SetNetwork(sInterfaceId, address, netmask, gateway, status)) {
          rJson["error_code"] = "00";
          rJson["error_msg"] = "Okay";
          res.set_status_and_content(status_type::ok, rJson.dump(),
                                    req_content_type::json);
          return;
        }

      OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "NET_CONFIG"), language.Get(lg, "CONFIG_NET"), r_addr,
                                  language.Get(lg, "CONFIG_NET"), language.Get(lg, "SUCCESS"), "");
    } catch (const std::exception& e) {
      json rJson;
      rJson["error_code"] = "99";
      rJson["error_msg"] = "Add failed, param error";
      res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
      OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "NET_CONFIG"), language.Get(lg, "CONFIG_NET"), r_addr,
                                  language.Get(lg, "CONFIG_NET"), language.Get(lg, "FAILED"), "");

      return;
    }
  }

  if (bRet) {
    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
  } else {
    rJson["error_code"] = "99";
    rJson["error_msg"] = "Failed";
  }
  res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

void handleTempThreshold(request& req, response& res) {
  json rJs;
  auto body = req.body();
  string bodyStr = string(body.begin(), body.end());
  json js = json::parse(bodyStr.c_str());

  string r_host = (true == is_ssl) ? req.get_conn<cinatra::SSL>()->remote_address() : req.get_conn<cinatra::NonSSL>()->remote_address();
  std::string r_addr = r_host.substr(0, r_host.find(":"));
  auto lgv = req.get_header_value("Accept-language");
  std::string lg = {lgv.begin(), lgv.end()};
  auto& language = ConfigLanguage::GetInstance();

  float t_max = js["t_max"].get<float>();
  float t_min = js["t_min"].get<float>();
  if (t_min >= t_max) {
    rJs["error_code"] = "99";
    rJs["error_msg"] = "Failed";
    OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "BAT_MANAGE"), language.Get(lg, "ALARM_SET"), r_addr,
                      language.Get(lg, "SET_ENV_TEMP_THRESHOLD"), language.Get(lg, "FAILED"), "");
    res.set_status_and_content(status_type::ok, rJs.dump(), req_content_type::json);
    return;
  }
  int relay_alarm = js["relay_alarm"].get<int>();
  auto& g3000 = G3000Manager::GetInstance();
  g3000.SetRelayConfig(relay_alarm);
  g3000.SetTempThreshold(t_max, t_min);

  rJs["error_code"] = "00";
  rJs["error_msg"] = "Succeed";
  OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "BAT_MANAGE"), language.Get(lg, "ALARM_SET"), r_addr,
                      language.Get(lg, "SET_ENV_TEMP_THRESHOLD"), language.Get(lg, "SUCCESS"), "");
  res.set_status_and_content(status_type::ok, rJs.dump(), req_content_type::json);
}


void handleNorth(request& req, response& res) {
  json rJson;
  auto& nMng = NorthManager::GetInstance();
  if (req.get_method() == "GET") {
    json jsData;
    auto& nConfig = ConfigNorth::GetInstance();
    string protocol = nConfig.GetCurProtocol();
    jsData["protocol"] = protocol;

    if (protocol == N_MQTT) {
      jsData["type"] = 0;
      auto data = nConfig.GetMqttInfo();
      jsData["ip"] = std::get<0>(data);
      jsData["port"] = std::get<1>(data);
      jsData["name"] = std::get<2>(data);
    } else if (protocol == N_Modbus_TCP) {
      jsData["type"] = 0;
      auto data = nConfig.GetModbusTcpInfo();
      jsData["port"] = std::get<0>(data);
    } else if (protocol == N_Modbus_RTU) {
      jsData["type"] = 1;
      auto data = nConfig.GetModbusRtuInfo();
      jsData["slave_addr"] = std::get<0>(data);
      jsData["baudrate"] = std::get<1>(data);
      jsData["data_format"] = std::get<2>(data);
    } else if (protocol == N_Modbus_RTU_S) {
      jsData["type"] = 1;
      auto data = nConfig.GetModbusRtuSInfo();
      jsData["slave_addr"] = std::get<0>(data);
      jsData["baudrate"] = std::get<1>(data);
      jsData["data_format"] = std::get<2>(data);
    } else {
      jsData["type"] = 0;
      auto data = nConfig.GetSnmpInfo();
      jsData["port"] = std::get<0>(data);
      jsData["snmp_version"] = std::get<1>(data);
      jsData["snmp_read"] = std::get<2>(data);
      jsData["snmp_write"] = std::get<3>(data);
    }
    rJson["data"] = jsData;
  } else {
    auto body = req.body();
    string bodyStr = string(body.begin(), body.end());
    json js = json::parse(bodyStr.c_str());

    bool isStart = true;
    auto& nConfig = ConfigNorth::GetInstance();
    string curPro = nConfig.GetCurProtocol();
    string protocol = js["protocol"].get<string>();
    if (protocol == N_MQTT) {
      string ip = js["ip"].get<string>();
      int32_t port = js["port"].get<int32_t>();
      string name = js["name"].get<string>();

      if (curPro == protocol) {
        auto [cur_ip, cur_port, cur_name] = nConfig.GetMqttInfo();
        if (ip == cur_ip && port == cur_port && name == cur_name) {
          isStart = false;
        }
      }
      nConfig.SetCurProtocol(protocol);
      nConfig.SetMqttInfo(ip, port, name);
    } else if (protocol == N_Modbus_TCP) {
      int32_t port = js["port"].get<int32_t>();
      if (curPro == protocol) {
        auto [cur_port, model] = nConfig.GetModbusTcpInfo();
        if (port == cur_port) {
          isStart = false;
        }
      }
      nConfig.SetCurProtocol(protocol);
      nConfig.SetModbusTcpInfo(port);
    } else if (protocol == N_Modbus_RTU) {
      int32_t slave_addr = js["slave_addr"].get<int32_t>();
      int32_t baudrate = js["baudrate"].get<int32_t>();
      if (curPro == protocol) {
        auto curConfig = nConfig.GetModbusRtuInfo();
        int cur_addr = std::get<0>(curConfig);
        int cur_baudrate = std::get<1>(curConfig);
        if (cur_addr == slave_addr && cur_baudrate == baudrate) {
          isStart = false;
        }
      }
      nConfig.SetCurProtocol(protocol);
      nConfig.SetModbusRtuInfo(slave_addr, baudrate);
    } else if (protocol == N_Modbus_RTU_S) {
      int32_t slave_addr = js["slave_addr"].get<int32_t>();
      int32_t baudrate = js["baudrate"].get<int32_t>();
      if (curPro == protocol) {
        auto curConfig = nConfig.GetModbusRtuSInfo();
        int cur_addr = std::get<0>(curConfig);
        int cur_baudrate = std::get<1>(curConfig);
        if (cur_addr == slave_addr && cur_baudrate == baudrate) {
          isStart = false;
        }
      }
      nConfig.SetCurProtocol(protocol);
      nConfig.SetModbusRtuSInfo(slave_addr, baudrate);
    } else {
      int32_t port = js["port"].get<int32_t>();
      string snmp_read = js["snmp_read"].get<string>();
      string snmp_write = js["snmp_write"].get<string>();
      if (curPro == protocol) {
        auto [cur_port, cur_version, cur_read, cur_write] = nConfig.GetSnmpInfo();
        if (cur_port == port && cur_read == snmp_read && cur_write == snmp_write) {
          isStart = false;
        }
      }
      nConfig.SetCurProtocol(protocol);
      nConfig.SetSnmpInfo(port, snmp_write, snmp_read);
    }
    if (isStart) {
      nConfig.FileChange();
      nConfig.Save();
      NorthManager::GetInstance().StartNorth(protocol);
    }
  }
  rJson["error_code"] = "00";
  rJson["error_msg"] = "Succeed";
  res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);

  if (req.get_method() != "GET") {
    string r_host = (true == is_ssl) ? req.get_conn<cinatra::SSL>()->remote_address() : req.get_conn<cinatra::NonSSL>()->remote_address();
    std::string r_addr = r_host.substr(0, r_host.find(":"));
    auto lgv = req.get_header_value("Accept-language");
    std::string lg = {lgv.begin(), lgv.end()};
    auto& language = ConfigLanguage::GetInstance();
    OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "SOUTH_NORTH_CONFIG"), language.Get(lg, "NORTH_COMM"), r_addr,
                                  language.Get(lg, "SETTING"), language.Get(lg, "SUCCESS"), "");
  }
}





void handleOperation(request& req, response& res) {
  json rJson;
  auto body = req.body();
  string bodyStr = string(body.begin(), body.end());
  json js = json::parse(bodyStr.c_str());
  int action = js["action"].get<int>();

  string r_host = (true == is_ssl) ? req.get_conn<cinatra::SSL>()->remote_address() : req.get_conn<cinatra::NonSSL>()->remote_address();
  std::string r_addr = r_host.substr(0, r_host.find(":"));
  auto lgv = req.get_header_value("Accept-language");
  std::string lg = {lgv.begin(), lgv.end()};
  auto& language = ConfigLanguage::GetInstance();

  if (action == 0) {
    //等待超时再重启
    auto rebootHandler = [&]() {
      // 等待1000ms，足够回复resp给网页的时间
      std::this_thread::sleep_for(1000ms);
      SPDLOG_ERROR("start reboot");
      system("reboot");
    };
    std::thread rebootThread(rebootHandler);
    rebootThread.join();
    OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "SYS_MANAGE"), language.Get(lg, "SYS_REBOOT"), r_addr,
                                  language.Get(lg, "REBOOT"), language.Get(lg, "SUCCESS"), "");
  } else {
    auto rebootHandler = [&]() {
      // 等待1000ms，足够回复resp给网页的时间
      std::this_thread::sleep_for(1000ms);
      string curDir = ConfigSystem::GetInstance().CurrentDir();
      string filePath = curDir + "/Config";
        system(string("rm -rf " + filePath).c_str());
//      if (remove(filePath.c_str()) != 0) {
//
//      }

      filePath = ConfigSystem::GetInstance().GetAlarmFilePath();
        system(string("rm -rf " + filePath).c_str());
//      if (remove(filePath.c_str()) != 0) {
//
//      }
      //删除历史数据
      filePath = ConfigSystem::GetInstance().GetHistoryFilePath();
        system(string("rm -rf " + filePath).c_str());
//      if (remove(filePath.c_str()) != 0) {
//
//      }

        filePath = ConfigGlobal::GetInstance().GetGroupParamFilePath();
        system(string("rm -rf " + filePath).c_str());
//        if (remove(filePath.c_str()) != 0) {
//
//        }

      SPDLOG_ERROR("start restore");
      system("reboot");
    };
    std::thread rebootThread(rebootHandler);
    rebootThread.join();
    OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "SYS_MANAGE"), language.Get(lg, "RECOVERY"), r_addr,
                                  language.Get(lg, "SYS_RECOVERY"), language.Get(lg, "SUCCESS"), "");
  }

  rJson["error_code"] = "00";
  rJson["error_msg"] = "Succeed";
  res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

void handleUpdateFile(request& req, response& res) {
  json rJs;

  string r_host = (true == is_ssl) ? req.get_conn<cinatra::SSL>()->remote_address() : req.get_conn<cinatra::NonSSL>()->remote_address();
  std::string r_addr = r_host.substr(0, r_host.find(":"));
  auto lgv = req.get_header_value("Accept-language");
  std::string lg = {lgv.begin(), lgv.end()};
  auto& language = ConfigLanguage::GetInstance();
  std::string op_res = "SUCCESS";

  if (req.get_content_type() == content_type::multipart) {
    auto& files = req.get_upload_files();
    string filePath = ConfigGlobal::GetInstance().GetUploadPath() + "/upgrade.tgz";
    if (access(filePath.c_str(), F_OK) == 0) {
      remove(filePath.c_str());
    }

    for (auto& file : files) {

      std::string full_file = file.get_file_path();
      auto type_pos = full_file.find_last_of(".");
      std::string file_type = full_file.substr(type_pos+1);

      struct stat s_info;
      stat(full_file.c_str(), &s_info);

      if("tgz" != file_type || s_info.st_size >= 20*1024*1024){
        rJs["error_code"] = "99";
        rJs["error_msg"] = "Failed file type not tgz or too large";
        OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "SYS_MANAGE"), language.Get(lg, "UPGRADE"), r_addr,
                                  "upgrade.tgz", language.Get(lg, "FAILED_UPGRADE_LARGE_NOT_TGZ"), "");
        res.set_status_and_content(status_type::ok, rJs.dump(), req_content_type::json);
        ::remove(full_file.c_str());
        return;
      }
      rename(file.get_file_path().c_str(), filePath.c_str());
    }

    if (access(filePath.c_str(), F_OK) != 0) {
      rJs["error_code"] = "99";
      rJs["error_msg"] = "Failed";
      res.set_status_and_content(status_type::ok, rJs.dump(), req_content_type::json);
      return;
    }

    rJs["error_code"] = "00";
    rJs["error_msg"] = "Succeed";
  } else {
    rJs["error_code"] = "99";
    rJs["error_msg"] = "Failed";
    op_res = "FAILED";
  }
  OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "SYS_MANAGE"), language.Get(lg, "UPGRADE"), r_addr,
                                  "upgrade.tgz", op_res, "");
  res.set_status_and_content(status_type::ok, rJs.dump(), req_content_type::json);
}

bool SystemUpdate() {
  string filePath = ConfigGlobal::GetInstance().GetUploadPath() + "/upgrade.tgz";
  if (access(filePath.c_str(), F_OK) != 0) {
    return false;
  }
  SPDLOG_DEBUG("upgrade filePath:{0}  ", filePath);
  auto GetVersion = [&](string path, string& version) {
    if (access(path.c_str(), F_OK) != 0) {
      return;
    }
    string cmd = "chmod 777 " + path;
    system(cmd.c_str());
    version = Exec::Run(path + " --version");

    auto index = version.find("XBM");
    if (index != string::npos) {
      int len = version.find('\n') - index;
      version = version.substr(index, len);
    } else {
      version = "";
    }
  };

  //将升级包解压并将里面的升级脚本覆盖
  string curDir = ConfigGlobal::GetInstance().CurrentDir();
  string upgradeDir = curDir + "upgrade/";
  remove(upgradeDir.c_str());
  system(string("mkdir -p " + upgradeDir).c_str());
  system(string("tar -xf " + filePath + " -C " + upgradeDir).c_str());
  remove(filePath.c_str());

  //获取旧版本号
  string versionOld = "";
  GetVersion(curDir + "xbat", versionOld);

  //运行一次获取版本号，然后将文件夹改为版本名称
  string versionNew = "";
  GetVersion(upgradeDir + "xbat", versionNew);

  if (versionNew == "" || access(string(upgradeDir + "www").c_str(), F_OK) != 0) {
    //获取不到版本号，或没有www文件夹，升级失败并删除相关文件
    remove(upgradeDir.c_str());
    return false;
  }
  SPDLOG_DEBUG("upgrade upgradeDir:{0}  curDir:{1}", upgradeDir, curDir);
  system(string("rm -rf " + curDir + "www").c_str());  //需先删除www，否则软连接创建可能失败
  system(string("rm -rf " + curDir + "xbat").c_str());
  if (versionOld != "") {
    system(string("rm -rf " + curDir + "XBM*").c_str());
  }
  system(string("mv " + upgradeDir + " " + curDir + versionNew).c_str());
  system(string("chmod 550 "+ curDir + versionNew + "/xbat").c_str());
  system(string("chmod 750 "+ curDir + versionNew + "/www").c_str());
  system(string("ln -f " + curDir + versionNew + "/xbat " + curDir + "xbat").c_str());
  system(string("ln -sf " + curDir + versionNew + "/www " + curDir + "www").c_str());

  system(string(curDir + versionNew + "/xbat --script").c_str());

  //等待超时再重启
  auto rebootHandler = [&]() {
    std::chrono::seconds(2);  // 等待2s，足够回复resp给网页的时间
    system("reboot");
  };

  std::thread rebootThread(rebootHandler);
  rebootThread.detach();
  return true;
}

void handleSystemUpdate(request& req, response& res) {
  json rJs;
  string r_host = (true == is_ssl) ? req.get_conn<cinatra::SSL>()->remote_address() : req.get_conn<cinatra::NonSSL>()->remote_address();
  std::string r_addr = r_host.substr(0, r_host.find(":"));
  auto lgv = req.get_header_value("Accept-language");
  std::string lg = {lgv.begin(), lgv.end()};
  auto& language = ConfigLanguage::GetInstance();

  if (req.get_method() == "POST") {
    handleUpdateFile(req, res);
  }

  if (!SystemUpdate()) {
    rJs["error_code"] = "99";
    rJs["error_msg"] = "Failed";
    res.set_status_and_content(status_type::ok, rJs.dump(), req_content_type::json);
    OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "SYS_MANAGE"), language.Get(lg, "UPGRADE"), r_addr,
                                  language.Get(lg, "SYS_MANAGE"), language.Get(lg, "FAILED"), "");
    return;
  }
  rJs["error_code"] = "00";
  rJs["error_msg"] = "Okay";
  res.set_status_and_content(status_type::ok, rJs.dump(), req_content_type::json);
  OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "SYS_MANAGE"), language.Get(lg, "UPGRADE"), r_addr,
                                  language.Get(lg, "SYS_MANAGE"), language.Get(lg, "SUCCESS"), "");
}

void handleTime(request& req, response& res) {
  json rJson;
  auto& gMng = G3000Manager::GetInstance();
  if (req.get_method() == "GET") {
    json jsData = gMng.GetSystemTimeInfo();
    rJson["data"] = jsData;
  } else {
    auto body = req.body();
    string bodyStr = string(body.begin(), body.end());
    json js = json::parse(bodyStr.c_str());
    string time = js["time"].get<string>();
    int time_zone = js["time_zone"].get<int>();
    gMng.SetSystemTime(time, time_zone);
  }

  rJson["error_code"] = "00";
  rJson["error_msg"] = "Succeed";
  res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
  if (req.get_method() != "GET"){
    string r_host = (true == is_ssl) ? req.get_conn<cinatra::SSL>()->remote_address() : req.get_conn<cinatra::NonSSL>()->remote_address();
    std::string r_addr = r_host.substr(0, r_host.find(":"));
    auto lgv = req.get_header_value("Accept-language");
    std::string lg = {lgv.begin(), lgv.end()};
    auto& language = ConfigLanguage::GetInstance();
    OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "PROJECT_CONFIG"), language.Get(lg, "SETTING"), r_addr,
                                    language.Get(lg, "SET_SYS_TIME"), language.Get(lg, "SUCCESS"), "");
  }

}

void handleSystemInfo(request& req, response& res) {
  json rJson;
  auto& gMng = G3000Manager::GetInstance();
  rJson["data"] = gMng.GetSystemInfo();
  rJson["error_code"] = "00";
  rJson["error_msg"] = "Succeed";
  res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

void handleTimeSync(request& req, response& res) {
  json rJson;

  auto body = req.body();
  string bodyStr = string(body.begin(), body.end());
  json js = json::parse(bodyStr.c_str());
  string time_server = js["time_server"].get<string>();
  bool auto_update = js["auto_update"].get<bool>();
  bool now_update = js["now_update"].get<bool>();
  int ret = G3000Manager::GetInstance().SetSystemTimeSync(time_server, auto_update, now_update);
  std::string op_res = "SUCCESS";

  if (ret == 0) {
    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
  } else {
    rJson["error_code"] = "1";
    rJson["error_msg"] = "Failed";
    op_res = "FAILED";
  }
  rJson["error_code"] = "00";
  rJson["error_msg"] = "Succeed";
  res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);

  string r_host = (true == is_ssl) ? req.get_conn<cinatra::SSL>()->remote_address() : req.get_conn<cinatra::NonSSL>()->remote_address();
  std::string r_addr = r_host.substr(0, r_host.find(":"));
  auto lgv = req.get_header_value("Accept-language");
  std::string lg = {lgv.begin(), lgv.end()};
  auto& language = ConfigLanguage::GetInstance();
  OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "PROJECT_CONFIG"), language.Get(lg, "SETTING"), r_addr,
                                    language.Get(lg, "SYS_TIME_SYNC"), op_res, "");
}

void handleRelay(request& req, response& res) {
  json rJson;
  auto& gMng = G3000Manager::GetInstance();
  if (req.get_method() == "GET") {
    json jsData;
    bool bRet = gMng.GetRelayStatus();
    jsData["relay"] = bRet;
    rJson["data"] = jsData;
  } else {
    auto body = req.body();
    string bodyStr = string(body.begin(), body.end());
    json js = json::parse(bodyStr.c_str());
    bool relay = js["relay"].get<bool>();
    gMng.SetRelayStatus(relay);
    string r_host = req.get_conn<cinatra::SSL>()->remote_address();
    std::string r_addr = r_host.substr(0, r_host.find(":"));
    OpLog::GetInstance().WriteOpLog("admin", "蓄电池管理", "采集模块测试", r_addr, "继电器常开触点状态设置", "成功", "");
  }

  rJson["error_code"] = "00";
  rJson["error_msg"] = "Succeed";
  res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

void handleEnvData(request& req, response& res) {
  json rJson;
  auto& gMng = G3000Manager::GetInstance();
  auto [t1, t2, rs] = gMng.GetEnvData();


  json jsData;
  json nul;
  if (t1 > -99998) {
    jsData["t1"] = t1;
  } else {
    jsData["t1"] = nul;
  }
  if (t2 > -99998) {
    jsData["t2"] = t2;
  } else {
    jsData["t2"] = nul;
  }

  if(0 == access("/proc/net/can",F_OK)){
    int bl_en = ConfigGpio::GetInstance().IN("BL_EN");
    float ai1 = Capacity::Tool::GetMeasureV();
    jsData["ai1"] = nul;
    jsData["ai2"] = nul;
    if(ai1 > -99998) {
      if(0 == bl_en){
        jsData["ai1"] = ai1;
      }else{
        jsData["ai2"] = ai1;
      }
    }
    jsData["do1"] = ConfigGpio::GetInstance().IN("DO1_OUT");
    jsData["do2"] = ConfigGpio::GetInstance().IN("DO2_OUT");
    //lifeng PORT 号
    jsData["di1"] = ConfigGpio::GetInstance().IN("DI0_IN");
    jsData["di2"] = ConfigGpio::GetInstance().IN("DI1_IN");
    //enb ai1 or ai2
  }

  jsData["relay_status"] = rs;
  jsData["xbus_status"] = NorthManager::GetInstance().GetSleepStatus();

  rJson["data"] = jsData;
  rJson["error_code"] = "00";
  rJson["error_msg"] = "Succeed";
  res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

void handleSleepConfig(request& req, response& res) {
  json rJson;
  auto& nConfig = ConfigNorth::GetInstance();
  if (req.get_method() == "GET") {
    json js;
    auto data = nConfig.GetSleepConfig();
    js["status"] = std::get<0>(data);
    js["time"] = std::get<1>(data);
    rJson["data"] = js;
  } else {
    auto body = req.body();
    string bodyStr = string(body.begin(), body.end());
    json js = json::parse(bodyStr.c_str());
    int status = js["status"].get<int>();
    int time = 0;
    if (status) {
      time = js["time"].get<int>();
    }
    nConfig.SetSleepConfig(status, time);
    nConfig.FileChange();
    nConfig.Save();
    NorthManager::GetInstance().SetSleepConfig(status, time);

    string r_host = (true == is_ssl) ? req.get_conn<cinatra::SSL>()->remote_address() : req.get_conn<cinatra::NonSSL>()->remote_address();
    std::string r_addr = r_host.substr(0, r_host.find(":"));
    auto lgv = req.get_header_value("Accept-language");
    std::string lg = {lgv.begin(), lgv.end()};
    auto& language = ConfigLanguage::GetInstance();

    std::string op_str = language.Get(lg, "SLEEP_MOD_OPEN");
    if (0 == status) {
      std::string op_str = language.Get(lg, "SLEEP_MOD_OPEN");
    }
    OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "BAT_MANAGE"), language.Get(lg, "COLLECT_PARAM_SET"), r_addr,
                      op_str, language.Get(lg, "SUCCESS"), "");
  }

  rJson["error_code"] = "00";
  rJson["error_msg"] = "Succeed";
  res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

void handleLog(request& req, response& res) {
  if (req.get_method() == "GET") {
    nlohmann::json js;

    int32_t level = -1;
    if (!req.get_query_value("level").empty()) {
      level = req.get_query_value<int32_t>("level");
    }
    if (level >= 0 && level <= 6) {
      spdlog::set_level(static_cast<spdlog::level::level_enum>(level));
      spdlog::flush_on(static_cast<spdlog::level::level_enum>(level));

      auto ulog = spdlog::get("user_op");
      if (ulog != nullptr) {  //上述操作会将 user_op 等级也修改掉，此处恢复
        ulog->set_level(static_cast<spdlog::level::level_enum>(2));
        ulog->flush_on(static_cast<spdlog::level::level_enum>(2));
      }
    }

    js["level"] = (int)(spdlog::default_logger_raw()->level());
    res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
  } else {
    nlohmann::json js = nlohmann::json::parse(req.body());
    try {
      int level = js["level"].get<int>();
      if (level >= 0 && level <= 6) {
        spdlog::set_level(static_cast<spdlog::level::level_enum>(level));
        spdlog::flush_on(static_cast<spdlog::level::level_enum>(level));

        auto ulog = spdlog::get("user_op");
        if (ulog != nullptr) {  //上述操作会将 user_op 等级也修改掉，此处恢复
          ulog->set_level(static_cast<spdlog::level::level_enum>(2));
          ulog->flush_on(static_cast<spdlog::level::level_enum>(2));
        }
        res.set_status_and_content(status_type::ok, "OK");
        return;
      }
    } catch (const std::exception& e) {
    }
    res.set_status_and_content(status_type::internal_server_error, "Fail");
  }
}

void HandleSystemBackup(request& req, response& res) {
  string curPath = ConfigGlobal::GetInstance().CurrentDir();
  string downloadPath = curPath + "/www/download/";
  if (access(downloadPath.c_str(), F_OK) != 0) {
    mkdir(downloadPath.c_str(), S_IRWXU | S_IRWXG | S_IRWXO);
  }
  string fileDir = downloadPath + "system_backup.tgz";
  if (access(fileDir.c_str(), F_OK) == 0) {
    remove(fileDir.c_str());
  }

  string cmd = "cp -r " + curPath + "/Config " + downloadPath;
  system(cmd.c_str());

  string filePath = ConfigGlobal::GetInstance().GetGroupParamFilePath();
    if (access(filePath.c_str(), F_OK) == 0) {
        system(string("cp -r " + filePath + " " + downloadPath + "/Config").c_str());
    }

  cmd = "cd " + downloadPath + " && tar -czf " + fileDir + " Config";
  system(cmd.c_str());

  string r_host = (true == is_ssl) ? req.get_conn<cinatra::SSL>()->remote_address() : req.get_conn<cinatra::NonSSL>()->remote_address();
  std::string r_addr = r_host.substr(0, r_host.find(":"));
  auto lgv = req.get_header_value("Accept-language");
  std::string lg = {lgv.begin(), lgv.end()};
  auto& language = ConfigLanguage::GetInstance();
  OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "SYS_MANAGE"), language.Get(lg, "BACKUP"), r_addr,
                                    language.Get(lg, "BACKUP_DOWNLOAD"), "成功", "");

}

void handleSystemImport(request& req, response& res) {
  json rJson;

  string r_host = (true == is_ssl) ? req.get_conn<cinatra::SSL>()->remote_address() : req.get_conn<cinatra::NonSSL>()->remote_address();
  std::string r_addr = r_host.substr(0, r_host.find(":"));
  auto lgv = req.get_header_value("Accept-language");
  std::string lg = {lgv.begin(), lgv.end()};
  auto& language = ConfigLanguage::GetInstance();

  auto& files = req.get_upload_files();
  string curPath = ConfigGlobal::GetInstance().CurrentDir();
  string filePath = curPath + "system_backup.tgz";

  if (access(filePath.c_str(), F_OK) == 0) {
    remove(filePath.c_str());
  }

  for (auto& file : files) {
    std::string full_file = file.get_file_path();
    auto type_pos = full_file.find_last_of(".");
    std::string file_type = full_file.substr(type_pos+1);
    struct stat s_info;
      stat(full_file.c_str(), &s_info);
      if("tgz" != file_type || s_info.st_size >= 20*1024*1024){
        rJson["error_code"] = "99";
        rJson["error_msg"] = "Failed";
        res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
        remove(full_file.c_str());
        OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "SYS_MANAGE"), language.Get(lg, "RECOVERY"), r_addr,
                                    language.Get(lg, "SYS_RECOVERY"), language.Get(lg, "FAILED"), "");
        return;
      }
    rename(file.get_file_path().c_str(), filePath.c_str());
  }

  string configPath = curPath + "Config_backup";
  string cmd = "mkdir -p " + configPath;
  system(cmd.c_str());

  cmd = "tar -xf " + filePath + " -C " + configPath;
  system(cmd.c_str());

  cmd = "cp -rf " + curPath + "Config_backup/Config/* " + curPath + "Config";
  system(cmd.c_str());

  string gFile = ConfigGlobal::GetInstance().GetGroupParamFilePath();
  if (access(gFile.c_str(), F_OK) != 0) {
      mkdir(gFile.c_str(), S_IRWXU | S_IRGRP | S_IXGRP);
  }
  cmd = "cp -rf " + curPath + "Config_backup/Config/GroupParamFile/* " + gFile;
  system(cmd.c_str());

  system(string("rm -rf " + configPath).c_str());
  system(string("rm -rf " + filePath).c_str());

  string alarmPath = ConfigSystem::GetInstance().GetAlarmFilePath() + "/RealAlarmData";
  system(string("rm -rf " + alarmPath).c_str());
  //等待超时再重启
  auto rebootHandler = [&]() {
    // 等待1000ms，足够回复resp给网页的时间
    std::this_thread::sleep_for(2000ms);
    SPDLOG_ERROR("start reboot");
    system("reboot");
  };
  std::thread rebootThread(rebootHandler);
  rebootThread.join();

  rJson["error_code"] = "00";
  rJson["error_msg"] = "Succeed";
  res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
  OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "SYS_MANAGE"), language.Get(lg, "RECOVERY"), r_addr,
                                    language.Get(lg, "SYS_RECOVERY"), language.Get(lg, "SUCCESS"), "");
}

void handleSystemCancel(request& req, response& res) {
  string filePath = ConfigGlobal::GetInstance().GetUploadPath() + "/upgrade.tgz";
  if (access(filePath.c_str(), F_OK) == 0) {
    remove(filePath.c_str());
  }
  json rJs;
  rJs["error_code"] = "00";
  rJs["error_msg"] = "Succeed";
  res.set_status_and_content(status_type::ok, rJs.dump(), req_content_type::json);
}

void handleLcdLanguage(request& req, response& res) {
  json rJson;
    auto& nConfig = ConfigLanguage::GetInstance();
  if (req.get_method() == "GET") {
    auto lg = nConfig.GetLanguage();
    json js;
    js["language"] = lg;
    rJson["data"] = js;
  } else {
    auto body = req.body();
    string bodyStr = string(body.begin(), body.end());
    json js = json::parse(bodyStr.c_str());
    string lg_set = js["language"].get<string>();

    auto rt =  nConfig.SetLanguage(lg_set);
    if (false == rt) {
      rJson["error_code"] = "1";
      rJson["error_msg"] = "Failed";
      res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
      return;
    }else{
    nConfig.FileChange();
    nConfig.Save();
    }

    string r_host = (true == is_ssl) ? req.get_conn<cinatra::SSL>()->remote_address() : req.get_conn<cinatra::NonSSL>()->remote_address();
    std::string r_addr = r_host.substr(0, r_host.find(":"));
    auto lgv = req.get_header_value("Accept-language");
    std::string lg = {lgv.begin(), lgv.end()};
    auto& language = ConfigLanguage::GetInstance();
    std::string set_rt = false == rt ? "FAILED" : "SUCCESS";
    OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "SYS_MANAGE"), language.Get(lg, "SYS_MANAGE"), r_addr,
                                    language.Get(lg, "LCD_LANGUAGE"), set_rt, "");
  }
  rJson["error_code"] = "00";
  rJson["error_msg"] = "Succeed";
  res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

tuple<string, bool, int>  CheckOnline(const string& ip){
  auto client = cinatra::client_factory::instance().new_client();
  // http://192.168.2.250/download/alarm_threshold.csv
  std::string uri = "http://" + ip +"/api/v4/system/gateway/online";
  response_data result = client->get(uri, 1);
  auto body = result.resp_body;
  string bodyStr = string(body.begin(), body.end());

  bool rst = false;
  string name = "-";
  int ac = 0;
  try{
    json js = json::parse(bodyStr.c_str());
    rst = js["online"].get<bool>();
    name = js["name"].get<string>();
    ac = js["alarm_count"].get<int>();
  }catch (const std::exception& e) {
    return {name, rst, ac};
  }
    return {name, rst, ac};
}

bool SyncFriends(const string& ip, const json& fred){
  auto client = cinatra::client_factory::instance().new_client();
  // http://192.168.2.250/download/alarm_threshold.csv
  std::string url = "http://" + ip +"/api/v4/system/online";
  response_data result = client->post(url, fred, req_content_type::json,1);

  auto body = result.resp_body;

  string bodyStr = string(body.begin(), body.end());
  string rst = "";
  client->close();
  try{
    json js = json::parse(bodyStr.c_str());
    rst = js["error_code"].get<string>();
  }catch (const std::exception& e) {
    return false;
  }
    return "00" == rst;
}

void handleSystemOnline(request& req, response& res) {
  json rJson;
  json jsList = json::array();
  json jsData;
  json jsReq;
  string host = req.get_conn<cinatra::SSL>()->local_address();  //ip:port
  host = host.substr(0, host.find(":"));
  if (req.get_method() == "POST")
  {
    std::vector<FriendInfo> f_vec;
    std::vector<string> ip_vec;
    auto body = req.body();
    string bodyStr = string(body.begin(), body.end());
    json js = json::parse(bodyStr.c_str());
    bool del_self = false;
    try{
        jsReq = js["data"];
        int total = jsReq["total"].get<int>();
        string act = jsReq["action"];
        json list = jsReq["list"];
        SPDLOG_ERROR("------ in handleSystemOnline act:{0}", act);
        if("build" == act){
          bool has_localhost = false;
          int i = 0;
          for(; i < list.size(); i++){
              json js_gate;
              tuple<string, bool, int>rst = {"-", true, 0};
              json js = list[i];
              string ip = js["ip"].get<string>();
              //act -1 del    act 1 add
              int act = 1;
              act = js["action"].get<int>();
              SPDLOG_ERROR("++++++ friend ip:{0} action:{1}", ip, act);

              js_gate["index"] = i+1;
              js_gate["ip"] = ip;
              js_gate["act"] = act;
              if(ip == host){ //混有本机ip,pass
                has_localhost = true;
                js_gate["name"] = ConfigFriend::GetInstance().GetName();
                js_gate["online"] = true;
                js_gate["self"] = true;
                js_gate["alarm_count"] = AlarmManager::GetInstance().GetAlarmSize();
                if(-1 == act){
                  del_self = true;
                }
              }else{
                if(1 == act){
                  rst = CheckOnline(ip);
                  js_gate["name"] = std::get<0>(rst);
                  js_gate["online"] = std::get<1>(rst);
                  js_gate["alarm_count"] = std::get<2>(rst);
                  js_gate["self"] = false;
                }else{
                  js_gate["name"] = "delet";
                  js_gate["online"] = false;
                  js_gate["alarm_count"] = 0;
                  js_gate["self"] = false;
                }
                ip_vec.push_back(ip);
                f_vec.push_back(FriendInfo(ip,act,std::get<0>(rst),std::get<1>(rst), std::get<2>(rst)));
              }
              jsList.push_back(js_gate);
              ConfigFriend::GetInstance().UpdateFriend(f_vec);
          }
        //加上本机,同步到其他机器.
          if(false == has_localhost){
              json js_gate;
              js_gate["index"] = i+1;
              js_gate["ip"] = host;
              js_gate["name"] = ConfigFriend::GetInstance().GetName();
              js_gate["online"] = true;
              js_gate["self"] = true;
              js_gate["alarm_count"] = AlarmManager::GetInstance().GetAlarmSize();
              jsList.push_back(js_gate);
          }
          jsData["total"] = jsList.size();
          jsData["list"] = jsList;
          jsData["action"] = "sync";
          rJson["data"] = jsData;

          //all reachable so next is sync
          for(int i=0;i<ip_vec.size();i++){
            bool rt_sync = SyncFriends(ip_vec[i], rJson.dump());
            // if (false == rt_sync){
            //     rJson["error_code"] = "99";
            //     rJson["error_msg"] = "sync friend false : " + ip_vec[i];
            //     res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
            //     return;
            // }
          }
        }else{//sync only save
          for(int i = 0; i < list.size(); i++){
              json js_gate;
              json js = list[i];
              string ip = js["ip"].get<string>();
              if(host == ip){
                del_self = true;
                break;
              }
              string nm = js["name"].get<string>();
              bool onl = js["online"].get<bool>();
              int ac = js["alarm_count"].get<int>();
              int act = js["act"].get<int>();
              f_vec.push_back(FriendInfo(ip,act,nm,onl,ac));
            }
            if(true == del_self){
              ConfigFriend::GetInstance().ClearFriend();
            }else{
              ConfigFriend::GetInstance().UpdateFriend(f_vec);
            }
        }
        ConfigFriend::GetInstance().FileChange();
        ConfigFriend::GetInstance().Save();
    }
    catch (const std::exception& e) {
        rJson["error_code"] = "99";
        rJson["error_msg"] = e.what();
        res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
        return;
    }

  }else{
    auto& config = ConfigFriend::GetInstance();
    auto all_f = config.GetAllFriends();
    json jsList = json::array();
    json js;
    js["index"] = 1;
    js["ip"] = host;
    js["name"] = config.GetName();
    js["online"] = true;
    js["self"] = true;
    js["alarm_count"] = AlarmManager::GetInstance().GetAlarmSize();
    jsList.push_back(js);
    for (int i = 0; i < all_f.size(); i++) {
      auto frd = all_f[i];
      json js;
      js["index"] = i+2;
      js["ip"] = frd.ip;
      js["name"] = frd.name;
      js["online"] = frd.online;
      js["alarm_count"] = frd.alarm_count;
      js["self"] = false;
      jsList.push_back(js);
    }
    jsData["total"] = all_f.size();
    jsData["list"] = jsList;
    rJson["data"] = jsData;
  }

  rJson["error_code"] = "00";
  rJson["error_msg"] = "Succeed";
  res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

//收到针对本机是否在线的请求,就返回在线
void handleGatewayOnline(request& req, response& res) {
    json rJson;
    rJson["name"] = ConfigFriend::GetInstance().GetName();
    rJson["alarm_count"] = AlarmManager::GetInstance().GetAlarmSize();
    rJson["online"] = true;
    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);

}

void getNetwork(request &req, response &res) {
  json rJs;
  json data;
  auto GetNetConfig = [&](const string &name) {
    json ethJs;
    ethJs["name"] = name;
    // Network::CheckFile(name.c_str());
    auto network = Network::GetNetWorkByName(name.c_str());

    ethJs["ip"] = std::get<0>(network);
    ethJs["mask"] = std::get<1>(network);
    ethJs["gateway"] = std::get<2>(network);
    ethJs["mac"] = std::get<3>(network);
    data.push_back(ethJs);
  };

  GetNetConfig("bond0");
  GetNetConfig("eth0");
  GetNetConfig("eth1");
  rJs["status"] = Network::GetBondStatus();
  rJs["data"] = data;
  rJs["error_code"] = "00";
  rJs["error_msg"] = "Okay";
  res.set_status_and_content(status_type::ok, rJs.dump(), req_content_type::json);
}

void setNetwork(request &req, response &res) {
  json rJs;
  auto sv = req.body();
  string bodyStr = string(sv.begin(), sv.end());
  json body = nlohmann::json::parse(bodyStr.c_str());
  try {
    string sInterfaceId = body["name"];
    string address = body["ip"];
    string netmask = body["mask"];
    string gateway = body["gateway"];
    int status = body["status"];

    if (sInterfaceId == "" || address == "" || netmask == "") {
      rJs["error_code"] = "-1";
      rJs["error_msg"] = "Failed";
      res.set_status_and_content(status_type::ok, rJs.dump(),
                                 req_content_type::json);
      return;
    }
    if (Network::SetNetwork(sInterfaceId, address, netmask, gateway, status)) {
      rJs["error_code"] = "00";
      rJs["error_msg"] = "Okay";
      res.set_status_and_content(status_type::ok, rJs.dump(),
                                 req_content_type::json);
      return;
    }
  } catch (const std::exception &e) {
  }

  rJs["error_code"] = "99";
  rJs["error_msg"] = "Failed";
  res.set_status_and_content(status_type::ok, rJs.dump(),req_content_type::json);
}

void handleNetworkWithBond(request &req, response &res) {
#ifdef RAINBOW_C
  if (req.get_method() == "GET") {
    json rJs;
    json data = json::array();

    rJs["status"] = 0;
    rJs["data"] = data;
    rJs["error_code"] = "00";
    rJs["error_msg"] = "Okay";
    res.set_status_and_content(status_type::ok, rJs.dump(),
                               req_content_type::json);
  } else {
    json rJs;
    rJs["error_code"] = "99";
    rJs["error_msg"] = "Failed";
  }
#else
  if (req.get_method() == "GET") {
    getNetwork(req, res);
  } else {
    setNetwork(req, res);
  }
#endif
}

void getRoute(request &req, response &res) {
  json rJs;
  json jsData;
  json jsList = json::array();

  auto routes = Network::GetRoutes();
  for (auto &r : routes) {
    json js;
    js["Destination"] = r.dest;
    js["Gateway"] = r.mask;
    js["Genmask"] = r.gway;
    js["Iface"] = r.intf;
    js["action"] = r.action;
    jsList.push_back(js);
  }
  jsData["total"] = routes.size();
  jsData["list"] = jsList;

  rJs["data"] = jsData;
  rJs["error_code"] = "00";
  rJs["error_msg"] = "Okay";
  res.set_status_and_content(status_type::ok, rJs.dump(), req_content_type::json);
}

void setRoute(request &req, response &res) {
  json rJs;
  auto sv = req.body();
  string bodyStr = string(sv.begin(), sv.end());
  json body = nlohmann::json::parse(bodyStr.c_str());
  string error_msg = "";
  SPDLOG_ERROR("+++ in setRoute");

  try {
    std::vector<RouteInfo> req_route;
    json data = body["data"];
    int total = data["total"].get<int>();
    json list = data["list"];
    SPDLOG_ERROR("+++ in setRoute list_size:{0} total:{1}", list.size(), total);

    for(int i=0; i < list.size(); i++){
        json js = list[i];
        string dest = js["Destination"].get<string>();
        string gway = js["Gateway"].get<string>();
        string mask = js["Genmask"].get<string>();
        string ifac = js["Iface"].get<string>();
        int act = js["action"].get<int>();
        req_route.push_back(RouteInfo(dest, gway, mask, ifac, act));
    }
      error_msg = Network::UpdateRoutes(req_route);
  } catch (const std::exception &e) {
    error_msg = "json param parse error";
    rJs["error_code"] = "99";
    rJs["error_msg"] = error_msg;
    res.set_status_and_content(status_type::ok, rJs.dump(),req_content_type::json);
    return;
  }
  if(!error_msg.empty()){
      rJs["error_code"] = "99";
      rJs["error_msg"] = error_msg;
  }else{
    rJs["error_code"] = "00";
    rJs["error_msg"] = "Okay";
  }
  res.set_status_and_content(status_type::ok, rJs.dump(),req_content_type::json);
}

void handleRoute(request& req, response& res) {
  if (req.get_method() == "GET") {
    getRoute(req, res);
  } else {
    setRoute(req, res);
  }
}

void handleHostName(request& req, response& res) {
  json rJs;
  if (req.get_method() == "GET") {
    rJs["name"] = ConfigFriend::GetInstance().GetName();
    rJs["error_code"] = "00";
    rJs["error_msg"] = "Okay";
  } else {
    std::string nm = std::string(req.get_query_value("name"));
    if(nm.empty()){
      rJs["error_code"] = "99";
      rJs["error_msg"] = "name empty";
    }else{
      rJs["error_code"] = "00";
      rJs["error_msg"] = "Okay";
      ConfigFriend::GetInstance().UpdateName(nm);
    }
  }
  res.set_status_and_content(status_type::ok, rJs.dump(), req_content_type::json);
}

static void checkFriendHandler() {
    auto& cfg = ConfigFriend::GetInstance();
    while (true)
    {
      auto freds = cfg.GetAllFriends();
      for(int i=0;i<freds.size();i++){
        auto fred = freds[i];
        auto rst_ck = CheckOnline(fred.ip);
        string cur_na = std::get<0>(rst_ck);
        auto cur_on = std::get<1>(rst_ck);
        int cur_ac = std::get<2>(rst_ck);

        if(fred.online != cur_on || fred.name != cur_na || fred.alarm_count != cur_ac){
          fred.online = cur_on;
          if(true == cur_on){
            fred.name = cur_na;
            fred.alarm_count = cur_ac;
          }
          cfg.UpdateFriend(fred);
          cfg.FileChange();
          cfg.Save();
        }
        std::this_thread::sleep_for(std::chrono::seconds(2));
      }
      std::this_thread::sleep_for(std::chrono::seconds(2));
    }
  };

void handleStorageInfo(request& req, response& res) {
  json rJson;
  auto& gMng = G3000Manager::GetInstance();
  rJson["data"] = gMng.GetStorageInfo();
  rJson["error_code"] = "00";
  rJson["error_msg"] = "Succeed";
  res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

void handleSystemOpRecord(request& req, response& res) {
  json rJson;
  auto body = req.body();
  string bodyStr = string(body.begin(), body.end());
  json js = json::parse(bodyStr.c_str());
  auto js_page = js["page"];
  int page_number = js_page["number"];
  int page_size = js_page["size"];

  std::string where_desc = "";
  std::string where_t_gt = "";
  std::string where_t_lt = "";
  std::string where_user = "";

  json js_where_terms = js["where"][0]["terms"];
  int where_term_c = js_where_terms.size();
  for(int i = 0; i< where_term_c; i++){
    std::string field_v = js_where_terms[i]["field"];
    std::string op_v = js_where_terms[i]["operator"];
    std::string value_v = js_where_terms[i]["value"];

    if (field_v == "desc") {
            where_desc = value_v;
    } else if (field_v == "time") {
        if (op_v == "gt") {
            where_t_gt = value_v;
        } else if (op_v == "lt") {
            where_t_lt = value_v;
        }
    } else if (field_v == "user") {
        where_user = value_v;
    } else {
        continue;
    }
  }

  std::string sort_field = js["sorts"][0]["field"];
  std::string sort_type = js["sorts"][0]["type"];

  SPDLOG_TRACE(" handle op log number:{0} size:{1} gt:{2} lt:{3} field:{4} type:{5}", page_number, page_size, where_t_gt, where_t_lt, sort_field, sort_type);

  S_OpLogResult log_result;
  int res_count = 0;
  OpLog::GetInstance().GetOpLog(log_result, where_user, where_t_gt, where_t_lt, where_desc, sort_field, sort_type, page_number, page_size, res_count);
  int log_count = log_result.id.size();
  json js_data;
  auto res_arr = json::array();

  SPDLOG_TRACE(" log_return:{0} log_count:{1}",res_count,log_count);
  for(int i=0; i<log_count; i++){
    json js_obj;
    js_obj["id"] = log_result.id[i];
    js_obj["user"] = log_result.user[i];
    js_obj["module"] = log_result.module_name[i];
    js_obj["type"] = log_result.type[i];
    js_obj["ip"] = log_result.ip[i];
    js_obj["desc"] = log_result.desc[i];
    js_obj["result"] = log_result.result[i];
    js_obj["time"] = log_result.time[i];
    res_arr.push_back(js_obj);
  }

  js_data["records"] = res_arr;
  json rsp_page;
  rsp_page["size"] = 20;
  rsp_page["number"] = page_number;
  rsp_page["total"] = res_count;
  js_data["page"] = rsp_page;

  rJson["data"] = js_data;
  rJson["error_code"] = "00";
  rJson["error_msg"] = "Succeed";
  res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

void InitSystemHandler(std::shared_ptr<cinatra::http_server> server) {
  if(nullptr == server){
      SPDLOG_ERROR("init server null");
      return;
  }
  is_ssl = false;
  server->set_http_handler<GET, POST, DEL>("/api/v3/system/whitelist", handleWhitelist, check_host{},
                                           log_user{});  //白名单功能
  server->set_http_handler<GET, POST>("/api/v3/system/network_addr", handleNetWork, check_host{}, log_user{});                                          //网络配置
  server->set_http_handler<POST>("/api/v3/bat/alarm/temp_threshold", handleTempThreshold, check_host{});  //设置环境温度阀值
  server->set_http_handler<GET, POST>("/api/v3/system/north_interface", handleNorth, check_host{},
                                      log_user{});  //北向处理

  server->set_http_handler<POST>("/api/v3/system/operation", handleOperation, check_host{},
                                 log_user{});  //重启or重置系统
  server->set_http_handler<POST>("/api/v3/system/sysfile_upload", handleUpdateFile, check_host{},
                                 log_user{});  //系统升级文件上传
  server->set_http_handler<GET, POST>("/api/v3/system/upgrade", handleSystemUpdate, check_host{},
                                      log_user{});  //执行系统升级
  server->set_http_handler<GET>("/api/v3/system/cancel_upgrade", handleSystemCancel, check_host{},
                                log_user{});  //取消系统升级
  server->set_http_handler<GET, POST>("/api/v3/system/time", handleTime, check_host{},
                                      log_user{});  //获取or设置系统时间
  server->set_http_handler<POST>("/api/v3/system/time_sync", handleTimeSync, check_host{}, log_user{});  //设置时间同步
  server->set_http_handler<GET>("/api/v3/system/system_info", handleSystemInfo, check_host{});  //获取系统信息
  server->set_http_handler<GET, POST>("/api/v3/bat/test/relay", handleRelay, check_host{},
                                      log_user{});  //获取设置继电器开闭

  server->set_http_handler<GET>("/api/v3/bat/data/env/status", handleEnvData, check_host{});  //获取环境数据

  server->set_http_handler<GET, POST>("/api/v3/bat/param/sleep", handleSleepConfig, check_host{},
                                      log_user{});                                                        //睡眠设置
  server->set_http_handler<GET, POST>("/api/v3/bat/log", handleLog, check_host{}, log_user{});            //日志等级
  server->set_http_handler<POST>("/api/v3/system/import", handleSystemImport, check_host{}, log_user{});  //系统备份导入
  server->set_http_handler<GET, POST>("/api/v3/system/lcd_language", handleLcdLanguage, check_host{});
  server->set_http_handler<GET, POST>("/api/v4/system/online", handleSystemOnline, check_host{});      //为外部调用提供接口
  server->set_http_handler<GET>("/api/v4/system/gateway/online", handleGatewayOnline, check_host{});      //为内部网关之间判断在线的接口
  server->set_http_handler<GET, PUT, POST>("/api/v4/system/network/lan", handleNetworkWithBond, log_user{});
  server->set_http_handler<GET, POST>("/api/v4/system/network/route", handleRoute,log_user{});  //白名单功能
  server->set_http_handler<POST>("/api/v3/system/op_record", handleSystemOpRecord, check_host{}, log_user{});  //日志审计
  server->set_http_handler<GET>("/api/v4/system/storage/information", handleStorageInfo, check_host{}, log_user{});
  server->set_http_handler<GET, POST>("/api/v4/system/host_name", handleHostName,log_user{});  //白名单功能

  std::thread checkThread(checkFriendHandler);
  checkThread.detach();
}

void InitSystemHandlerSsl(std::shared_ptr<cinatra::http_ssl_server> server) {
  if(nullptr == server){
      SPDLOG_ERROR("init server null");
      return;
  }
  is_ssl = true;
  server->set_http_handler<GET, POST, DEL>("/api/v3/system/whitelist", handleWhitelist, check_host{},
                                           log_user{});  //白名单功能
  server->set_http_handler<GET, POST>("/api/v3/system/network_addr", handleNetWork, check_host{}, log_user{});                                          //网络配置
  server->set_http_handler<POST>("/api/v3/bat/alarm/temp_threshold", handleTempThreshold, check_host{});  //设置环境温度阀值
  server->set_http_handler<GET, POST>("/api/v3/system/north_interface", handleNorth, check_host{},
                                      log_user{});  //北向处理

  server->set_http_handler<POST>("/api/v3/system/operation", handleOperation, check_host{},
                                 log_user{});  //重启or重置系统
  server->set_http_handler<POST>("/api/v3/system/sysfile_upload", handleUpdateFile, check_host{},
                                 log_user{});  //系统升级文件上传
  server->set_http_handler<GET, POST>("/api/v3/system/upgrade", handleSystemUpdate, check_host{},
                                      log_user{});  //执行系统升级
  server->set_http_handler<GET>("/api/v3/system/cancel_upgrade", handleSystemCancel, check_host{},
                                log_user{});  //取消系统升级
  server->set_http_handler<GET, POST>("/api/v3/system/time", handleTime, check_host{},
                                      log_user{});  //获取or设置系统时间
  server->set_http_handler<POST>("/api/v3/system/time_sync", handleTimeSync, check_host{}, log_user{});  //设置时间同步
  server->set_http_handler<GET>("/api/v3/system/system_info", handleSystemInfo, check_host{});  //获取系统信息
  server->set_http_handler<GET, POST>("/api/v3/bat/test/relay", handleRelay, check_host{},
                                      log_user{});  //获取设置继电器开闭

  server->set_http_handler<GET>("/api/v3/bat/data/env/status", handleEnvData, check_host{});  //获取环境数据

  server->set_http_handler<GET, POST>("/api/v3/bat/param/sleep", handleSleepConfig, check_host{},
                                      log_user{});                                                        //睡眠设置
  server->set_http_handler<GET, POST>("/api/v3/bat/log", handleLog, check_host{}, log_user{});            //日志等级
  server->set_http_handler<POST>("/api/v3/system/import", handleSystemImport, check_host{}, log_user{});  //系统备份导入
  server->set_http_handler<GET, POST>("/api/v3/system/lcd_language", handleLcdLanguage, check_host{});
  server->set_http_handler<GET, POST>("/api/v4/system/online", handleSystemOnline, check_host{});      //为外部调用提供接口
  server->set_http_handler<GET>("/api/v4/system/gateway/online", handleGatewayOnline, check_host{});      //为内部网关之间判断在线的接口
  server->set_http_handler<GET, PUT, POST>("/api/v4/system/network/lan", handleNetworkWithBond, log_user{});
  server->set_http_handler<GET, POST>("/api/v4/system/network/route", handleRoute,log_user{});  //白名单功能
  server->set_http_handler<POST>("/api/v3/system/op_record", handleSystemOpRecord, check_host{}, log_user{});  //日志审计
  server->set_http_handler<GET>("/api/v4/system/storage/information", handleStorageInfo, check_host{}, log_user{});
  std::thread checkThread(checkFriendHandler);
  checkThread.detach();
}