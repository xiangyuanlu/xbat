#include <iostream>
#include <sstream>
#include <unordered_map>

#include <handy/handy.h>
#include <Poco/StreamCopier.h>
#include "Poco/Net/HTTPRequest.h"
#include "Poco/Net/HTTPResponse.h"
#include "Poco/Net/HTTPClientSession.h"

#include "../common/http/multipart_parser.h"
#include "web_server.h"
#include "api_handler/handler.h"

using namespace std;
using  namespace Poco;
using namespace std::placeholders;
using namespace handy;
using Poco::Net::HTTPRequest;
using Poco::Net::HTTPResponse;
using Poco::Net::HTTPClientSession;
void parseAddr(const string& addr, string &host, unsigned int &port){
    auto vs = SplitString(addr, ":");
    if (vs.size()==1){
        host = "127.0.0.1";
        port = 80;
        return;
    }
    if (vs.size()==2){
        host = vs.at(0);
        port = DecStringToInt(vs.at(1));
    }
}

HttpCallBack decorate(const HttpCallBack &cb) {
    return [=](const HttpConnPtr &con) {
        HttpResponse &resp = con.getResponse();
        resp.clear();

        try {
            resp.headers["Content-Type"] = "application/json";
            resp.setStatus(200, "OK");

            cb(con);

            con.sendResponse();
            if (con.getRequest().version == "HTTP/1.0") {
                con->close();
            }
        } catch (const std::exception& e) {
            Errorf("%s", e.what());
            string err(e.what());
            resp.setStatus(500, "Internal server error: " + err);
            con.sendResponse();
            if (con.getRequest().version == "HTTP/1.0") {
                con->close();
            }
        }
    };
}

HttpCallBack jsonFileHandler(const string &fpath) {
    return [=](const HttpConnPtr &con) {
        HttpResponse &resp = con.getResponse();
        resp.clear();
        resp.headers["Content-Type"] = "application/json";
        resp.setStatus(200, "OK");

        con.sendFile(fpath);

        if (con.getRequest().version == "HTTP/1.0") {
            con->close();
        }
    };
}

HttpCallBack htmlFileHandler(const string &fpath) {
    return [=](const HttpConnPtr &con) {
        HttpResponse &resp = con.getResponse();
        resp.clear();
        resp.headers["Content-Type"] = "text/html";
        resp.setStatus(200, "OK");

        con.sendFile(fpath);

        if (con.getRequest().version == "HTTP/1.0") {
            con->close();
        }
    };
}

XBatServer::XBatServer(MultiBase *base) : server(base){
}

XBatServer::~XBatServer(){
}

void XBatServer::serverFile(const string &prefix, const string &root) {
    // 用于代理文件
    if (prefix[0] != '/' || prefix[prefix.length()-1] != '/') {
        Errorf("error route: '%s', should start with '/' and end with '/'", prefix.c_str());
    }
    m_mapRouter[prefix] = root;
}

void XBatServer::redirect(const string &src, const string &dst) {
    // 用于重定向
    m_mapRedirect[src] = dst;
}

void XBatServer::streamRedirect(const string &src, const string &dst) {
    // 用于流重定向
    m_mapStreamRedirect[src] = dst;
}

int XBatServer::ServerBind(CJsonObject &configObj) {
    CJsonObject loggerObj = configObj["logger"];
    CJsonObject globalObj = configObj["global"];
    CJsonObject serverObj = configObj["server"];
    int port = 80;
    serverObj.Get("port", port);

    int ret = server.bind("", port);
    if (ret) {
        Errorf("bind failed %d %s", errno, strerror(errno));
    }

    string dir_web_root = globalObj("dir_web_root");
    serverFile("/", dir_web_root);
    redirect("/", "/index.html");
    cout <<"root:"<<dir_web_root<<endl;
    //---------------------------鉴权------------------------------------------------
    server.onPost("/api/v2/auth/login", decorate(loginHandler));//登录
    server.onPost("/api/v2/auth/logout", decorate(logoutHandler));//注销
    server.onPost("/api/v2/auth/change_password", decorate(changePasswordHandler));//修改密码
    server.onGet("/api/v3/auth/white_list", decorate(checkClientIpHandler));//校验ip白名单

    //---------------------------网络配置----------------------------------------
    server.onGet("/api/v3/system/network_addr", decorate(getNetworkInfoHandler));//网络配置 - 获取
    server.onPost("/api/v3/system/network_addr", decorate(setNetworkInfoHandler));//网络配置 - 以太网配置
    server.onGet("/api/v3/system/whitelist", decorate(getWhitelistHandler));//IP白名单获取
    server.onPost("/api/v3/system/whitelist", decorate(setWhitelistHandler));//IP白名单添加/修改
    server.onDelete("/api/v3/system/whitelist", decorate(delWhitelistHandler));//IP白名单删除

    //---------------------------南北向配置-------------------------------------------
    server.onGet("/api/v3/system/xbus", decorate(getXbusInfoHandler));//南向通讯参数获取
    server.onPost("/api/v3/system/xbus", decorate(setXbusInfoHandler));//南向通讯参数配置
    server.onGet("/api/v3/system/north_interface", decorate(getNorthInterHandler));//北向通讯参数获取
    server.onPost("/api/v3/system/north_interface", decorate(setNorthInterHandler));//北向通讯参数配置

    //---------------------------系统管理-------------------------------------
    server.onPost("/api/v3/system/reboot_system", decorate(sysRebootHandler));//设备操作 - 重启
    server.onPost("/api/v3/system/restore_system", decorate(sysRestoreHandler));//恢复出厂设置
    server.onPost("/api/v3/system/sysfile_upload", decorate(sysFileUploadHandler));//系统文件上传
    server.onGet("/api/v3/system/upgrade", decorate(sysUpgradeHandler));//系统升级
    server.onGet("/api/v3/system/cancel_upgrade", decorate(sysCancelUpgrHandler));//取消系统升级

    server.onPost("/api/v3/system/time_sync", decorate(systemTimeSyncHandler));//设置时间同步
    server.onPost("/api/v3/system/set_time", decorate(setSysTimeHandler));//设置时间
    server.onGet("/api/v3/system/time_info", decorate(getSysTimeHandler));//获取时间
    server.onGet("/api/v3/system/system_info", decorate(getSysInfoHandler));//获取系统信息

    //---------------------------告警------------------------------------------------
    server.onGet("/api/v3/bat/alarm/threshold", decorate(getThresholdHandler));//告警阈值 - 获取
    server.onPost("/api/v3/bat/alarm/threshold", decorate(setThresholdHandler));//告警阈值 - 更改
    server.onPost("/api/v3/bat/alarm/temp_threshold", decorate(setEnvThresholdHandler));//温度告警阀值/继电器告警关联设置-更改
    server.onPost("/api/v3/bat/alarm/import", decorate(importAlarmFileHandler));  //告警设置文件导入 csv
    server.onGet("/api/v3/bat/alarm/export", decorate(exportAlarmFileHandler));   //告警设置文件导出 csv

    //---------------------------采集模块校准----------------------------------------
    server.onPost("/api/v3/bat/cali", decorate(caliHandler));//校准 - 电流/电压/温度/内阻/恢复默认
    server.onPost("/api/v3/bat/cali_stop", decorate(caliStopHandler));//停止校准

    //----------------实时数据------------------------------------
    server.onGet("/api/v3/bat/data/env/status", decorate(getEnvStatusHandler));
    server.onGet("/api/v3/bat/data/group/summary", decorate(getBatGroupSumryHandler));
    server.onGet("/api/v3/bat/data/group/detail", decorate(getBatGroupDetailHandler));
    server.onGet("/api/v3/bat/data/group_num", decorate(getBatGroupNumberHandler));
    server.onGet("/api/v3/bat/data/test_status", decorate(getBatTestStatusHandler));

    //---------------历史数据---------------------------------------
    server.onGet("/api/v3/bat/history_data/all_bat", decorate(getAllBatListHandler));
    server.onGet("/api/v3/bat/history_data", decorate(getHistoryDataHandler));
    server.onGet("/api/v3/bat/history_data/export", decorate(exportHistoryDataHandler));


    //----------------告警------------------------------------
    server.onGet("/api/v3/bat/alarm/list/latest", decorate(getLatestAlarmListHandler));
    server.onGet("/api/v3/bat/alarm/list/history", decorate(getHistoryAlarmListHandler));
    server.onGet("/api/v3/bat/alarm/history_export", decorate(exportHistoryAlarmDataHandler));

    //----------------采集模块分组------------------------------------
    server.onGet("/api/v3/bat/port/list", decorate(getBatPortListHandler));
    server.onPost("/api/v3/bat/port/autoaddress", decorate(autoBatAddrHandler));
    server.onGet("/api/v3/bat/group/list", decorate(getBatModGroupListHandler));
    server.onPost("/api/v3/bat/group/add", decorate(addBatGroupHandler));
    server.onPost("/api/v3/bat/group/param_import", decorate(importParamHandler));
    server.onGet("/api/v3/bat/group/param_export", decorate(exportParamHandler));
    server.onGet("/api/v3/bat/group/one", decorate(getBatGroupOneHandler));
    server.onGet("/api/v3/bat/port/i_count", decorate(getICountByPortHandler));
    server.onGet("/api/v3/bat/port/v_count", decorate(getVCountByPortHandler));
    server.onGet("/api/v3/bat/group/number_list", decorate(getBatGroupIndexListHandler));
    server.onDelete("/api/v3/bat/group/delete", decorate(delBatGroupHandler));
    server.onGet("/api/v3/bat/group/r_num_list", decorate(getBatRIndexListHandler));


    //----------------采集参数配置------------------------------------
    server.onGet("/api/v3/bat/param/collect/r_list", decorate(getBatCollectRListHandler));
    server.onPost("/api/v3/bat/param/collect/r_test", decorate(batCollectRTestHandler));
    server.onPost("/api/v3/bat/param/collect/r_update", decorate(batCollectRUpdateHandler));
    server.onPost("/api/v3/bat/param/collect/high_update", decorate(batParamHighUpdateHandler));
    server.onGet("/api/v3/bat/param/collect/high_list", decorate(getBatParamHighListHandler));

    //----------------模块采集测试------------------------------------
    server.onGet("/api/v3/bat/test/relay", decorate(getRelayHandler));//继电器常开触点状态获取
    server.onPost("/api/v3/bat/test/relay", decorate(setRelayHandler));//继电器常开触点状态设置
    server.onGet("/api/v3/xbat/test/mod_index", decorate(getModIndexByPGHandler));//根据端口、组号、模块类型获取模块地址列表
    server.onPost("/api/v3/xbat/test", decorate(modTestHandler));//采集模块测试
    server.onPost("/api/v3/xbat/test/clear_alarm", decorate(clearPortAlarmHandler));//清除传感器告警状态
    server.onPost("/api/v3/bat/test/setModIndex", decorate(setModIndexHandler));//设置模块编址及波特率

    //----------------模块升级------------------------------------
    server.onPost("/api/v3/upgrade/firmware", decorate(firmwareFileHandler));//接收升级文件
    server.onPost("/api/v3/upgrade/update", decorate(upgradeModeHandler));//模块升级
    server.onGet("/api/v3/upgrade/result", decorate(upgradeResultHandler));//获取升级结果
    server.onGet("/api/v3/upgrade/list", decorate(modeListHandler));//获取端口下模块模块列表
    server.onGet("/api/v3/upgrade/version", decorate(modeVersionHandler));//获取端口下模块版本号

    server.onPost("/api/v3/log", decorate(setLogLevelHandler));//set log level
    server.onGet("/api/v3/log", decorate(getLogLevelHandler));//get log level

    onDefault();
    return ret;
}

void redirectRequest(std::string &host, unsigned int port, HttpRequest &req, HttpResponse &resp){
    HTTPClientSession s(host, port);
    string uri = req.uri;
    if (req.args.size() > 0) {
        uri += "?";
        auto iter = req.args.begin();
        for (; iter != req.args.end(); iter++) {
            uri += iter->first + "=" + iter->second;
            if (++iter != req.args.end()) {
                uri += "&";
            }
            iter--;
        }
    }

    HTTPRequest request(req.method, uri);
    request.setContentLength((int) req.getBody().toString().length());
    s.sendRequest(request) << req.getBody().toString();

    HTTPResponse response;
    std::istream& rs = s.receiveResponse(response);
    std::ostringstream ostr;
    StreamCopier::copyStream(rs, ostr);
    resp.body = ostr.str();
}

void XBatServer::onDefault() {
    // onDefault 用于处理默认，由于serveFile可以多次调用，以便代理多个目录
    server.onDefault([this](const HttpConnPtr &con) {
        HttpRequest &req = con.getRequest();
        HttpResponse &resp = con.getResponse();
        resp.clear();
        try{
            string host = SplitString(con->str(), ":")[0];
            if (!whitelistCheck(host)) {
                con.sendFile("./www/plain.html");
                if (req.version == "HTTP/1.0") {
                    con->close();
                }
                return;
            }

            //处理重定向，不修改uri
            for (auto r : m_mapStreamRedirect) {
                if (StringStartWith(req.uri, r.first)) {
                    string host = "127.0.0.1";
                    unsigned int port = 80;
                    parseAddr(r.second, host, port);

                    resp.headers["Content-Type"] = "application/json";
                    resp.setStatus(200, "OK");

                    redirectRequest(host, port, req, resp);
                    con.sendResponse();
                    return;
                }
            }
            if (m_mapRedirect.find(req.uri) != m_mapRedirect.end()){
                resp.setStatus(302);
                resp.headers["Location"] = m_mapRedirect[req.uri];
                con.sendResponse();
                return;
            }

            // 此处根据 req.uri 进行路由
            if (req.method != "GET") {
                resp.setNotFound();
                con.sendResponse();
                return;
            }

            auto it = m_mapRouter.begin();
            for (; it != m_mapRouter.end(); it++){
                string::size_type idx = req.uri.find(it->first);
                if (idx != 0) {
                    continue;
                }

                //查询是否是文件请求
                string filename = req.uri.substr(it->first.length());
                string fpath = it->second + "/" + filename;
                if (filename == "") {
                    fpath = it->second;
                }
                if (!CanAccess(fpath)) {
                    continue;
                }
                // 在执行resp.clear()之后，此处可直接使用con.sendFile
                con.sendFile(fpath);
                resp.headers["Content-Type"] = "image/svg+xml";
                if (req.version == "HTTP/1.0") {
                    con->close();
                }
                return;
            }

            // 没找到匹配项的情况下返回404
            resp.setNotFound();
            con.sendResponse();
        } catch (const std::exception& e) {
            Errorf("%s", e.what());
            resp.setStatus(500, "Internal server error");
            con.sendResponse();
            if (con.getRequest().version == "HTTP/1.0") {
                con->close();
            }
        }
    });
}

