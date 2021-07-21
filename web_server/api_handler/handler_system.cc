#include <algorithm>
#include <iostream>
#include <sstream>
#include <thread>
#include <stdlib.h>
#include <handy/handy.h>
#include <assert.h>

#include "../component/auth_manager.h"
#include "../../version.h"
#include "handler.h"
#include "../../north_server/north_service.h"
#include "../../common/file/os_file.h"
#include "../../config/config/XbusConfig.h"
#include "../../common/file_util.h"

template<typename T>
bool parseParamInfo(CJsonObject &reqCont, const HttpConnPtr &con, const string &key, T &output) {
    if (!reqCont.Get(key, output)) {
        Errorf("%s param error", key.c_str());
        setResponse(con, HTTP_BAD_REQUEST, key + " null");
        CJsonObject respObj;
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return false;
    }
    return true;
}

void setResponse(const HttpConnPtr &con, HTTPStatus status, const string &errString) {
    switch (status) {
        case HTTP_OK: //200
            con.getResponse().setStatus(status, "ok");
            break;
        case HTTP_ACCEPTED:
            con.getResponse().setStatus(status, "accepted");
            break;
        case HTTP_BAD_REQUEST: //400
            con.getResponse().setStatus(status, (errString.size() == 0) ? "bad request" : errString);
            break;
        case HTTP_UNAUTHORIZED: //401
            con.getResponse().setStatus(status, (errString.size() == 0) ? "unauthorized" : errString);
            break;
        case HTTP_FORBIDDEN: //403
            con.getResponse().setStatus(status, (errString.size() == 0) ? "forbidden" : errString);
            break;
        case HTTP_NOT_FOUND: //404
            con.getResponse().setStatus(status, (errString.size() == 0) ? "not found" : errString);
            break;
        case HTTP_INTERNAL_SERVER_ERROR: //500
            con.getResponse().setStatus(status, (errString.size() == 0) ? "internal server error" : errString);
            break;
        case HTTP_NOT_IMPLEMENTED: //501
            con.getResponse().setStatus(status, (errString.size() == 0) ? "not implemented" : errString);
            break;
        case HTTP_SERVICE_UNAVAILABLE: //503
            con.getResponse().setStatus(status, (errString.size() == 0) ? "service unavailable" : errString);
            break;
        case HTTP_INSUFFICIENT_STORAGE: //507
            con.getResponse().setStatus(status, (errString.size() == 0) ? "insufficient storage" : errString);
            break;
        default:
            con.getResponse().setStatus(HTTP_INTERNAL_SERVER_ERROR, (errString.size() == 0) ? "server error" : errString);
            break;
    }
    return;
}

//南向通讯参数获取
void getXbusInfoHandler(const HttpConnPtr &con) {
    CJsonObject respObj;

    //读取配置信息
    CJsonObject dataObj;
    XbusConfig *xbus = XbusConfig::Inst();
    dataObj.Set(Label::VERSION, xbus->GetVersion(0));
    if (xbus->GetVersion(0) > 3) {
        dataObj.AddEmptySubArray("port_list");
        for (int i = 0; i < XBUS_MAX_COM_NUM; i++) {
            CJsonObject obj;
            if (xbus->GetType(i) == 0) {
                obj.Set("port", xbus->GetName(i) + "波特率(bps) ");
                obj.Set("param", xbus->GetBaudrate(i));
            } else {
                obj.Set("port", xbus->GetIp(i) + ":" + to_string(xbus->GetPort(i)));
                obj.Set("param", "");
            }
            dataObj["port_list"].Add(obj);
        }
    } else {
        for (int i = 0; i < XBUS_MAX_COM_NUM; i++) {
            string key = Label::S_XBUS + to_string(i + 1);
            dataObj.Set(key, xbus->GetBaudrate(i));
        }
    }

    string statusStr = "";
    //先检查
    for (int port = 0; port < XBUS_MAX_COM_NUM; port++) {
        XBusPort *pXBusPort = XBusPort::Inst(port);
        E_PORT_STATUS port_status = pXBusPort->GetPortStatus();
        if (port_status != PORT_FREE) {
            if (statusStr != "") {
                statusStr += ",";
            }
            statusStr += to_string(port + 1);
        }
    }
    dataObj.Set(Label::STATUS, statusStr);
    respObj.SetSucceedWithData(Label::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());
    return;
}

//南向通讯参数配置
void setXbusInfoHandler(const HttpConnPtr &con) {
    string content = con.getRequest().getBody().toString();
    CJsonObject respObj;
    CJsonObject reqCont(content);

    //解析请求数据中的每个字段
    T_XbusInfo xbusInfo;
    if (!parseParamInfo<string>(reqCont, con, Label::VERSION, xbusInfo.model)) {
        return;
    }
    for (int i = 0; i < XBUS_MAX_COM_NUM; i++) {
        string key = Label::S_XBUS + to_string(i + 1);
        if (!parseParamInfo<int>(reqCont, con, key, xbusInfo.xbusBaudrate[i])) {
            return;
        }
    }

    //先检查
    for (int port = 0; port < XBUS_MAX_COM_NUM; port++) {
        XBusPort *pXBusPort = XBusPort::Inst(port);
        E_PORT_STATUS port_status = pXBusPort->GetPortStatus();
        if (pXBusPort->GetPortBaudrate() == xbusInfo.xbusBaudrate[port]) {
            continue;
        } else {
            if (port_status != PORT_FREE) {
                respObj.SetFail(ERROR_UNKNOWN, "端口忙，无法设置波特率");
                con.getResponse().body = Slice(respObj.ToString());
                return;
            }
        }
    }

    //再设置
    list <string> errList;
    XbusConfig *xbus = XbusConfig::Inst();
    for (int port = 0; port < XBUS_MAX_COM_NUM; port++) {
        xbus->SetBaudrate(port, xbusInfo.xbusBaudrate[port]);
        xbus->SetVersion(port, atoi(xbusInfo.model.c_str()));
    }
    xbus->SaveFile();

    BatManager *pBatMng = BatManager::Inst();
    pBatMng->SetStatus(BAT_BAUDRATE_SET);
    //暂停所有组采集线程
    for (int group = 0; group < XBUS_MAX_GROUP_NUM; group++) {
        XBatGroup *pGroup = pBatMng->GetGroup(group);
        if (pGroup != nullptr) {
            pGroup->MeasureThreadPause();
        }
    }

    //V2.2版本之前的模块没有波特率修改功能，只使用默认1200波特率
    int addr = atoi(xbusInfo.model.c_str()) < 2 ? -1 : 0;
    for (int port = 0; port < XBUS_MAX_COM_NUM; port++) {
        XBusPort *pXBusPort = XBusPort::Inst(port);
        pXBusPort->SetModeVersion(atoi(xbusInfo.model.c_str()));
        if (!pXBusPort->SetPortBaudrate(xbusInfo.xbusBaudrate[port], errList, addr)) {
            pBatMng->SetStatus(BAT_IDLE);
            string msg = "端口：" + to_string(port + 1) + "忙，无法设置波特率";
            respObj.SetFail(ERROR_UNKNOWN, msg.c_str());
            con.getResponse().body = Slice(respObj.ToString());
            //开始所有组采集线程
            for (int group = 0; group < XBUS_MAX_GROUP_NUM; group++) {
                XBatGroup *pGroup = pBatMng->GetGroup(group);
                if (pGroup != nullptr) {
                    pGroup->MeasureThreadRestart();
                }
            }
            return;
        }
    }
    //开始所有组采集线程
    for (int group = 0; group < XBUS_MAX_GROUP_NUM; group++) {
        XBatGroup *pGroup = pBatMng->GetGroup(group);
        if (pGroup != nullptr) {
            pGroup->MeasureThreadRestart();
        }
    }
    pBatMng->SetStatus(BAT_IDLE);

    if (errList.size() > 0) {
        string errMsg = "部分模块波特率修改失败:";
        for (string &str : errList) {
            errMsg += str + " ";
        }
        respObj.SetFail(ERROR_UNKNOWN, errMsg.c_str());
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }
    respObj.SetSucceed();
    con.getResponse().body = Slice(respObj.ToString());
    return;
}

//北向通讯参数获取
void getNorthInterHandler(const HttpConnPtr &con) {
    CJsonObject respObj;

    //读取配置信息
    T_NorthInterface northInterface;
    T_Snmp tSnmp;
    T_ModbusRtu tModbusRtu;
    T_ModbusTcp tModbusTcp;

    BatManager *pBatMng = BatManager::Inst();
    pBatMng->GetNorthInterface(northInterface);
    pBatMng->GetSnmpConfig(tSnmp);
    pBatMng->GetModbusRtuConfig(tModbusRtu);
    pBatMng->GetModbusTcpConfig(tModbusTcp);

    CJsonObject dataObj;
    if (northInterface.iCommunicateType == NORTH_COMMUNICATE_TCP) {
        dataObj.Add(Label::N_TYPE, 0);
        if (northInterface.iProtocol == NORTH_PROTOCOL_SNMP) {
            dataObj.Add(Label::PROTOCOL, "SNMP");
            dataObj.Add(Label::PORT, tSnmp.iPort);
            if (tSnmp.iVersion == SNMP_VER_2C) {
                dataObj.Add(Label::N_SNMP_VER, "SNMPv2c");
            }
            dataObj.Add(Label::N_SNMP_READ, tSnmp.sCommunityRead);
            dataObj.Add(Label::N_SNMP_WRITE, tSnmp.sCommunityWrite);
        } else if (northInterface.iProtocol == NORTH_PROTOCOL_MODBUS_TCP) {
            dataObj.Add(Label::PROTOCOL, "Modbus-TCP");
            dataObj.Add(Label::PORT, tModbusTcp.iPort);
        } else {
            respObj.SetFail();
            con.getResponse().body = Slice(respObj.ToString());
            return;
        }
    } else if (northInterface.iCommunicateType == NORTH_COMMUNICATE_RTU) {
        dataObj.Add(Label::N_TYPE, 1);
        dataObj.Add(Label::PROTOCOL, "Modbus-RTU");
        dataObj.Add(Label::N_SLAVEADDR, tModbusRtu.iSlaveAddr);
        dataObj.Add(Label::N_BAUD_RATE, tModbusRtu.iBaudRate);
        dataObj.Add(Label::N_DATA_FORMAT, "8、N、1");
    } else {
        respObj.SetFail();
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    respObj.SetSucceedWithData(Label::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());
    return;
}

//北向通讯参数配置
void setNorthInterHandler(const HttpConnPtr &con) {
    string content = con.getRequest().getBody().toString();
    CJsonObject reqCont(content);
    BatManager *pBatMng = BatManager::Inst();

    //解析请求数据中的每个字段
    T_NorthInterface tNorthInterface;
    int type;
    string protocol, version;
    if (!parseParamInfo<int>(reqCont, con, Label::N_TYPE, type)) {
        return;
    }
    if (!parseParamInfo<string>(reqCont, con, "protocol", protocol)) {
        return;
    }
    tNorthInterface.iCommunicateType = (E_NORTH_COMMUNICATE) type;

    if (tNorthInterface.iCommunicateType == NORTH_COMMUNICATE_TCP) {
        int port;
        if (!parseParamInfo<int>(reqCont, con, Label::PORT, port)) {
            return;
        }
        if (protocol == "SNMP") {
            T_Snmp tSnmp;
            pBatMng->GetSnmpConfig(tSnmp);
            tSnmp.iPort = port;
            tSnmp.iVersion = SNMP_VER_2C;
            if (!parseParamInfo<string>(reqCont, con, Label::N_SNMP_READ, tSnmp.sCommunityRead)) {
                return;
            }
            if (!parseParamInfo<string>(reqCont, con, Label::N_SNMP_WRITE, tSnmp.sCommunityWrite)) {
                return;
            }
            pBatMng->SetSnmpConfig(tSnmp);
            tNorthInterface.iProtocol = NORTH_PROTOCOL_SNMP;
        } else if (protocol == "Modbus-TCP") {
            //检查端口，确认与端口透传的不冲突
            string param = "transfer=TcpTransfer;ip=127.0.0.1;port=";
            param += to_string(port) + ";timeout=500";
            ITransfer* iTransfer = CreateTransfer(param.c_str());
            if (iTransfer != nullptr) {
                int err = iTransfer->Connect();
                if (err == 0) {
                    iTransfer->Close();
                    Destory(iTransfer);
                    iTransfer = nullptr;
                    string msg = "Port " + to_string(port) + " is already used. set error.";
                    CJsonObject respObj;
                    respObj.SetFail(ERROR_UNKNOWN, msg.c_str());
                    con.getResponse().body = Slice(respObj.ToString());
                    return;
                }
            }
            Destory(iTransfer);
            iTransfer = nullptr;

            XbusConfig *xbus = XbusConfig::Inst();
            for (int i = 0; i < XBUS_MAX_COM_NUM; i++) {
                if (xbus->GetType(i) > 0 && xbus->GetPort(i) == port) {
                    string msg = "Port " + to_string(port) + " == xbus" + to_string(i) + ". set error.";
                    CJsonObject respObj;
                    respObj.SetFail(ERROR_UNKNOWN, msg.c_str());
                    con.getResponse().body = Slice(respObj.ToString());
                    return;
                }
            }

            T_ModbusTcp tModbusTcp;
            pBatMng->GetModbusTcpConfig(tModbusTcp);
            tModbusTcp.iPort = port;
            pBatMng->SetModbusTcpConfig(tModbusTcp);
            tNorthInterface.iProtocol = NORTH_PROTOCOL_MODBUS_TCP;
        }
        tNorthInterface.iCommunicateType = NORTH_COMMUNICATE_TCP;
    } else {
        tNorthInterface.iProtocol = NORTH_PROTOCOL_MODBUS_RTU;
        tNorthInterface.iCommunicateType = NORTH_COMMUNICATE_RTU;

        T_ModbusRtu tModbusRtu;
        pBatMng->GetModbusRtuConfig(tModbusRtu);
        if (!parseParamInfo<int>(reqCont, con, Label::N_SLAVEADDR, tModbusRtu.iSlaveAddr)) {
            return;
        }
        if (!parseParamInfo<int>(reqCont, con, Label::N_BAUD_RATE, tModbusRtu.iBaudRate)) {
            return;
        }
        pBatMng->SetModbusRtuConfig(tModbusRtu);
    }

    //配置信息
    CJsonObject respObj;
    if (!pBatMng->SetNorthInterface(tNorthInterface)) {
        respObj.SetFail();
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }
    NorthService *pNorthService = NorthService::Inst();
    pNorthService->Start();

    respObj.SetSucceed();
    con.getResponse().body = Slice(respObj.ToString());
    return;
}

//重启
void sysRebootHandler(const HttpConnPtr &con) {
    CJsonObject respObj;

    respObj.SetSucceed();
    con.getResponse().body = Slice(respObj.ToString());

    BatManager *pBatMag = BatManager::Inst();
    while (true) {

        E_BAT_STATUS batStatus = pBatMag->GetStatus();
        if (batStatus == BAT_IDLE) {
            break;
        }
        msleep(100);
    }

    //等待超时再重启
    auto rebootHandler = [&]() {
        msleep(2000); // 等待2000ms，足够回复resp给网页的时间
        Errorf("start reboot");
//        ExecCmdWithoutResult("reboot");
        assert(false);
    };
    std::thread rebootThread(rebootHandler);
    rebootThread.join();
}

//系统设置-恢复出厂设置
void sysRestoreHandler(const HttpConnPtr &con) {
    HttpResponse &resp = con.getResponse();
    CJsonObject respObj;

    BatManager *pBatMng = BatManager::Inst();
    pBatMng->Restore();
    AuthManager *auth = AuthManager::Instance();
    auth->ResetPassword();

    respObj.SetSucceed();
    resp.body = Slice(respObj.ToString());

    //等待超时再重启
    auto rebootHandler = [&]() {
        msleep(2000); // 等待2000ms，足够回复resp给网页的时间
        Errorf("start upgrade");
//        ExecCmdWithoutResult("reboot");
        assert(false);
    };
    std::thread rebootThread(rebootHandler);
    rebootThread.detach();
}

//系统文件上传
void sysFileUploadHandler(const HttpConnPtr &con) {
    HttpRequest &req = con.getRequest();
    HttpResponse &resp = con.getResponse();
    try {
        if (req.method == "POST") { // 处理文件上传
            auto contentType = req.getHeader("content-type");
            string::size_type idx = contentType.find("boundary=");
            string boundary = contentType.substr((int) idx + strlen("boundary="));
            MultiPartParser multiPartParser(boundary);
            multiPartParser.Bind(req.getBody().toString());
            string filename = "/xbrother_xbat/app/upgrade.tgz";
            for (int i = 0; i < multiPartParser.PartCount(); i++) {
                PartParser *parser = multiPartParser.GetPart(i);
                if (parser->GetPartType() == Part_Index) {
                    if (atoi(parser->Content().c_str()) == 0) FileTool::RemoveFile(filename.c_str());
                }
                if (parser->GetPartType() == Part_File) {
                    OSFile file;
                    if (!CanAccess(filename)) {
                        file.OpenNew(filename.c_str());
                    } else {
                        file.OpenAdd( filename.c_str());
                    }
                    file.Write(parser->Content().c_str(), parser->ContentSize());
                    file.Sync();
                    file.Close();
                }
            }
        }
    } catch (...) {
        CJsonObject respObj;
        respObj.SetFail();
        resp.body = Slice(respObj.ToString());
        return;
    }

    CJsonObject respObj;
    respObj.SetSucceed();
    resp.body = Slice(respObj.ToString());
}

//系统升级
void sysUpgradeHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    HttpResponse &resp = con.getResponse();

    auto GetVersion = [&](string path, string& version) {
        if (access(path.c_str(), F_OK) != 0) {
            return;
        }
        ExecCmdWithoutResult("chmod 777 " + path);
        ExecCmdWithResultNoEndl(path + " -v", version);
    };

    //将升级包解压并将里面的升级脚本覆盖
    string filePath = "/xbrother_xbat/app/upgrade.tgz";
    string curDir = CurrentDir();
    string upgradeDir = curDir + "upgrade/";
    system(string("rm -rf " + upgradeDir).c_str());
    system(string("mkdir -p " + upgradeDir).c_str());
    system(string("tar -xf " + filePath + " -C " + upgradeDir).c_str());
    system(("rm -rf " + filePath).c_str());

    //获取旧版本号
    string versionOld = "";
    GetVersion(curDir + "xbat", versionOld);

    //运行一次获取版本号，然后将文件夹改为版本名称
    string versionNew = "";
    GetVersion(upgradeDir + "xbat", versionNew);

    if (versionNew == "" || versionOld == "" || access(string(upgradeDir + "www").c_str(), F_OK) != 0
    || versionNew == versionOld) {
        //获取不到版本号，或没有www文件夹，升级失败并删除相关文件
        system(string("rm -rf " + upgradeDir).c_str());
        CJsonObject respObj;
        respObj.SetFail();
        resp.body = Slice(respObj.ToString());
        return;
    }

    if (access(string(upgradeDir + "config").c_str(), F_OK) == 0) {
        system(string("cp -rf " + upgradeDir + "/config/* " + curDir + "config/").c_str());
    }

    system(string("mv " + upgradeDir + " " + curDir + versionNew).c_str());
    system(string("ln -f " + curDir + versionNew + "/xbat " + curDir + "xbat").c_str());
    system(string("rm -rf " + curDir + "www").c_str());
    system(string("ln -sf " + curDir + versionNew + "/www " + curDir + "www").c_str());

    system(string("rm -rf " + curDir + versionOld).c_str());

    respObj.SetSucceed();
    resp.body = Slice(respObj.ToString());

    //等待超时再重启
    auto rebootHandler = [&]() {
        msleep(1500); // 等待1500ms，足够回复resp给网页的时间
        Errorf("start upgrade");
        string pid = "";
        ExecCmdWithResultNoEndl("ps -A | grep xbat | awk -F ' ' '{print $1}'", pid);
        if (pid.size()) {
            string cmd = "kill -9 " + pid;
            system(cmd.c_str());
        }
        assert(false);
    };
    std::thread rebootThread(rebootHandler);
    rebootThread.detach();
}

//取消系统升级
void sysCancelUpgrHandler(const HttpConnPtr &con) {
    HttpResponse &resp = con.getResponse();
    CJsonObject respObj;
    FileTool::RemoveFile("/xbrother_xbat/app/upgrade.tgz");
    respObj.SetSucceed();
    resp.body = Slice(respObj.ToString());

}

//获取系统信息
void getSysInfoHandler(const HttpConnPtr &con) {
    CJsonObject respObj, dataObj;

    dataObj.Set(Label::MODEL, "XBM-G3000");
    dataObj.Set(Label::FW_VERSION, "XBM_GATE_V3100");
    dataObj.Set(Label::SYS_VERSION, "XBM_G2100_APP_V1.4");
    dataObj.Set(Label::TIME, GetSystemTime());

    respObj.SetSucceedWithData(Label::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());
}

//设置时间
void setSysTimeHandler(const HttpConnPtr &con) {

}

//获取时间信息
void getSysTimeHandler(const HttpConnPtr &con) {
}

//设置时间信息
void systemTimeSyncHandler(const HttpConnPtr &con) {

}