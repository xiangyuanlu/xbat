#include <algorithm>
#include <iostream>
#include <thread>
#include <stdlib.h>

#include "handler.h"
#include "../component/soc_param.h"
#include "../../common/file/os_file.h"
#include "../../config/config/XbusConfig.h"

template <typename T>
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

//获取告警阀值
void getThresholdHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    CJsonObject dataObj;
    dataObj.AddEmptySubArray(Label::LIST);

    auto FloatToString = [&]( float value, int bit, string &strVal) {
        char tempC[10];
        memset(tempC, 0, 10);
        switch (bit) {
            case 1:
                sprintf(tempC, "%.1f", value);
                break;
            case 2:
                sprintf(tempC, "%.2f", value);
                break;
            case 3:
                sprintf(tempC, "%.3f", value);
                break;
        }
        strVal = tempC;
        while (true) {
            if (!StringEndWith(strVal, "0")) {
                strVal = StripRight(strVal, ".");
                break;
            }
            strVal = StripRight(strVal, "0");
        }
        return;
    };

    //读取组阀值
    BatManager *pBatMng = BatManager::Inst();
    for (int i = 0; i < XBUS_MAX_GROUP_NUM; i++) {
        XBatGroup *pGroup = pBatMng->GetGroup(i);
        if (pGroup == nullptr) {
            continue;
        }
        CJsonObject obj;
        T_Threshold threshold;
        obj.Set(Label::GROUP, i);

        if (pGroup->GetThreshold(threshold, true) == true) {
            string valStr = "";
            FloatToString(threshold.fVGroupMax, 3, valStr);
            obj.Set(Label::GROUP_V_MAX, valStr);//组电压上限

            FloatToString(threshold.fVGroupMin, 3, valStr);
            obj.Set(Label::GROUP_V_MIN, valStr);//组电压下限

            FloatToString(threshold.fVFcMax, 3, valStr);
            obj.Set(Label::FC_V_MAX, valStr);//浮充电压上限

            FloatToString(threshold.fVFcMin, 3, valStr);
            obj.Set(Label::FC_V_MIN, valStr);//浮充电压下限

            FloatToString(threshold.fVChargeMax, 3, valStr);
            obj.Set(Label::CHARGE_V_MAX, valStr);//充电电压上限

            FloatToString(threshold.fVDischargeMin, 3, valStr);
            obj.Set(Label::DISCHARGE_V_MIN, valStr);//放电电压下限

            FloatToString(threshold.fVEquilibriumMax, 3, valStr);
            obj.Set(Label::V_EQUILIBRIUM_MAX, valStr);//电压均衡度门限

            FloatToString(threshold.fTMax, 1, valStr);
            obj.Set(Label::T_MAX, valStr);//温度上限

            FloatToString(threshold.fTMin, 1, valStr);
            obj.Set(Label::T_MIN, valStr);//温度下限

            FloatToString(threshold.fIChargeMax, 1, valStr);
            obj.Set(Label::I_CHARGE_MAX, valStr);//充电电流上限

            FloatToString(threshold.fIDischargeMax, 1, valStr);
            obj.Set(Label::I_DISCHARGE_MAX, valStr);//放电电流上限

            FloatToString(threshold.fRChangeMax, 1, valStr);
            obj.Set(Label::R_CHANGE_MAX, valStr);//电阻变化率上限

            FloatToString(threshold.fREquilibriumMax, 2, valStr);
            obj.Set(Label::R_EQUILIBRIUM_MAX, valStr);//内阻均衡度上限
        } else {
            obj.AddNull(Label::GROUP_V_MAX);//组电压上限
            obj.AddNull(Label::GROUP_V_MIN);//组电压下限
            obj.AddNull(Label::FC_V_MAX);//浮充电压上限
            obj.AddNull(Label::FC_V_MIN);//浮充电压下限
            obj.AddNull(Label::CHARGE_V_MAX);//充电电压上限
            obj.AddNull(Label::DISCHARGE_V_MIN);//放电电压下限
            obj.AddNull(Label::V_EQUILIBRIUM_MAX);//电压均衡度门限
            obj.AddNull(Label::T_MAX);//温度上限
            obj.AddNull(Label::T_MIN);//温度下限
            obj.AddNull(Label::I_CHARGE_MAX);//充电电流上限
            obj.AddNull(Label::I_DISCHARGE_MAX);//放电电流上限
            obj.AddNull(Label::R_CHANGE_MAX);//电阻变化率上限
            obj.AddNull(Label::R_EQUILIBRIUM_MAX);//内阻均衡度上限
        }
        dataObj[Label::LIST].Add(obj);
    }

    //再获取环境温度阈值
    T_ThresholdEnv thresholdEnv;
    if (pBatMng->GetEnvThreshold(thresholdEnv) == true) {
        if (thresholdEnv.bTEnvMin) {
            dataObj.AddNull(Label::T_MIN);
        } else {
            string valStr = "";
            FloatToString(thresholdEnv.fTEnvMin, 1, valStr);
            dataObj.Set(Label::T_MIN, valStr);
        }

        if (thresholdEnv.bTEnvMax) {
            dataObj.AddNull(Label::T_MAX);
        } else {
            string valStr = "";
            FloatToString(thresholdEnv.fTEnvMax, 1, valStr);
            dataObj.Set(Label::T_MAX, valStr);
        }
        dataObj.Set(Label::RELAY_ALARM, thresholdEnv.iRelay);//继电器关联警告
    } else {
        dataObj.AddNull(Label::T_MIN);//环境温度下限
        dataObj.AddNull(Label::T_MAX);//环境温度上限
        dataObj.Set(Label::RELAY_ALARM, 0);//继电器关联警告
    }

    respObj.SetSucceedWithData(Label::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());
}

//修改告警阀值
void setThresholdHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    string content = con.getRequest().getBody().toString();
    CJsonObject obj(content);

    auto getFloatValue = [&](const string &key, float &output) {
        if (!obj.Get(key, output)) {
            Errorf("setThresholdHandler, not found %s", key.c_str());
            respObj.SetFail(ERROR_PARAM_ERROR, key + " null");
            con.getResponse().body = Slice(respObj.ToString());
            return false;
        }
        return true;
    };

    float tGroup;
    T_Threshold threshold;
    map<string, float *> tempMap;
    tempMap[Label::GROUP] = &tGroup;//阈值-组
    tempMap[Label::GROUP_V_MAX] = &(threshold.fVGroupMax);//组电压上限
    tempMap[Label::GROUP_V_MIN] = &(threshold.fVGroupMin);//组电压下限
    tempMap[Label::FC_V_MAX] = &(threshold.fVFcMax);//浮充电压上限
    tempMap[Label::FC_V_MIN] = &(threshold.fVFcMin);//浮充电压下限
    tempMap[Label::CHARGE_V_MAX] = &(threshold.fVChargeMax);//充电电压上限
    tempMap[Label::DISCHARGE_V_MIN] = &(threshold.fVDischargeMin);//放电电压下限
    tempMap[Label::V_EQUILIBRIUM_MAX] = &(threshold.fVEquilibriumMax);//电压均衡度门限
    tempMap[Label::T_MAX] = &(threshold.fTMax);//温度上限
    tempMap[Label::T_MIN] = &(threshold.fTMin);//温度下限
    tempMap[Label::I_CHARGE_MAX] = &(threshold.fIChargeMax);//充电电流上限
    tempMap[Label::I_DISCHARGE_MAX] = &(threshold.fIDischargeMax);//放电电流上限
    tempMap[Label::R_CHANGE_MAX] = &(threshold.fRChangeMax);//电阻变化率上限
    tempMap[Label::R_EQUILIBRIUM_MAX] = &(threshold.fREquilibriumMax);//内阻均衡度上限

    for (map<string, float *>::iterator iter = tempMap.begin(); iter != tempMap.end(); iter++) {
        if (getFloatValue(iter->first, *(iter->second)) != true) {
            return;
        }
    }

    //参数校验
    if (threshold.fVGroupMax < threshold.fVGroupMin || threshold.fVFcMax < threshold.fVFcMin || threshold.fTMax < threshold.fTMin) {
        respObj.SetFail(false, "Max < Min");
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    threshold.iGroupIndex = (int) tGroup;
    BatManager *pBatMng = BatManager::Inst();
    XBatGroup *pGroup = pBatMng->GetGroup(threshold.iGroupIndex);
    if (pGroup == nullptr) {
        respObj.SetFail();
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }
    if (pGroup->SetThreshold(threshold) == true) {
        respObj.SetSucceed();
    } else {
        respObj.SetFail();
    }

    con.getResponse().body = Slice(respObj.ToString());
}

//修改环境温度阀值
void setEnvThresholdHandler(const HttpConnPtr &con) {
    string content = con.getRequest().getBody().toString();
    CJsonObject obj(content);
    CJsonObject respObj;

    auto getFloatValue = [&](const string &key, float &output) {
        if (!obj.Get(key, output)) {
            Errorf("setEnvThresholdHandler, not found %s", key.c_str());
            setResponse(con, HTTP_BAD_REQUEST, key + " null");
            respObj.SetFail(ERROR_PARAM_ERROR);
            con.getResponse().body = Slice(respObj.ToString());
            return false;
        }
        return true;
    };

    T_ThresholdEnv thresholdEnv;
    thresholdEnv.bTEnvMax = false;
    thresholdEnv.bTEnvMin = false;
    if (!getFloatValue(Label::T_MAX, thresholdEnv.fTEnvMax)) {
        thresholdEnv.bTEnvMax = true;
    }
    if (!getFloatValue(Label::T_MIN, thresholdEnv.fTEnvMin)) {
        thresholdEnv.bTEnvMin = true;
    }
    if (!obj.Get(Label::RELAY_ALARM, thresholdEnv.iRelay)) {
        Errorf("setEnvThresholdHandler, not found relay_alarm");
        setResponse(con, HTTP_BAD_REQUEST, "relay_alarm null");
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    if (!thresholdEnv.bTEnvMax && !thresholdEnv.bTEnvMin && (thresholdEnv.fTEnvMax < thresholdEnv.fTEnvMin)) {
        Errorf("setEnvThresholdHandler, fTEnvMax < fTEnvMin");
        setResponse(con, HTTP_BAD_REQUEST, "fTEnvMax < fTEnvMin");
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    BatManager *pBatMng = BatManager::Inst();
    pBatMng->SetEnvThreshold(thresholdEnv);

    respObj.SetSucceed();
    con.getResponse().body = Slice(respObj.ToString());
}

//告警设置文件导入 csv
void importAlarmFileHandler(const HttpConnPtr &con) {
    HttpRequest &req = con.getRequest();
    HttpResponse &resp = con.getResponse();

    CJsonObject respObj;
    if (req.method != "POST") { // 处理文件上传
        Errorf("importAlarmFileHandler fail method != POST");
        respObj.SetFail(ERROR_PARAM_ERROR);
        resp.body = Slice(respObj.ToString());
        return;
    }
    auto contentType = req.getHeader("content-type");
    string::size_type idx = contentType.find("boundary=");
    string boundary = contentType.substr((int) idx + strlen("boundary="));

    //0--解析出协议描述文件
    MultiPartParser multiPartParser(boundary);
    multiPartParser.Bind(req.getBody().toString());

    for (int i = 0; i < multiPartParser.PartCount(); i++) {
        PartParser *parser = multiPartParser.GetPart(i);
        if (parser->FileName() == "") {
            continue;
        }
        string fpath = "/tmp/" + parser->FileName();
        file::writeContent(fpath, parser->Content());
        //读取导入的csv文件 保存到数据库
        if (!BatManager::Inst()->LoadThresholdCsv(fpath)) {
            ExecCmdWithoutResult("rm -rf " + fpath);
            Errorf("load file fail");
            respObj.SetFail();
            resp.body = Slice(respObj.ToString());
            return;
        }
        ExecCmdWithoutResult("rm -rf " + fpath);
    }

    respObj.SetSucceed();
    resp.body = Slice(respObj.ToString());
}

//告警设置文件导出 csv
void exportAlarmFileHandler(const HttpConnPtr &con) {
    HttpResponse &resp = con.getResponse();
    string strDateTime = GetSystemTime();
    string strTemp = StripString(StripString(strDateTime, "-"), ":");
    string strExpDate = StripString(strTemp, " ");

    resp.clear();
    resp.headers["Content-Type"] = "application/octet-stream";
    resp.headers["Content-Disposition"] = "attachment; filename=alarm_" + strExpDate + ".csv";
    resp.setStatus(200, "OK");

    string fpath = "/tmp/alarm_" + strExpDate + ".csv";
    if (BatManager::Inst()->SaveThresholdCsv(fpath) != true) {
        Errorf("load file fail");
    }

    con.sendFile("/tmp/alarm_" + strExpDate + ".csv");
    ExecCmdWithoutResult("rm -rf " + fpath);
}

//获取端口列表
void getBatPortListHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    CJsonObject dataObj;
    dataObj.AddEmptySubArray(Label::LIST);

    for (int i = 0; i < XBUS_MAX_COM_NUM; i++) {
        int R_cnt = 0, I_cnt = 0, V_cnt = 0;
        XBusPort *pXBusPort = XBusPort::Inst(i);
        E_PORT_ADDRESS_STATUS status = pXBusPort->GetAddressStatus();
        pXBusPort->GetRICnt(R_cnt, I_cnt, V_cnt);

        CJsonObject tmpObj;
        tmpObj.Set(Label::PORT, i);
        if (XbusConfig::Inst()->GetVersion(i)>3) {
            tmpObj.Set(Label::NAME, XbusConfig::Inst()->GetName(i));
        }
        tmpObj.Set(Label::I_COUNT, I_cnt);//电流模块数量
        tmpObj.Set(Label::R_COUNT, R_cnt);//内阻模块数量
        tmpObj.Set(Label::V_COUNT, V_cnt);//组电压模块数量
        tmpObj.Set(Label::STATUS, (int) status);//编址  （3-已编址 2-编址失败 1-正在编址 0 - 未编址）

        dataObj[Label::LIST].Add(tmpObj);
    }

    respObj.SetSucceedWithData(Label::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());
}

//端口 - 自动编址
void autoBatAddrHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    string content = con.getRequest().getBody().toString();

    CJsonObject reqParser(content);
    int port = -1;
    reqParser.Get("port", port);
    if (port < 0 || port >= XBUS_MAX_COM_NUM) {
        Errorf("autoBatAddrHandler port invalid");
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }
    //获取整体编址状态，如果处于编址中返回错误
    BatManager *pBatManager = BatManager::Inst();
    E_BAT_STATUS bat_status = pBatManager->GetStatus();
    if (BAT_AUTO_ADDRESS == bat_status) {
        respObj.SetFail(ERROR_UNKNOWN, "编址中，无法再进行编址");
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }
    if (BAT_R_TEST == bat_status) {
        respObj.SetFail(ERROR_UNKNOWN, "内阻测试中，无法进行编址");
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    if (BAT_BAUDRATE_SET == bat_status) {
        respObj.SetFail(ERROR_UNKNOWN, "波特率设置中，无法进行编址");
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    XBusPort *pXBusPort = XBusPort::Inst(port);
    int R_cnt = 0, I_cnt = 0, V_cnt = 0;

    E_PORT_STATUS port_status = pXBusPort->GetPortStatus();
    if (PORT_BUSY == port_status) {
        respObj.SetFail(ERROR_UNKNOWN, "端口忙，无法进行编址");
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    E_PORT_ADDRESS_STATUS addr_status = pXBusPort->GetAddressStatus();
    if (addr_status != PORT_ADDRESSING) {
        //自动编址之前  删除包含端口的组
        BatManager::Inst()->DeleteGroupByPort(port);
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
        pXBusPort->AutoAddressing();
    }
    pXBusPort->GetRICnt(R_cnt, I_cnt, V_cnt);

    CJsonObject dataObj;
    dataObj.Set(Label::PORT, port);
    dataObj.Set(Label::ADDRESS_STATUS, pXBusPort->GetAddressStatus());
    dataObj.Set(Label::I_COUNT, I_cnt);
    dataObj.Set(Label::R_COUNT, R_cnt);
    dataObj.Set(Label::V_COUNT, V_cnt);

    respObj.SetSucceedWithData(Label::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());
}

//电池组 - 获取列表
void getBatModGroupListHandler(const HttpConnPtr &con) {
    CJsonObject respObj;

    CJsonObject dataObj;
    dataObj.AddEmptySubArray(Label::LIST);

    BatManager *pBatMng = BatManager::Inst();
    std::vector <T_GroupInfo> vctGroupInfo;
    for (int i = 0; i < XBUS_MAX_GROUP_NUM; i++) {
        XBatGroup *pGroup = pBatMng->GetGroup(i);
        if (pGroup != nullptr) {
            T_GroupInfo groupInfo;
            pGroup->GetGroupInfo(groupInfo);
            vctGroupInfo.push_back(groupInfo);
        }
    }

    for (int i = 0; i < vctGroupInfo.size(); i++) {
        T_GroupInfo &groupInfo = vctGroupInfo[i];

        CJsonObject tmpObj;
        tmpObj.Set(Label::GROUP, groupInfo.iGroupIndex);//组号
        //端口组合类型
        string typeStr = "";
        for (int j = 0; j < XBUS_MAX_COM_NUM; j++) {
            int a = 1;
            int n = groupInfo.iCombineType;
            a <<= j;
            n &= a;
            if (n == a) {
                if (typeStr.size()) {
                    typeStr += "+";
                }
                if (XbusConfig::Inst()->GetVersion(i)>3) {
                    typeStr += XbusConfig::Inst()->GetName(i);
                } else {
                    typeStr += "XBUS" + to_string(j + 1);
                }
            }
        }

        tmpObj.Set(Label::PORT_COMBINE_TYPE, typeStr);

        tmpObj.Set(Label::R_COUNT, groupInfo.iRCnt);//内阻模块数
        tmpObj.Set(Label::I_COUNT, groupInfo.iICnt);//电流模块数
        tmpObj.Set(Label::BRAND, groupInfo.sBrand);//铭牌
        tmpObj.Set(Label::MODEL, groupInfo.sModel);//电池型号
        tmpObj.Set(Label::V_STD, groupInfo.fVStd);//标称电压
        tmpObj.Set(Label::V_STD_FC, groupInfo.fVStdFc);//浮充电压
        tmpObj.Set(Label::VOL_STD, groupInfo.fVolStd);//标称容量
        tmpObj.Set(Label::I_RANGE, groupInfo.fIRange);//电流量程
        tmpObj.Set(Label::R_BASE, groupInfo.fRBaseValue);//电阻基准

        //todo 
        if ((groupInfo.iI_Index & 0xf0) != 0) {
            CJsonObject tmpArrayIndex;
            CJsonObject tmpArrayPort;
            for (int i = 0; i < 4; i++) {
                int tmpIndex = (groupInfo.iI_Index >> (i * 4)) & 0x0F;
                if (tmpIndex != 0) {
                    int tmpPort = (groupInfo.iIPortIndex >> (i * 4)) & 0x0F;
                    tmpArrayPort.Add(tmpPort);
                    tmpArrayIndex.Add(tmpIndex);
                }
            }

            tmpObj.Set(Label::I_PORT_INDEX, tmpArrayPort);
            tmpObj.Set(Label::I_INDEX, tmpArrayIndex);

        } else {
            if (groupInfo.iI_Index & 0x0F) {
                tmpObj.Set(Label::I_PORT_INDEX, groupInfo.iIPortIndex & 0x0F);//组电流模块端口
                tmpObj.Set(Label::I_INDEX, groupInfo.iI_Index & 0x0F);//组电流模块index
            } else {
                tmpObj.AddNull(Label::I_PORT_INDEX);
                tmpObj.AddNull(Label::I_INDEX);
            }
        }

        int tmpVMap = groupInfo.iV_Index;
        if ((tmpVMap & 0xf0) != 0) {
            CJsonObject tmpArrayIndex;
            CJsonObject tmpArrayPort;
            for (int i = 0; i < 4; i++) {
                int tmpIndex = (tmpVMap >> (i * 4)) & 0x0F;
                if (tmpIndex != 0) {
                    int tmpPort = (tmpVMap >> (i * 4)) & 0x0F;
                    tmpArrayPort.Add(tmpPort);
                    tmpArrayIndex.Add(tmpIndex);
                }
            }

            tmpObj.Set("v_port_index", tmpArrayPort);
            tmpObj.Set("v_index", tmpArrayIndex);

        } else {
            if (tmpVMap & 0x0F) {
                tmpObj.Set("v_port_index", tmpVMap & 0x0F);
                tmpObj.Set("v_index", tmpVMap & 0x0F);
            }else {
                tmpObj.AddNull(Label::I_PORT_INDEX);
                tmpObj.AddNull(Label::I_INDEX);
            }
        }


        dataObj[Label::LIST].Add(tmpObj);
    }

    respObj.SetSucceedWithData(Label::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());
}

//电池组 - 新增/更改
void addBatGroupHandler(const HttpConnPtr &con) {
    //电流模块编号与组编号不一定成对应关系，在自动编址的过程中，电流模块与内阻模块统一编址，
    //内阻模块返回数据中起始地址是0x0001  电流模块返回数据中起始地址是0x8001 在编址的过程中，需做好电流模块编号与组编号的映射关系
    CJsonObject respObj;
    string content = con.getRequest().getBody().toString();

    CJsonObject reqParser(content);
    //1. 先解析组基本信息
    T_GroupInfo groupInfo;
    groupInfo.fIStd = ERROR_DATA_VALUE;
    reqParser.Get(Label::GROUP, groupInfo.iGroupIndex);
    reqParser.Get(Label::BRAND, groupInfo.sBrand);
    reqParser.Get(Label::MODEL, groupInfo.sModel);
    reqParser.Get(Label::V_STD, groupInfo.fVStd);
    reqParser.Get(Label::V_STD_FC, groupInfo.fVStdFc);
    reqParser.Get(Label::VOL_STD, groupInfo.fVolStd);
    reqParser.Get(Label::I_RANGE, groupInfo.fIRange);
    reqParser.Get("v_range", groupInfo.fVRange);
    reqParser.Get(Label::R_BASE, groupInfo.fRBaseValue);
    //解析 I_PORT_INDEX
    CJsonObject jsIPort;
    CJsonObject jsIIndex;

    int iIndexMap = 0;
    int iPortMap = 0;
    int iPort = 0;
    string sIndex = "";
    reqParser.Get(Label::I_PORT_INDEX, iPort);
    reqParser.Get(Label::I_INDEX, sIndex);
    if (sIndex.find(",") == string::npos) {
        iPortMap = iPort;
        iIndexMap = DecStringToInt(sIndex);
        if (iIndexMap != 0) {
            groupInfo.iICnt = 1;
        } else {
            groupInfo.iICnt = 0;
        }
    } else {
        vector<string> vct = SplitString(sIndex, ",");
        for (int i=0; i<vct.size(); i++) {
            if (i == 4) {
                break;
            }
            int tIndex = DecStringToInt(vct[i]);
            iPortMap |= ((iPort & 0x0F) << i * 4);
            iIndexMap |= ((tIndex & 0x0F) << i * 4);
        }
        groupInfo.iICnt = vct.size();
    }

    groupInfo.iIPortIndex = iPortMap;
    groupInfo.iI_Index = iIndexMap;

    iIndexMap = 0;
    iPortMap = 0;

    CJsonObject jsVPort;
    CJsonObject jsVIndex;
    if (reqParser.Get("v_port_index", jsVPort)) {
        if (jsVPort.IsArray()) {
            reqParser.Get("v_index", jsVIndex);
            for (int i = 0; i < 4; i++) {
                int tPort = 0;
                int tIndex = 0;
                bool ok = jsVPort.Get(i, tPort);
                if (ok) {
                    jsVIndex.Get(i, tIndex);
                    iPortMap |= ((tPort & 0x0F) << (i * 4));
                    iIndexMap |= ((tIndex & 0x0F) << (i * 4));
                }
            }
        } else {
            int tPort = 0;
            int tIndex = 0;
            if (reqParser.Get("v_port_index", tPort) && reqParser.Get("v_index", tIndex)) {
                iPortMap |= (tPort & 0x0F);
                iIndexMap |= (tIndex & 0x0F);
            }
        }
    }

    groupInfo.iVPortIndex = iPortMap;
    groupInfo.iV_Index = iIndexMap;

    reqParser.Get(Label::I_LOAD, groupInfo.fIStd);//预估负载电流

    int size = 0;
    int startIndex = 0;
    int portIndex = -1;
    int rCnt = 0;
    int portSize = reqParser["port_list"].GetArraySize();
    for (int i = 0; i < portSize; i++) {
        size = 0;
        startIndex = 0;
        portIndex = -1;
        CJsonObject &obj = reqParser["port_list"][i];
        obj.Get(Label::PORT, portIndex);
        if (portIndex >= 0 && portIndex < XBUS_MAX_COM_NUM) {
            obj.Get("start_addr", startIndex);
            obj.Get(Label::SIZE, size);
            rCnt += size;
            //获取内阻模块列表
            std::vector <T_RInfo> vctRinfo;
            XBusPort* pXbus = XBusPort::Inst(portIndex);
            if (pXbus != nullptr) {
                pXbus->GetRInfoList(vctRinfo);
            }

            if ((startIndex + size - 1) > vctRinfo.size()) {
                string eMsg = "内阻模块编号数量大于可用编号数量：";
                if (XbusConfig::Inst()->GetVersion(portIndex) > 3) {
                    eMsg += XbusConfig::Inst()->GetName(portIndex);
                } else {
                    eMsg += "XBUS" + to_string(portIndex + 1);
                }
                respObj.SetFail(ERROR_PARAM_ERROR, eMsg);
                con.getResponse().body = Slice(respObj.ToString());
                return;
            }
            for (T_RInfo &tRinfo : vctRinfo) {
                if (tRinfo.iRIndex >= startIndex && tRinfo.iRIndex < (startIndex + size) && tRinfo.bOccupied && tRinfo.iGroupIndex != groupInfo.iGroupIndex) {
                    string eMsg = "内阻模块起始编号已被占用：";
                    if (XbusConfig::Inst()->GetVersion(portIndex) > 3) {
                        eMsg += XbusConfig::Inst()->GetName(portIndex);
                    } else {
                        eMsg += "XBUS" + to_string(portIndex + 1);
                    }
                    respObj.SetFail(ERROR_PARAM_ERROR, eMsg);
                    con.getResponse().body = Slice(respObj.ToString());
                    return;
                }
            }
        } else {
            string eMsg = "端口非法：";
            if (XbusConfig::Inst()->GetVersion(portIndex) > 3) {
                eMsg += XbusConfig::Inst()->GetName(portIndex);
            } else {
                eMsg += "XBUS" + to_string(portIndex + 1);
            }
            respObj.SetFail(ERROR_PARAM_ERROR, eMsg);
            con.getResponse().body = Slice(respObj.ToString());
            return;
        }
    }

    if (groupInfo.iI_Index == 0 && groupInfo.iV_Index == 0 && rCnt == 0) {
        respObj.SetFail(ERROR_PARAM_ERROR, "模块不能为空");
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    if (rCnt > XBUS_MAX_BAT_INDEX) {
        respObj.SetFail(ERROR_PARAM_ERROR, "模块数量超过254，无法保存");
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    BatManager *pBatMng = BatManager::Inst();
    XBatGroup *pGroup = pBatMng->GetGroup(groupInfo.iGroupIndex);
    if (pGroup == nullptr) {
        if (!pBatMng->AddGroup(groupInfo.iGroupIndex)) {
            Errorf("AddGroup error!,iGroupIndex:%d", groupInfo.iGroupIndex);
            respObj.SetFail(ERROR_PARAM_ERROR);
            con.getResponse().body = Slice(respObj.ToString());
            return;
        }
        pGroup = pBatMng->GetGroup(groupInfo.iGroupIndex);
        //4--采集参数配置--内阻测试 要插入一条有默认值的记录
        T_GroupParam groupParam;
        groupParam.iGroupIndex = groupInfo.iGroupIndex;
        pGroup->SetRParam(groupParam, true);
    } else {
        pGroup->MeasureThreadPause();
    }

    for (int i = 0; i < XBUS_MAX_COM_NUM; i++) {
        size = 0;
        startIndex = 0;
        for (int j = 0; j < portSize; j++) {
            portIndex = -1;
            CJsonObject &obj = reqParser["port_list"][j];
            obj.Get(Label::PORT, portIndex);
            if (i == portIndex) {
                obj.Get("start_addr", startIndex);
                obj.Get(Label::SIZE, size);
                break;
            }
        }
        pGroup->SetRInfoList(i, startIndex, size);
        int tmpIindex = (groupInfo.iI_Index >> (i * 4)) & 0x0F;
        if (tmpIindex != 0) {
            int tmpPindex = (groupInfo.iIPortIndex >> (i * 4)) & 0x0F;
            XBusPort::Inst(tmpPindex)->SetIRange(tmpIindex, groupInfo.fIRange);
        }

        int tmpVindex = (groupInfo.iV_Index >> (i * 4)) & 0x0F;
        if (tmpVindex != 0) {
            int tmpPindex = (groupInfo.iVPortIndex >> (i * 4)) & 0x0F;
            XBusPort::Inst(tmpPindex)->SetVRange(tmpVindex, groupInfo.fVRange);
        }
    }

    string socFile = "";
    string fpath = SOC_FILE_PATH;
    fpath += "/Group_" + to_string(groupInfo.iGroupIndex) + ".xlsx";
    reqParser.Get(Label::SOC_FILE, socFile);
    if (socFile.length() > 0) {
        string tempPath = "/tmp/groupParam/" + socFile;
        //判断路径是否存在，不存在则创建.先将文件保存到临时路径
        if (!CanAccess(SOC_FILE_PATH)) {
            string cmdStr = "mkdir ";
            cmdStr += SOC_FILE_PATH;
            ExecCmdWithoutResult(cmdStr);
        }
        if (CanAccess(tempPath)) {
            ExecCmdWithoutResult("cp " + tempPath + " " + fpath);
            ExecCmdWithoutResult("rm -rf " + tempPath);
        }
    } else {
        groupInfo.fIStd = ERROR_DATA_VALUE;
        //删除组参数文件
        if (CanAccess(fpath)) {
            ExecCmdWithoutResult("rm -rf " + fpath);
        }
    }

    //2--再保存组基本信息
    int iIcnt;
    pGroup->GetRICnt(groupInfo.iRCnt, iIcnt);
    pGroup->SetGroupInfo(groupInfo);
    pGroup->MeasureThreadRestart();

    respObj.SetSucceed();
    con.getResponse().body = Slice(respObj.ToString());
}

//电池组 - 导入参数
void importParamHandler(const HttpConnPtr &con) {
    HttpRequest &req = con.getRequest();
    HttpResponse &resp = con.getResponse();
    CJsonObject respObj;

    //0--解析出参数和参数文件
    auto contentType = req.getHeader("content-type");
    string::size_type idx = contentType.find("boundary=");
    string boundary = contentType.substr((int) idx + strlen("boundary="));
    MultiPartParser multiPartParser(boundary);
    multiPartParser.Bind(req.getBody().toString());

    string file_name, file_content, s_vol_std, s_i_load;
    for (int i = 0; i < multiPartParser.PartCount(); i++) {
        PartParser *parser = multiPartParser.GetPart(i);
        if (parser->GetPartType() == Part_SOC_PARAM) {
            file_name = parser->FileName();
            file_content = parser->Content();
        } else if (parser->GetPartType() == Part_VOL_STD) {
            s_vol_std = parser->Content();
        } else if (parser->GetPartType() == Part_I_LOAD) {
            s_i_load = parser->Content();
        }
    }
    if (file_name.size() == 0 || file_content.size() == 0) {
        respObj.SetFail(ERROR_UNKNOWN, "解析错误");
        resp.body = Slice(respObj.ToString());
        return;
    }

    float vol_std = 0;
    float i_load = 0;
    vol_std = ToFloat(s_vol_std);
    i_load = ToFloat(s_i_load);
    if (vol_std == 0 || i_load == 0) {
        respObj.SetFail(ERROR_UNKNOWN, "没有标准容量或负载电流");
        resp.body = Slice(respObj.ToString());
        return;
    }

    if (file_name.size() > 64) {
        respObj.SetFail(ERROR_PARAM_ERROR, "文件名称过长");
        resp.body = Slice(respObj.ToString());
        return;
    }

    auto CheckFileName = [&] (const char* str) {
        while (*str) {
            if ((*str >= 'a' && *str <= 'z') || (*str >= 'A' && *str <= 'Z') ||
            (*str >= '0' && *str <= '9') || *str == '-' ||  *str == '_' ||  *str == '.') {
                str++;
            } else {
                return false;
            }
        }
        return true;
    };

    if (!CheckFileName(file_name.c_str())) {
        respObj.SetFail(ERROR_PARAM_ERROR, "文件名称有误，只能包含大小写字母、数字和字符：. - _");
        resp.body = Slice(respObj.ToString());
        return;
    }

    //判断路径是否存在，不存在则创建.先将文件保存到临时路径
    if (!CanAccess("/tmp/groupParam/")) {
        ExecCmdWithoutResult("mkdir /tmp/groupParam");
    }
    string fpath = "/tmp/groupParam/" + file_name;
    //将原有同名文件删除后再保存文件
    ExecCmdWithoutResult("rm -rf " + fpath);
    ExecCmdWithoutResult("find /tmp/groupParam/ -type f -cmin +5 -exec rm -f '{}\\;'");
    file::writeContent(fpath, file_content);

    //校验soc文件
    SocParamAnalysis soc(fpath);
    string eStr = "";
    if (!soc.GetParseResult(eStr)) {
        respObj.SetFail(ERROR_UNKNOWN, eStr);
        resp.body = Slice(respObj.ToString());
        return;
    }

    //获取环境温度
    float fT = 25;
    BatManager *pBatMng = BatManager::Inst();
    T_EnvStatus envStatus;
    pBatMng->GetEnvStatus(envStatus);
    if (envStatus.fT1 > ERROR_DATA_VALUE) {
        fT = envStatus.fT1;
    }

    //计算放电容量
    float fCe = soc.CountAllVol(vol_std, i_load, fT);
    if (fCe <= 0.000001) {
        respObj.SetFail(ERROR_UNKNOWN, "校验失败，无法计算出放电容量");
        resp.body = Slice(respObj.ToString());
        return;
    }

    if ((fabs(vol_std - fCe) / vol_std) > 0.3) {
        respObj.SetFail(ERROR_UNKNOWN, "校验失败，放电容量与标准容量相差超出30%");
        resp.body = Slice(respObj.ToString());
        return;
    }

    respObj.SetSucceed();
    resp.body = Slice(respObj.ToString());
}

//电池组 - 导出参数
//检查指定路径是否存在对应参数文件，有则返回，没有则copy模板并修改名称然后返回，之后删除对应文件
void exportParamHandler(const HttpConnPtr &con) {
    HttpResponse &resp = con.getResponse();

    //获取查询参数值 组号
    string groupStr = con.getRequest().getArg(Label::GROUP);
    int groupIndex = DecStringToInt(groupStr);
    string fileName = "Group_" + to_string(groupIndex) + ".xlsx";
    string fpath = SOC_FILE_PATH;
    fpath += "/" + fileName;

    resp.clear();
    resp.headers["Content-Type"] = "application/octet-stream";

    //判断文件是否存在
    if (!CanAccess(fpath)) {

        fileName = "Group.xlsx";
        resp.headers["Content-Disposition"] = "attachment; filename=" + fileName;
        //将模板文件返回
        string tempStr = SOC_FILE_PATH;
        tempStr += "/Group.xlsx";
        resp.setStatus(200, "OK");
        con.sendFile(tempStr);
        return;
    }

    resp.headers["Content-Disposition"] = "attachment; filename=" + fileName;

    resp.setStatus(200, "OK");
    con.sendFile(fpath);
}

//获取蓄电池组（单个）信息
void getBatGroupOneHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    int iGroup;
    string group = con.getRequest().getArg(Label::GROUP);
    if (group.size() == 0) {
    } else {
        iGroup = DecStringToInt(group);
    }

    BatManager *pBatMng = BatManager::Inst();
    XBatGroup *pGroup = pBatMng->GetGroup(iGroup);
    if (pGroup == nullptr) {
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    CJsonObject dataObj;
    T_GroupInfo groupInfo;
    int iCount = 0;
    int rCount = 0;
    pGroup->GetGroupInfo(groupInfo);
    dataObj.Set(Label::GROUP, groupInfo.iGroupIndex);//组号
    dataObj.Set(Label::PORT_COMBINE_TYPE, groupInfo.iCombineType);//端口组合类型(1-xbus1,2-xbus2,3-xbus3,4-xbus1/xbus2,5-xbus1/xbus3,6-xbus2/xbus3,7-xbus1/xbus2/xbus3)
    pGroup->GetRICnt(rCount, iCount);
    dataObj.Set(Label::R_COUNT, rCount);//内阻模块数
    dataObj.Set(Label::I_COUNT, iCount);//电流模块数
    dataObj.Set(Label::BRAND, groupInfo.sBrand);//铭牌
    dataObj.Set(Label::MODEL, groupInfo.sModel);//电池型号
    dataObj.Set(Label::V_STD, groupInfo.fVStd);//标称电压
    dataObj.Set(Label::V_STD_FC, groupInfo.fVStdFc);//浮充电压
    dataObj.Set(Label::VOL_STD, groupInfo.fVolStd);//标称容量
    dataObj.Set(Label::I_RANGE, groupInfo.fIRange);//电流量程
    dataObj.Set("v_range", groupInfo.fVRange);//电压量程
    dataObj.Set(Label::R_BASE, groupInfo.fRBaseValue);//电阻基准
    if (groupInfo.fIStd > 0) {
        dataObj.Set(Label::I_LOAD, groupInfo.fIStd);//预估负载电流
        string soc_file = "Group_" + to_string(groupInfo.iGroupIndex) + ".xlsx";
        dataObj.Set(Label::SOC_FILE, soc_file);
    }

    if ((groupInfo.iI_Index & 0xf0) != 0) {
        string strIndex = "";
        for (int i = 0; i < 4; i++) {
            int tmpIndex = (groupInfo.iI_Index >> (i * 4)) & 0x0F;
            int tmpPort = (groupInfo.iIPortIndex >> (i * 4)) & 0x0F;

            if (tmpIndex != 0) {
                dataObj.Set("i_port_index", tmpPort);
                if (strIndex != "") {
                    strIndex += ",";
                }
                strIndex += to_string(tmpIndex);
            }
        }
        dataObj.Set("i_index", strIndex);
    } else if (groupInfo.iI_Index & 0x0F == 0) {
        dataObj.AddNull("i_port_index");
        dataObj.AddNull("i_index");
    } else {
        dataObj.Set("i_port_index", groupInfo.iIPortIndex & 0x0F);
        if (groupInfo.iI_Index & 0x0F) {
            dataObj.Set("i_index", to_string(groupInfo.iI_Index & 0x0F));
        } else {
            dataObj.AddNull("i_index");
        }
    }


    if ((groupInfo.iV_Index & 0xf0) != 0) {
        CJsonObject jsListIndex;
        CJsonObject jsListPort;
        for (int i = 0; i < 4; i++) {
            int tmpIndex = (groupInfo.iV_Index >> (i * 4)) & 0x0F;
            int tmpPort = (groupInfo.iVPortIndex >> (i * 4)) & 0x0F;
            if (tmpIndex != 0) {
                jsListIndex.Add(tmpIndex);
                jsListPort.Add(tmpPort);
            }
        }
        dataObj.Set("v_port_index", jsListPort);
        dataObj.Set("v_index", jsListIndex);
    } else if (groupInfo.iV_Index & 0x0F == 0){
        dataObj.AddNull("v_port_index");
        dataObj.AddNull("v_index");
    } else {
        dataObj.Set("v_port_index", groupInfo.iVPortIndex & 0x0F);
        if (groupInfo.iV_Index & 0x0F) {
            dataObj.Set("v_index", groupInfo.iV_Index & 0x0F);
        } else {
            dataObj.AddNull("v_index");
        }

    }

    std::vector<int> vctPort;
    pGroup->GetPortList(vctPort);
    dataObj.AddEmptySubArray(Label::PORT_LIST);
    int startAddr, size;
    for (int &port : vctPort) {
        pGroup->GetRInfoStartAndSize(port, startAddr, size);
        if (size == 0) {
            continue;
        }
        CJsonObject tmpObj;
        tmpObj.Set(Label::PORT, port);//端口号
        tmpObj.Set("start_addr", startAddr);
        tmpObj.Set(Label::SIZE, size);
        dataObj[Label::PORT_LIST].Add(tmpObj);
    }

    respObj.SetSucceedWithData(Label::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());
}

//根据端口获取电流编号
void getICountByPortHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    int iPort = XBUS_MAX_COM_NUM;
    string port = con.getRequest().getArg(Label::PORT);
    if (port.size() > 0) {
        iPort = DecStringToInt(port);
    }

    if (iPort >= XBUS_MAX_COM_NUM) {
        respObj.SetFail();
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    int iGroup = XBUS_MAX_GROUP_NUM;
    string group = con.getRequest().getArg(Label::GROUP);
    if (group.size() > 0) {
        iGroup = DecStringToInt(group);
    }

    if (iGroup >= XBUS_MAX_GROUP_NUM) {
        respObj.SetFail();
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    std::vector <T_IInfo> vctIInfo;
    XBusPort::Inst(iPort)->GetIInfoList(vctIInfo);
    CJsonObject dataObj;
    dataObj.AddEmptySubArray(Label::LIST);

    for (T_IInfo &tIInfo:vctIInfo) {
        if (tIInfo.iGroupIndex < XBUS_MAX_GROUP_NUM && tIInfo.iGroupIndex != iGroup) {
            continue;
        }

        CJsonObject tmpObj;
        tmpObj.Set(Label::PORT, tIInfo.iPortIndex);//端口号
        tmpObj.Set(Label::I_INDEX, tIInfo.iIIndex);
        tmpObj.Set(Label::STATUS, tIInfo.iGroupIndex == iGroup ? 1 : 0);
        dataObj[Label::LIST].Add(tmpObj);
    }

    respObj.SetSucceedWithData(Label::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());
}

//根据端口获取电压编号
void getVCountByPortHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    int iPort = -1;
    string port = con.getRequest().getArg(Label::PORT);
    if (port.size() > 0) {
        iPort = DecStringToInt(port);
    }

    if (iPort >= XBUS_MAX_COM_NUM || iPort < 0) {
        respObj.SetFail();
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }
    std::vector <T_IInfo> vctIInfo;
    XBusPort::Inst(iPort)->GetVInfoList(vctIInfo);
    CJsonObject dataObj;
    dataObj.AddEmptySubArray(Label::LIST);
    for (T_IInfo &tIInfo:vctIInfo) {
        CJsonObject tmpObj;
        tmpObj.Set(Label::PORT, tIInfo.iPortIndex - 10);//端口号
        tmpObj.Set(Label::I_INDEX, tIInfo.iIIndex);
        dataObj[Label::LIST].Add(tmpObj);
    }


    respObj.SetSucceedWithData(Label::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());
}

//获取端口号下当前组号列表
void getBatGroupIndexListHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    int iPort;
    string port = con.getRequest().getArg(Label::PORT);
    if (port.size() == 0) {
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    } else {
        iPort = DecStringToInt(port);
    }

    CJsonObject dataObj;
    dataObj.AddEmptySubArray(Label::LIST);

    BatManager *pBatManager = BatManager::Inst();
    std::vector<int> vctGroup;
    for (int grpIdx = 0; grpIdx < XBUS_MAX_GROUP_NUM; grpIdx++) {
        XBatGroup *pGroup = pBatManager->GetGroup(grpIdx);
        if (pGroup != nullptr) {
            if (pGroup->ContainPort(iPort)) {
                vctGroup.push_back(grpIdx);
            }
        }
    }
    for (int grpIdx : vctGroup) {
        dataObj[Label::LIST].Add(grpIdx);
    }
    respObj.SetSucceedWithData(Label::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());
}

//查询内阻模块编号列表
void getBatRIndexListHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    int iPort;
    string port = con.getRequest().getArg(Label::PORT);
    if (port.size() == 0) {
        Errorf("port empty.");
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    } else {
        iPort = DecStringToInt(port);
    }

    CJsonObject dataObj;
    dataObj.AddEmptySubArray(Label::LIST);
    //获取内阻模块列表
    std::vector <T_RInfo> vctRinfo;
    XBusPort::Inst(iPort)->GetRInfoList(vctRinfo);

    for (T_RInfo &tRinfo : vctRinfo) {
        CJsonObject obj;
        obj.Set(Label::R_INDEX, tRinfo.iRIndex);
        obj.Set(Label::STATUS, tRinfo.bOccupied);
        dataObj[Label::LIST].Add(obj);
    }
    respObj.SetSucceedWithData(Label::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());
}

//电池组 - 删除
void delBatGroupHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    int igroup;
    string group = con.getRequest().getArg(Label::GROUP);
    if (group.size() == 0) {
        Errorf("group empty");
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    } else {
        igroup = DecStringToInt(group);
    }
    if (igroup >= XBUS_MAX_GROUP_NUM) {
        Errorf("group invalid");
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }
    BatManager *pBatMng = BatManager::Inst();

    //2--再删除组
    pBatMng->DeleteGroup(igroup);
    //删除组参数文件
    string fileName = "Group_" + to_string(igroup) + ".xlsx";
    string fpath = SOC_FILE_PATH;
    fpath += "/" + fileName;
    ExecCmdWithoutResult("rm -rf " + fpath);
    respObj.SetSucceed();
    con.getResponse().body = Slice(respObj.ToString());
}

//内阻参数 - 获取列表
void getBatCollectRListHandler(const HttpConnPtr &con) {
    CJsonObject respObj;

    CJsonObject dataObj;
    dataObj.AddEmptySubArray(Label::LIST);

    BatManager *pBatMng = BatManager::Inst();
    for (int iGrp = 0; iGrp < XBUS_MAX_GROUP_NUM; iGrp++) {
        XBatGroup *pGroup = pBatMng->GetGroup(iGrp);
        if (pGroup != nullptr) {
            T_GroupParam groupParam;
            groupParam.iGroupIndex = iGrp;
            pGroup->GetGroupParam(groupParam);

            CJsonObject obj;
            obj.Set("group", iGrp);
            obj.Set("plan_period", groupParam.iRMeasurePeriod);
            obj.Set("plan_time", groupParam.iRMeasureDayTime);
            obj.Set("pre_day", groupParam.iRMeasurPreDay);
            obj.Set("next_day", groupParam.iRMeasurNextDay);
            obj.Set("status", int(pGroup->GetStatus()));//默认状态是未测试
            dataObj[Label::LIST].Add(obj);
        }
    }

    respObj.SetSucceedWithData(Label::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());
}

//内阻参数 - 更改
void batCollectRUpdateHandler(const HttpConnPtr &con) {
    string content = con.getRequest().getBody().toString();
    CJsonObject reqContentParser(content);
    CJsonObject respObj;

    T_GroupParam groupParam;
    reqContentParser.Get(Label::GROUP, groupParam.iGroupIndex);
    //先从数据库中取出当前的数据
    BatManager *pBatMng = BatManager::Inst();
    XBatGroup *pGroup = pBatMng->GetGroup(groupParam.iGroupIndex);
    if (pGroup != nullptr) {
        pGroup->GetGroupParam(groupParam);
    } else {
        Errorf("igroupIndex param invalid");
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    //再更改电阻相关参数
    reqContentParser.Get(Label::PLAN_PERIOD, groupParam.iRMeasurePeriod);
    reqContentParser.Get(Label::PLAN_TIME, groupParam.iRMeasureDayTime);
    if (groupParam.iRMeasurePeriod == 0) {
        //如果 iRMeasurePeriod == 0 则代表不自动测试内阻
        groupParam.iRMeasurNextDay = 0;
        groupParam.iRMeasureDayTime = 0;
    }

    if (pGroup->SetRParam(groupParam) == true) {
        respObj.SetSucceed();
    } else {
        respObj.SetFail();
    }
    con.getResponse().body = Slice(respObj.ToString());
}

//高级参数 - 更改
void batParamHighUpdateHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    string content = con.getRequest().getBody().toString();
    CJsonObject reqContentParser(content);

    T_GroupParam groupParam;
    reqContentParser.Get(Label::GROUP, groupParam.iGroupIndex);
    //先从数据库中取出当前的数据
    BatManager *pBatMng = BatManager::Inst();
    XBatGroup *pGroup = pBatMng->GetGroup(groupParam.iGroupIndex);
    if (pGroup != nullptr) {
        pGroup->GetGroupParam(groupParam);
    } else {
        Errorf("iGroupIndex:%d,param invalid", groupParam.iGroupIndex);
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    reqContentParser.Get(Label::COND_FOR_CHARGE, groupParam.fIChargeCondition);
    reqContentParser.Get(Label::PERIOD_ON_CHARGE, groupParam.iPeriodOnCharge);
    reqContentParser.Get(Label::RETRY_COUNT, groupParam.iRetryCollectCnt);

    //判断参数合法性
    if (groupParam.iPeriodOnCharge <= 0 || groupParam.iRetryCollectCnt <= 0) {
        Errorf("input param invalid");
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }
    //更新数据库
    if (pGroup->SetOtherParam(groupParam) == true) {
        respObj.SetSucceed();
    } else {
        respObj.SetFail();
    }

    respObj.SetSucceed();
    con.getResponse().body = Slice(respObj.ToString());
}

//高级参数 - 获取列表
void getBatParamHighListHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    CJsonObject dataObj;
    dataObj.AddEmptySubArray(Label::LIST);

    //先从数据库中取出当前的数据
    BatManager *pBatMng = BatManager::Inst();
    std::vector <T_GroupParam> vctGroupParam;
    for (int igrp = 0; igrp < XBUS_MAX_GROUP_NUM; igrp++) {
        XBatGroup *pGroup = pBatMng->GetGroup(igrp);
        if (pGroup != nullptr) {
            T_GroupParam groupParam;
            groupParam.iGroupIndex = igrp;
            pGroup->GetGroupParam(groupParam);
            vctGroupParam.push_back(groupParam);
        }
    }

    for (T_GroupParam &groupParam : vctGroupParam) {
        CJsonObject tmpObj;
        tmpObj.Set(Label::GROUP, groupParam.iGroupIndex);//组号
        tmpObj.Set(Label::COND_FOR_CHARGE, groupParam.fIChargeCondition);//充放电判断条件
        tmpObj.Set(Label::PERIOD_ON_CHARGE, groupParam.iPeriodOnCharge);//充电下采集周期， 秒
        tmpObj.Set(Label::RETRY_COUNT, groupParam.iRetryCollectCnt);//采集重发次数

        dataObj[Label::LIST].Add(tmpObj);
    }

    respObj.SetSucceedWithData(Label::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());
}

//设置模块编址及波特率
void setModIndexHandler(const HttpConnPtr &con) {
    string content = con.getRequest().getBody().toString();
    CJsonObject reqCont(content);
    CJsonObject respObj;

    int iPort;
    if (!parseParamInfo<int>(reqCont, con, Label::PORT, iPort)) {
        Errorf("param not find port.");
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return ;
    }

    int iIndex;
    if (!parseParamInfo<int>(reqCont, con, Label::INDEX, iIndex)) {
        Errorf("param not find index.");
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return ;
    }

    int iType;
    if (!parseParamInfo<int>(reqCont, con, Label::N_TYPE, iType)) {
        Errorf("param not find type.");
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return ;
    }

    int iBaudrate = 0;
    parseParamInfo<int>(reqCont, con, Label::N_BAUD_RATE, iBaudrate);

    if (iIndex < 0 || (iType == 0 && iIndex > 0x200) || (iType != 0 && iIndex > 10)) {
        Errorf("index limit.");
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return ;
    }

    XBusPort *pXBusPort = XBusPort::Inst(iPort);
    if (pXBusPort == nullptr) {
        Errorf("port error: %d",iPort);
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    if (pXBusPort->SetModIndex(iType, iIndex, iBaudrate)) {
        respObj.SetSucceed();
    } else {
        respObj.SetFail();
    }

    con.getResponse().body = Slice(respObj.ToString());
}

//接收升级文件
void firmwareFileHandler(const HttpConnPtr &con) {
    HttpRequest &req = con.getRequest();
    HttpResponse &resp = con.getResponse();
    CJsonObject respObj;
#ifndef XBAT_X86
    if (req.method == "POST") { // 处理文件上传
        auto contentType = req.getHeader("content-type");
        string::size_type idx = contentType.find("boundary=");
        string boundary = contentType.substr((int) idx + strlen("boundary="));
        MultiPartParser multiPartParser(boundary);
        multiPartParser.Bind(req.getBody().toString());

        for (int i = 0; i < multiPartParser.PartCount(); i++) {
            PartParser *parser = multiPartParser.GetPart(i);
            if (parser->GetPartType() == Part_File) {
                string temp = parser->Content();
                int rc = FirmwareManager::GetInstance().Reload(temp);
                if (rc == 0) {
                    respObj.SetSucceed();
                    resp.body = Slice(respObj.ToString());
                    return;
                } else {
                    respObj.SetFail(rc, "upgrade file check fail.");
                    resp.body = Slice(respObj.ToString());
                    return;
                }
            }
        }
    }
#endif
    respObj.SetFail();
    resp.body = Slice(respObj.ToString());
}

//模块升级
void upgradeModeHandler(const HttpConnPtr &con) {
    string content = con.getRequest().getBody().toString();
    CJsonObject reqCont(content);
    CJsonObject respObj;

#ifndef XBAT_X86
    //判断当前模块协议版本是否支持升级
    int version = XbusConfig::Inst()->GetVersion(0);
    if (version < 2 || version > 3) {
        respObj.SetFail(ERROR_UNKNOWN, "当前南向协议版本不支持升级");
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    int iPort;
    int type;
    int addr;
    if (!parseParamInfo<int>(reqCont, con, Label::PORT, iPort) ||
        !parseParamInfo<int>(reqCont, con, Label::N_TYPE, type) ||
        !parseParamInfo<int>(reqCont, con, "addr", addr)) {
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    //获取整体编址状态，如果处于编址中返回错误
    BatManager *pBatMng = BatManager::Inst();
    E_BAT_STATUS bat_status = pBatMng->GetStatus();
    switch (bat_status) {
        case BAT_AUTO_ADDRESS:
            respObj.SetFail(ERROR_UNKNOWN, "编址中，无法进行升级");
            con.getResponse().body = Slice(respObj.ToString());
            return;
        case BAT_R_TEST:
            respObj.SetFail(ERROR_UNKNOWN, "内阻测试中，无法进行升级");
            con.getResponse().body = Slice(respObj.ToString());
            return;
        case BAT_BAUDRATE_SET:
            respObj.SetFail(ERROR_UNKNOWN, "波特率设置中，无法进行升级");
            con.getResponse().body = Slice(respObj.ToString());
            return;
        default:
            break;
    }

    XBusPort *pXBusPort = XBusPort::Inst(iPort);
    if (pXBusPort == nullptr) {
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    E_PORT_STATUS port_status = pXBusPort->GetPortStatus();
    if (PORT_BUSY == port_status) {
        respObj.SetFail(ERROR_UNKNOWN, "端口忙，无法进行升级");
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    //暂停所有组采集线程
    for (int group = 0; group < XBUS_MAX_GROUP_NUM; group++) {
        XBatGroup *pGroup = pBatMng->GetGroup(group);
        if (pGroup != nullptr) {
            pGroup->MeasureThreadPause();
        }
    }
    msleep(100);

    //TODO 将波特率改为9600
    list<string> errList;
    int curBaudrate = pXBusPort->GetPortBaudrate();
    pXBusPort->SetPortBaudrate(9600, errList, addr);
    msleep(500);

    int rc = FirmwareManager::GetInstance().Upgrade(iPort, type, addr);
    if (rc == 0) {
        respObj.SetSucceed();
        con.getResponse().body = Slice(respObj.ToString());
    } else {
        respObj.SetFail(rc, "Upgrade fail.");
        con.getResponse().body = Slice(respObj.ToString());
    }

    //TODO 将波特率改回原值
    pXBusPort->SetPortBaudrate(curBaudrate, errList, addr);

    //开始所有组采集线程
    for (int group = 0; group < XBUS_MAX_GROUP_NUM; group++) {
        XBatGroup *pGroup = pBatMng->GetGroup(group);
        if (pGroup != nullptr) {
            pGroup->MeasureThreadRestart();
        }
    }
#endif
}

//获取升级结果
void upgradeResultHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    int size = 0;
    int index = 0;
    int status = 0;
    string tempStr = con.getRequest().getArg(Label::SIZE);
    if (tempStr.size() > 0) {
        size = DecStringToInt(tempStr);
    }
    tempStr = con.getRequest().getArg(Label::INDEX);
    if (tempStr.size() > 0) {
        index = DecStringToInt(tempStr);
    }
    tempStr = con.getRequest().getArg(Label::STATUS);
    if (tempStr.size() > 0) {
        status = DecStringToInt(tempStr);
    }

    CJsonObject dataObj;
#ifndef XBAT_X86
    int type;
    list<std::tuple<int, int, int>> reList;
    FirmwareManager::GetInstance().UpgradeResult(status, type, reList);

    int iCount = 1;
    dataObj.AddEmptySubArray(Label::LIST);
    for (auto &result : reList) {
        if (size == 0 || (iCount > (index-1)*size && iCount <= (index * size))) {
            CJsonObject tmpObj;
            tmpObj.Set("addr", std::get<0>(result));//地址码
            int version = std::get<1>(result);
            if (version > 0) {
                unsigned char* t = (unsigned char*)&version;
                string vStr = "V" + to_string(t[0]) + "." + to_string(t[1]);
                vStr.insert(2, ".");
                tmpObj.Set(Label::VERSION, vStr);
            } else {
                tmpObj.Set(Label::VERSION, "--");
            }
            tmpObj.Set(Label::STATUS, std::get<2>(result));
            dataObj[Label::LIST].Add(tmpObj);
        }
        iCount++;
    }

    dataObj.Set(Label::TOTAL, (int)reList.size());
    dataObj.Set(Label::N_TYPE, type);
#endif
    respObj.SetSucceedWithData(Label::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());
}

//获取端口下模块模块列表
void modeListHandler(const HttpConnPtr &con) {
    CJsonObject respObj;

    int iPort = -1;
    int type = -1;
    string tempStr = con.getRequest().getArg(Label::PORT);
    if (tempStr.size() > 0) {
        iPort = DecStringToInt(tempStr);
    }
    tempStr = con.getRequest().getArg(Label::N_TYPE);
    if (tempStr.size() > 0) {
        type = DecStringToInt(tempStr);
    }


    if (iPort < 0 || type < 0) {
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    XBusPort *pXBusPort = XBusPort::Inst(iPort);
    if (pXBusPort == nullptr) {
        Errorf("port error: %d",iPort);
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    int modeNum = 0;
    int rNum, iNum, vNum;
    pXBusPort->GetRICnt(rNum, iNum, vNum);
    switch (type) {
        case 0:
            modeNum = rNum;
            break;
        case 1:
            modeNum = iNum;
            break;
        case 2:
            modeNum = vNum;
            break;
        default:
            break;
    }

    CJsonObject dataObj;
    dataObj.AddEmptySubArray(Label::LIST);
    for (int i = 1; i <= modeNum; i++) {
        dataObj[Label::LIST].Add(i);
    }

    respObj.SetSucceedWithData(Label::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());
}

//获取端口下模块版本号
void modeVersionHandler(const HttpConnPtr &con) {
    CJsonObject respObj;

    int iPort = -1;
    int type = -1;
    int addr = -1;
    string tempStr = con.getRequest().getArg(Label::PORT);
    if (tempStr.size() > 0) {
        iPort = DecStringToInt(tempStr);
    }
    tempStr = con.getRequest().getArg(Label::N_TYPE);
    if (tempStr.size() > 0) {
        type = DecStringToInt(tempStr);
    }
    tempStr = con.getRequest().getArg("addr");
    if (tempStr.size() > 0) {
        addr = DecStringToInt(tempStr);
    }

    int index = 0;
    int size = 0;
    tempStr = con.getRequest().getArg("index");
    if (tempStr.size() > 0) {
        index = DecStringToInt(tempStr);
    }
    tempStr = con.getRequest().getArg("size");
    if (tempStr.size() > 0) {
        size = DecStringToInt(tempStr);
    }

    if (iPort < 0 || type < 0 || addr < 0) {
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }
    XBusPort *pXBusPort = XBusPort::Inst(iPort);
    if (pXBusPort == nullptr) {
        Errorf("port error: %d",iPort);
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    CJsonObject dataObj;
    dataObj.AddEmptySubArray(Label::LIST);
    if (addr == 0) {
        int addr = 0;
        int maxAddr, rNum, iNum, vNum;
        pXBusPort->GetRICnt(rNum, iNum, vNum);
        switch(type) {
            case 0://内阻模块
                maxAddr = rNum;
                break;
            case 1://电流模块
                maxAddr = iNum;
                break;
            case 2://电压模块
                maxAddr = vNum;
                break;
            default:
                maxAddr = 254;
        }
        while (true) {
            addr++;
            if (size == 0 || (addr > (index-1)*size && addr <= index*size)) {
                int version = pXBusPort->MeasureVersion(addr, type);
                if (version == -1) {
                    break;
                }
                CJsonObject tmpObj;
                tmpObj.Set("addr", addr);//地址码
                if (version <= 0) {
                    tmpObj.Set(Label::VERSION, "--");
                } else {
                    unsigned char* t = (unsigned char*)&version;
                    string vStr = "V" + to_string(t[0]) + "." + to_string(t[1]);
                    vStr.insert(2, ".");
                    tmpObj.Set(Label::VERSION, vStr);
                }
                dataObj[Label::LIST].Add(tmpObj);
            }
            if (addr > maxAddr) break;
        }
        dataObj.Set(Label::TOTAL, maxAddr);
    } else {
        CJsonObject tmpObj;
        tmpObj.Set("addr", addr);//地址码
        int version = pXBusPort->MeasureVersion(addr, type);
        if (version > 0) {
            unsigned char* t = (unsigned char*)&version;
            string vStr = "V" + to_string(t[0]) + "." + to_string(t[1]);
            vStr.insert(2, ".");
            tmpObj.Set(Label::VERSION, vStr);
        } else {
            tmpObj.Set(Label::VERSION, "--");
        }
        dataObj[Label::LIST].Add(tmpObj);
        dataObj.Set(Label::TOTAL, 1);
    }

    respObj.SetSucceedWithData(Label::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());
}

void setLogLevelHandler(const HttpConnPtr &con) {
    string content = con.getRequest().getBody().toString();
    CJsonObject reqCont(content);
    CJsonObject respObj;

    int level;
    if (!parseParamInfo<int>(reqCont, con, "level", level)) {
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    xbrother::log::getLog().setLogLevel((xbrother::log::logLevel)level);
    switch (level) {
        case 0:
            //setloglevel("TRACE");
            Debugf("Set Log %d Success", level);
            break;
        case 1:
            Infof("Set Log %d Success", level);
            break;
        case 2:
            Warnf("Set Log %d Success", level);
            break;
        case 3:
            Errorf("Set Log %d Success", level);
            break;
        case 4:
            Fatalf("Set Log %d Success", level);
            break;
        default:
            break;
    }
    respObj.SetSucceed();
    con.getResponse().body = Slice(respObj.ToString());
}

//获取log level
void getLogLevelHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    CJsonObject dataObj;
    dataObj.Set("level", xbrother::log::getLog().getLogLevel());
    respObj.SetSucceedWithData(Label::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());
}