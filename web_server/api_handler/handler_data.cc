#include <algorithm>
#include <iostream>
#include <thread>
#include <stdlib.h>
#include "../../common/error_util.h"
#include "lib/excel/excel_reader.h"
#include "handler.h"

#include <unistd.h>
#include <fcntl.h>
#include <mutex>

mutex Get_Data_Api_mutex;

template<typename T>
bool parseParamInfo(CJsonObject &reqCont, const HttpConnPtr &con, const string &key, T &output) {
    if (!reqCont.Get(key, output)) {
        Errorf("%s param error", key.c_str());
        CJsonObject respObj;
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return false;
    }
    return true;
}

void gpioSet(int num, const char *valTxt) {

    char name[64];
    char buffer[64];
    sprintf(name, "/sys/class/gpio/gpio%d/value", num);
    if (access(name, F_OK) != 0) {
        int fd = open("/sys/class/gpio/export", O_WRONLY);
        if (fd >= 0) {
            sprintf(buffer, "%d", num);
            write(fd, buffer, strlen(buffer));
            close(fd);

            sprintf(buffer, "/sys/class/gpio/gpio%d/direction", num);
            fd = open(buffer, O_WRONLY);
            if (fd >= 0) {
                write(fd, "out", 4);
                close(fd);
            }
        }
    }

    int fd = open(name, O_WRONLY);
    if (fd > 0) {
        write(fd, valTxt, strlen(valTxt));
        close(fd);
    }

}

int gpioGet(int num) {

    char name[64];
    char buffer[64];
    sprintf(name, "/sys/class/gpio/gpio%d/value", num);
    if (access(name, F_OK) != 0) {
        int fd = open("/sys/class/gpio/export", O_WRONLY);
        if (fd >= 0) {
            sprintf(buffer, "%d", num);
            write(fd, buffer, strlen(buffer));
            close(fd);

            sprintf(buffer, "/sys/class/gpio/gpio%d/direction", num);
            fd = open(buffer, O_WRONLY);
            if (fd >= 0) {
                write(fd, "out", 4);
                close(fd);
            }
        }
    }

    int fd = open(name, O_RDONLY);
    if (fd > 0) {
        read(fd, buffer, 3);
        close(fd);

        return buffer[0] == '0' ? 0 : 1;
    }

    return -1;
}

//模块校准
void caliHandler(const HttpConnPtr &con) {
    string content = con.getRequest().getBody().toString();
    CJsonObject reqCont(content);
    CJsonObject respObj;
    CJsonObject dataObj;

    int iPort, iGroup, sensor_type, iAddr, cali_type;
    float caliValue = ERROR_DATA_VALUE, reValue;
    if (parseParamInfo<int>(reqCont, con, Label::PORT, iPort)
        && parseParamInfo<int>(reqCont, con, Label::GROUP, iGroup)
        && parseParamInfo<int>(reqCont, con, "sensor_index", iAddr)
        && parseParamInfo<int>(reqCont, con, "sensor_type", sensor_type)
        && parseParamInfo<int>(reqCont, con, "cali_type", cali_type)) {
        //check pass
        if ((sensor_type != SENSOR_I && sensor_type != SENSOR_V) || cali_type != TEST_I_ZERO) {
            if (!parseParamInfo<float>(reqCont, con, Label::VALUE, caliValue)) {
                respObj.SetFail(ERROR_PARAM_ERROR);
                con.getResponse().body = Slice(respObj.ToString());
                return;
            }
        }
    } else {
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    BatManager *pBatMng = BatManager::Inst();
    XBatGroup *pGroup = pBatMng->GetGroup(iGroup);
    if (pGroup == nullptr) {
        setResponse(con, HTTP_BAD_REQUEST, "group not find");
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    switch (sensor_type) {
        case SENSOR_R://内阻模块
        {
            switch (cali_type) {
                case TEST_R_R://内阻校准
                    reValue = pGroup->CaliR(iPort, iAddr, (E_R_TEST_TYPE) cali_type, caliValue);
                    if (reValue <= ERROR_DATA_VALUE) {
                        respObj.SetFail(ERROR_UNKNOWN, "内阻校准时间间隔过短或温度过高，请稍后再试");
                        con.getResponse().body = Slice(respObj.ToString());
                        return;
                    }
                    break;
                case TEST_R_V://电压校准
                case TEST_R_T://温度校准
                    reValue = pGroup->CaliR(iPort, iAddr, (E_R_TEST_TYPE) cali_type, caliValue);
                    break;
                case TEST_R_RESTORE://恢复出厂模式
                    reValue = pGroup->RestoreR(iPort, iAddr);
                    break;
                default:
                    setResponse(con, HTTP_BAD_REQUEST, "cali_type error");
                    respObj.SetFail(ERROR_PARAM_ERROR);
                    con.getResponse().body = Slice(respObj.ToString());
                    return;
            }
            break;
        }
        case SENSOR_I://电流模块
        {
            switch (cali_type) {
                case TEST_I_ZERO://电流零点校准
                case TEST_I_TWICE://电流二次校准
                    reValue = pGroup->CaliI(iPort, iAddr, (E_I_TEST_TYPE) cali_type, caliValue);
                    break;
                case TEST_I_RESTORE://恢复出厂设置
                    reValue = pGroup->RestoreI(iPort, iAddr);
                    break;
                default:
                    setResponse(con, HTTP_BAD_REQUEST, "cali_type error");
                    respObj.SetFail(ERROR_PARAM_ERROR);
                    con.getResponse().body = Slice(respObj.ToString());
                    return;
            }
            break;
        }
        case SENSOR_V://电流模块
        {
            switch (cali_type) {
                case TEST_I_ZERO://电流零点校准
                case TEST_I_TWICE://电流二次校准
                    reValue = pGroup->CaliV(iPort, iAddr, (E_I_TEST_TYPE) cali_type, caliValue);
                    break;
                case TEST_I_RESTORE://恢复出厂设置
                    reValue = pGroup->RestoreV(iPort, iAddr);
                    break;
                default:
                    setResponse(con, HTTP_BAD_REQUEST, "cali_type error");
                    respObj.SetFail(ERROR_PARAM_ERROR);
                    con.getResponse().body = Slice(respObj.ToString());
                    return;
            }
            break;
        }
        default:
            setResponse(con, HTTP_BAD_REQUEST, "sensor_type error");
            respObj.SetFail(ERROR_PARAM_ERROR);
            con.getResponse().body = Slice(respObj.ToString());
            return;
    }

    if (reValue <= ERROR_DATA_VALUE) {
        respObj.SetFail();
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }
    if (iAddr == 0 && sensor_type == SENSOR_R) {
        int iIndex = reValue;
        vector<int> vctR;
        pGroup->GetRIndexList(iPort, vctR);

        int i = 0, j = 0;
        for (auto &v : vctR) {
            if (v <= iIndex) {
                i++;
            } else {
                j++;
            }
        }
        dataObj.Set("cali", i);
        dataObj.Set("n_cali", j);
    } else {
        dataObj.Set(Label::VALUE, reValue);
    }

    respObj.SetSucceedWithData(Label::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());
}

//停止校准
void caliStopHandler(const HttpConnPtr &con) {
    string content = con.getRequest().getBody().toString();
    CJsonObject reqCont(content);
    CJsonObject respObj;

    int iGroup;
    if (!parseParamInfo<int>(reqCont, con, Label::GROUP, iGroup)) {
        return;
    }

    BatManager *pBatMng = BatManager::Inst();
    XBatGroup *pGroup = pBatMng->GetGroup(iGroup);
    if (pGroup == nullptr) {
        setResponse(con, HTTP_BAD_REQUEST, "group not find");
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    pGroup->CaliAllStop();

    respObj.SetSucceed();
    con.getResponse().body = Slice(respObj.ToString());
}

//环境状态数据
void getEnvStatusHandler(const HttpConnPtr &con) {
    HttpRequest req = con.getRequest();
    CJsonObject respObj;

    BatManager *pBatMng = BatManager::Inst();
    T_EnvStatus envStatus;
    pBatMng->GetEnvStatus(envStatus);

    respObj.AddEmptySubObject(Label::DATA);
    if (envStatus.fT1 > ERROR_DATA_VALUE + 1) {
        respObj[Label::DATA].Set(Label::TEMPERATURE1, envStatus.fT1);
    } else {
        respObj[Label::DATA].AddNull(Label::TEMPERATURE1);
    }

    if (envStatus.fT2 > ERROR_DATA_VALUE + 1) {
        respObj[Label::DATA].Set(Label::TEMPERATURE2, envStatus.fT2);
    } else {
        respObj[Label::DATA].AddNull(Label::TEMPERATURE2);
    }
    respObj.SetSucceed();
    con.getResponse().body = Slice(respObj.ToString());
}

//获取实时告警列表
void getLatestAlarmListHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    S_Page page;
    int iGroup = -1;
    page.total = 0;
    string number = con.getRequest().getArg(Label::NUMBER);
    if (number.size() == 0) {
        page.number = 1;
    } else {
        page.number = DecStringToInt(number);
    }
    string size = con.getRequest().getArg(Label::SIZE);
    if (size.size() == 0) {
        page.size = 20;
    } else {
        page.size = DecStringToInt(size);
    }
    string group = con.getRequest().getArg(Label::GROUP);
    if (group.size() > 0) {
        iGroup = DecStringToInt(group);
    } else {
        respObj.SetFail();
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    CJsonObject dataObj;
    dataObj.AddEmptySubArray(Label::LIST);
    std::vector <T_AlarmHistory> vctAlarm;
    //先从数据库中取出当前的数据
    int start = (page.number - 1) * page.size;
    BatManager *pBatMng = BatManager::Inst();
    if (iGroup == ALL_GROUP) {
        //查询所有组
        for (int i = 0; i < XBUS_MAX_GROUP_NUM; i++) {
            XBatGroup *pGroup = pBatMng->GetGroup(i);
            if (pGroup != nullptr) {
                pGroup->GetAlarmList(vctAlarm);
            }
        }
        //查询环境告警
        pBatMng->GetEnvAlarmList(vctAlarm);

        //查询端口通讯故障告警
        for (int i = 0; i < XBUS_MAX_COM_NUM; i++) {
            XBusPort *pPort = XBusPort::Inst(i);
            pPort->GetAlarmList(vctAlarm);
        }
    } else {
        //查询单个组
        XBatGroup *pGroup = pBatMng->GetGroup(iGroup);
        if (pGroup != nullptr) {
            pGroup->GetAlarmList(vctAlarm);
        }
    }

    int i = 0;
    for (T_AlarmHistory &alarm : vctAlarm) {
        i++;
        if (i <= start) {
            continue;
        }
        CJsonObject tmpObj;
        tmpObj.Set(Label::ID, i);
        tmpObj.Set(Label::SENSOR_ADDR, alarm.iSensorIndex);
        string content = "";
        if (alarm.iAlarmType == ALARM_T_ENV_TOO_LARGE || alarm.iAlarmType == ALARM_T_ENV_TOO_SMALL) {
            char buf[20];
            memset(buf, 0, sizeof(char) * 20);
            sprintf(buf, "%.1f", alarm.fAlarmValue);
            content = GetAlarmString((E_ALARM_TYPE) alarm.iAlarmType);
            std::vector <string> vStr;
            vStr = SplitString(content, "|");
            if (vStr.size() >= 1) {
                if (alarm.iAlarmType == ALARM_T_ENV_TOO_LARGE || alarm.iAlarmType == ALARM_T_ENV_TOO_SMALL) {
                    content = "环境温度-" + to_string(alarm.iSensorIndex) + ": ";
                }
                content += vStr[0] + ",触发值:" + buf;
                if (vStr.size() >= 2) {
                    content += vStr[1];
                }
            } else {
                content = content + ",触发值:" + buf;
            }
        } else if (alarm.iAlarmType == ALARM_PORT_COMMUNICATION_EXCEPTION) {
            content = "XBUS" + to_string(alarm.iPortIndex + 1) + ": " + GetAlarmString((E_ALARM_TYPE) alarm.iAlarmType);
        } else {
            tmpObj.Set(Label::PORT, alarm.iPortIndex);
            tmpObj.Set(Label::GROUP, alarm.iGroupIndex);
            tmpObj.Set(Label::SENSOR_TYPE, alarm.iSensorType);
            string addr = "";
            if (alarm.iSensorIndex != 0) {
                switch (alarm.iSensorType) {
                    case SENSOR_R:
                        addr = "内阻";
                        break;
                    case SENSOR_I:
                        addr = "电流";
                        break;
                    case SENSOR_V:
                        addr = "电压";
                        break;
                     default:
                        break;
                }
                addr += to_string(alarm.iSensorIndex);
            }

            tmpObj.Set(Label::ADDR_NUM, addr);
            content = GetAlarmString((E_ALARM_TYPE) alarm.iAlarmType);
            vector <string> vStr;
            vStr = SplitString(content, "|");

            char buf[20];
            memset(buf, 0, sizeof(char) * 20);
            //0x40 温度告警 精度0.1
            if (alarm.iAlarmType > ALARM_T_START && alarm.iAlarmType < ALARM_T_MAX) {
                sprintf(buf, "%.1f", alarm.fAlarmValue);
            } else if (alarm.iAlarmType > ALARM_V_START && alarm.iAlarmType < ALARM_V_MAX) {
                sprintf(buf, "%.3f", alarm.fAlarmValue);//电压告警，精度0.001
            } else {
                sprintf(buf, "%.2f", alarm.fAlarmValue);
            }

            if (vStr.size() >= 1) {
                content = vStr[0] + ",触发值:" + buf;
                if (vStr.size() >= 2) {
                    content += vStr[1];
                }
            } else {
                content = content + ",触发值:" + buf;
            }
        }

        tmpObj.Set(Label::ALARM_CONTENT, content);
        tmpObj.Set(Label::ALARM_STATUS, alarm.iRestoreTime > 0 ? 0 : 1);
        tmpObj.Set(Label::ALARM_RECOVER_TIME, alarm.iRestoreTime);
        tmpObj.Set(Label::ALARM_TIME, alarm.iAlarmTime);
        dataObj[Label::LIST].Add(tmpObj);

        if (i % page.size == 0) {
            break;
        }
    }

    int total = vctAlarm.size();
    dataObj.Set(Label::TOTAL, total);

    respObj.SetSucceedWithData(Label::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());
}

//获取历史告警列表
void getHistoryAlarmListHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    S_Page page;
    int groupIndex = -1;
    page.total = 0;
    string number = con.getRequest().getArg(Label::NUMBER);
    if (number.size() == 0) {
        page.number = 1;
    } else {
        page.number = DecStringToInt(number);
    }
    string size = con.getRequest().getArg(Label::SIZE);
    if (size.size() == 0) {
        page.size = 20;
    } else {
        page.size = DecStringToInt(size);
    }
    string group = con.getRequest().getArg(Label::GROUP);
    if (group.size() == 0) {
    } else {
        groupIndex = DecStringToInt(group);
    }
    int iStartTime = 0;
    int iEndTime = 0;
    string strStartTime = con.getRequest().getArg(Label::TIME_START);
    if (strStartTime.size() > 0) {
        iStartTime = DecStringToInt(strStartTime);
    } else {
    }
    string strEndTime = con.getRequest().getArg(Label::TIME_END);
    if (strEndTime.size() > 0) {
        iEndTime = DecStringToInt(strEndTime);
    } else {
    }
    if (iStartTime > iEndTime) {
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    CJsonObject dataObj;
    dataObj.AddEmptySubArray(Label::LIST);

    std::vector <T_AlarmHistory> vctAlarm;
    BatManager *pBatMnger = BatManager::Inst();
    if (groupIndex == ALL_GROUP) {
        //查询所有组
        pBatMnger->GetHistoryAlarmList(vctAlarm, iStartTime, iEndTime, page);
    } else {
        //查询单个组
        XBatGroup *pGroup = pBatMnger->GetGroup(groupIndex);
        if (pGroup != nullptr) {
            pGroup->GetHistoryAlarmList(vctAlarm, iStartTime, iEndTime, groupIndex, page);
        }
    }

    int id = (page.number - 1) * page.size;
    for (T_AlarmHistory &alarm : vctAlarm) {
        CJsonObject tmpObj;
        tmpObj.Set(Label::ID, ++id);
        tmpObj.Set(Label::PORT, alarm.iPortIndex);
        tmpObj.Set(Label::GROUP, alarm.iGroupIndex);
        string addr = "";
        if (alarm.iAlarmType < ALARM_T_ENV_TOO_LARGE) {
            if (alarm.iSensorIndex != 0) {
                switch (alarm.iSensorType) {
                    case SENSOR_R:
                        addr = "内阻";
                        break;
                    case SENSOR_I:
                        addr = "电流";
                        break;
                    case SENSOR_V:
                        addr = "电压";
                        break;
                    default:
                        break;
                }
                addr += to_string(alarm.iSensorIndex);
            }
        } else {
            switch (alarm.iAlarmType) {
                case ALARM_T_ENV_TOO_SMALL:
                case ALARM_T_ENV_TOO_LARGE:
                    addr = "环境温度-" + to_string(alarm.iSensorIndex);
                    break;
                case ALARM_BAT_COMMUNICATION_EXCEPTION:
                    addr = "内阻" + to_string(alarm.iSensorIndex);
                    break;
                case ALARM_PORT_COMMUNICATION_EXCEPTION:
                    addr = "XBUS" + to_string(alarm.iPortIndex + 1);
                    alarm.fAlarmValue = -9999; //标记为无value
                    break;
                case ALARM_BAT_MEASURE_FAIL:
                    addr = "电压" + to_string(alarm.iSensorType);
                    break;
                default:
                    continue;
            }
        }

        tmpObj.Set(Label::ADDR_NUM, addr);
        string content = GetAlarmString((E_ALARM_TYPE) alarm.iAlarmType);
        vector <string> vStr;
        vStr = SplitString(content, "|");

        char buf[20];
        memset(buf, 0, sizeof(char) * 20);
        //0x40 温度告警 精度0.1
        if (alarm.iAlarmType >= ALARM_T_START && alarm.iAlarmType < ALARM_T_MAX) {
            sprintf(buf, "%.1f", alarm.fAlarmValue);
        } else if (alarm.iAlarmType >= ALARM_V_START && alarm.iAlarmType < ALARM_V_MAX) {
            sprintf(buf, "%.3f", alarm.fAlarmValue);//电压告警，精度0.001
        } else {
            if (alarm.fAlarmValue > -1000) { //存在value，附加上
                sprintf(buf, "%.2f", alarm.fAlarmValue);
            }
        }

        if (vStr.size() >= 1) {
            content = vStr[0] + ",触发值:" + buf;
            if (vStr.size() >= 2) {
                content += vStr[1];
            }
        } else {
            content = content + ",触发值:" + buf;
        }

        tmpObj.Set(Label::ALARM_CONTENT, content);
        tmpObj.Set(Label::ALARM_TIME, alarm.iAlarmTime);
        tmpObj.Set(Label::ALARM_RECOVER_TIME, alarm.iRestoreTime);
        tmpObj.Set(Label::ALARM_STATUS, alarm.iRestoreTime > 0 ? 0 : 1);

        dataObj[Label::LIST].Add(tmpObj);
    }
    dataObj.Set(Label::TOTAL, page.total);

    respObj.SetSucceedWithData(Label::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());
}

//导出历史告警数据
void exportHistoryAlarmDataHandler(const HttpConnPtr &con) {
    HttpResponse &resp = con.getResponse();
    string strDateTime = GetSystemTime();
    string strTemp = StripString(StripString(strDateTime, "-"), ":");
    string strExpDate = StripString(strTemp, " ");
    //获取查询参数值 组号 开始时间 结束时间 要判断下
    int iStartTime = 0;
    int iEndTime = 0;
    int groupIndex = -1;
    string strStartTime = con.getRequest().getArg(Label::TIME_START);
    if (strStartTime.size() > 0) {
        iStartTime = DecStringToInt(strStartTime);
    }
    string strEndTime = con.getRequest().getArg(Label::TIME_END);
    if (strEndTime.size() > 0) {
        iEndTime = DecStringToInt(strEndTime);
    }
    if (iStartTime > iEndTime) {
        Errorf("iStartTime > iEndTime");
    }

    string group = con.getRequest().getArg(Label::GROUP);
    if (group.size() == 0) {
        groupIndex = ALL_GROUP;
    } else {
        groupIndex = DecStringToInt(group);
    }
    resp.clear();
    resp.headers["Content-Type"] = "application/octet-stream";
    resp.headers["Content-Disposition"] = "attachment; filename=HistoryAlarm_" + strExpDate + ".csv";
    resp.setStatus(200, "OK");

    string fpath = "/tmp/HistoryAlarm_" + strExpDate + ".csv";
    if (!BatManager::Inst()->SaveAlarmCsv(fpath, iStartTime, iEndTime, groupIndex)) {
        Errorf("save file fail");
    }

    con.sendFile(fpath);
    ExecCmdWithoutResult("rm -rf " + fpath);
}

//电池组-概要信息 + 环境温度信息和继电器状态
void getBatGroupSumryHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    CJsonObject dataObj;
    dataObj.AddEmptySubArray(Label::LIST);

    auto checkData = [&](CJsonObject &jObj, float &value, const string keyStr) {
        if (value <= ERROR_DATA_VALUE+1) {
            jObj.AddNull(keyStr);
        } else {
            jObj.Set(keyStr, value);
        }
    };

    BatManager *pBatMnger = BatManager::Inst();
    T_EnvStatus envStatus;
    pBatMnger->GetEnvStatus(envStatus);
    if (envStatus.fT1 > ERROR_DATA_VALUE + 1) {
        dataObj.Set(Label::TEMPERATURE1, envStatus.fT1);
    } else {
        dataObj.AddNull(Label::TEMPERATURE1);
    }

    if (envStatus.fT2 > ERROR_DATA_VALUE + 1) {
        dataObj.Set(Label::TEMPERATURE2, envStatus.fT2);
    } else {
        dataObj.AddNull(Label::TEMPERATURE2);
    }

    int val1 = gpioGet(226);
    if (val1 == 1) {
        dataObj.Add("relay", true, true);
    } else {
        dataObj.Add("relay", false, false);
    }

    for (int i = 0; i < XBUS_MAX_GROUP_NUM; i++) {
        XBatGroup *pGroup = pBatMnger->GetGroup(i);
        if (pGroup != nullptr) {
            T_GroupStatus groupStatus;
            T_GroupInfo groupInfo;
            pGroup->GetGroupStatus(groupStatus);
            pGroup->GetGroupInfo(groupInfo);

            CJsonObject tmpObj;
            tmpObj.Set(Label::GROUP, groupStatus.iGroupIndex);//类别(分组)，显示 '电池组@group'
            tmpObj.Set(Label::COUNT, groupInfo.iRCnt);//电池个数(个)
            if (groupStatus.fV >= 0) {
                checkData(tmpObj, groupStatus.fV, Label::V_GROUP);//组电压(V)
            } else {
                tmpObj.AddNull(Label::V_GROUP);
            }

            if (groupInfo.iI_Index == 0) {//组电流(A)
                tmpObj.AddNull(Label::I_GROUP);
            } else if (groupStatus.fI <= ERROR_DATA_VALUE+1){
                tmpObj.Set(Label::I_GROUP, "NA");
            } else {
                tmpObj.Set(Label::I_GROUP, groupStatus.fI);
            }

            tmpObj.Set(Label::CHARGE_STATUS, groupStatus.eChargeStatus);//   充放电状态，0:充电, 1:放电, 2:浮充
            if (pGroup->GetSocFileStatus()) {//开启了SOC计算
                if (groupStatus.iRemainVolume >= 0) {
                    tmpObj.Set(Label::REMAIN_VOLUME, groupStatus.iRemainVolume);// 剩余容量(%)
                } else {
                    tmpObj.Set(Label::REMAIN_VOLUME, "NA");// 剩余容量(%)
                }

                //放电时剩余时间显示值或者NA
                if (groupStatus.eChargeStatus == BAT_STATUS_DISCHARGE) {
                    if (groupStatus.iRemainTime >= 0) {
                        tmpObj.Set(Label::REMAIN_DISCHARGE_TIME, groupStatus.iRemainTime);//放电剩余时间(min)(status为1，放电状态下展示，否则显示'-')
                    } else {
                        tmpObj.Set(Label::REMAIN_DISCHARGE_TIME, "NA");// 放电剩余时间(min)
                    }
                } else {//非放电时显示-
                    tmpObj.Set(Label::REMAIN_DISCHARGE_TIME, "-");// 放电剩余时间(min)
                }

            } else {//未开启soc计算
                tmpObj.Set(Label::REMAIN_VOLUME, "-");// 剩余容量(%)
                tmpObj.Set(Label::REMAIN_DISCHARGE_TIME, "-");// 放电剩余时间(min)
            }

            dataObj[Label::LIST].Add(tmpObj);
        }
    }
    respObj.SetSucceedWithData(Label::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());
}

//电池组-详细信息
void getBatGroupDetailHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    S_Page page;
    string group = con.getRequest().getArg(Label::GROUP);
    int iGroup = -1;
    page.total = 0;
    if (group.size() == 0) {
        Errorf("getBatGroupDetailHandler group empty.");
        respObj.SetFail();
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }
    iGroup = DecStringToInt(group);

    string number = con.getRequest().getArg(Label::NUMBER);
    page.number = number.size() > 0 ? DecStringToInt(number) : 1;

    string size = con.getRequest().getArg(Label::SIZE);
    page.size = size.size() > 0 ? DecStringToInt(size) : 20;

    CJsonObject dataObj;
    dataObj.AddEmptySubArray(Label::LIST);

    BatManager *pBatMnger = BatManager::Inst();
    XBatGroup *pGroup = pBatMnger->GetGroup(iGroup);
    if (pGroup == nullptr) {
        respObj.SetFail();
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }
    T_GroupInfo groupInfo;
    pGroup->GetGroupInfo(groupInfo);

    auto checkFloatData = [&](CJsonObject &jObj, float &value, const string keyStr) {
        if (value <= ERROR_DATA_VALUE) {
            jObj.AddNull(keyStr);
        } else {
            jObj.Set(keyStr, value);
        }
    };

    auto AddJsonList = [&](T_RStatus &rStatus, int batIndex) {
        CJsonObject tmpObj;
        tmpObj.Set(Label::GROUP, iGroup);
        tmpObj.Set(Label::BAT_INDEX, batIndex);// 电池编号
        checkFloatData(tmpObj, rStatus.fV, Label::VOLTAGE);//电压
        checkFloatData(tmpObj, rStatus.fT, Label::TEMPERATURE);//温度
        checkFloatData(tmpObj, rStatus.fR, Label::INTER_RESISTANCE);// 电池内阻(毫欧)
        checkFloatData(tmpObj, rStatus.fREquilibrium, Label::RESISTANCE_EQUIL);//  内阻均衡度(毫欧)
        checkFloatData(tmpObj, rStatus.fRChangeRate, Label::RESISTANCE_RATE);//内阻变化率
        checkFloatData(tmpObj, rStatus.fVEquilibrium, Label::VOLT_EQUIL);//电压均衡度
        if (pGroup->GetSocFileStatus()) {//开启了SOC计算
            if (rStatus.iRemainVolume >= 0 && rStatus.iRemainVolume <= 100) {
                tmpObj.Add(Label::REMAIN_VOLUME, rStatus.iRemainVolume);//剩余放电容量
            } else {
                tmpObj.Set(Label::REMAIN_VOLUME, "NA");// 剩余容量(%)
            }

            //SOH
            if (rStatus.iSOH >= 0 && rStatus.iSOH <= 100) {
                tmpObj.Add(Label::SOH, rStatus.iSOH);//电池SOH
            } else {
                tmpObj.Set(Label::SOH, "NA");
            }
        } else {//未开启soc计算
            tmpObj.Set(Label::REMAIN_VOLUME, "-");// 剩余容量(%)
            tmpObj.Set(Label::SOH, "-");
        }

        tmpObj.Set(Label::TIME, rStatus.iUpdatedTime);//刷新时间

        dataObj[Label::LIST].Add(tmpObj);
    };
    string batIndexStr = con.getRequest().getArg(Label::BAT_INDEX);
    int searchBatIndex = 0;
    if (batIndexStr != "") {
        T_RStatus tRStatus;
        searchBatIndex = DecStringToInt(batIndexStr);
        if (pGroup->GetRStatusByBatIndex(searchBatIndex, tRStatus)) {
            AddJsonList(tRStatus, searchBatIndex);

            dataObj.Set(Label::TOTAL, 1);
            respObj.SetSucceedWithData(Label::DATA, dataObj);
            con.getResponse().body = Slice(respObj.ToString());
            return;
        }
        dataObj.Set(Label::TOTAL, 0);
        respObj.SetSucceedWithData(Label::DATA, dataObj);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    std::vector <T_RStatus> vctRStatus;
    int total = 0;
    pGroup->GetRStatusList(vctRStatus, page, total);

    int bat_index = (page.number - 1) * page.size;
    for (T_RStatus &tRStatus : vctRStatus) {
        bat_index++;
        AddJsonList(tRStatus, bat_index);
    }

    dataObj.Set(Label::TOTAL, total);
    respObj.SetSucceedWithData(Label::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());
}

//获取自动编址和内阻测试状态列表
void getBatTestStatusHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    CJsonObject dataObj;

    BatManager *pBatManager = BatManager::Inst();
    E_BAT_STATUS eStatus = pBatManager->GetStatus();
    dataObj.Set(Label::STATUS, int(eStatus));

    respObj.SetSucceedWithData(Label::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());
}

//获取电池组号--下拉选项
void getBatGroupNumberHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    CJsonObject dataObj;
    dataObj.AddEmptySubArray(Label::LIST);

    BatManager *pBatManager = BatManager::Inst();
    for (int grpIdx = 0; grpIdx < XBUS_MAX_GROUP_NUM; grpIdx++) {
        XBatGroup *pGroup = pBatManager->GetGroup(grpIdx);
        if (pGroup != nullptr) {
            dataObj[Label::LIST].Add(grpIdx);
        }
    }
    respObj.SetSucceedWithData(Label::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());
}

//内阻 - 手动测试
void batCollectRTestHandler(const HttpConnPtr &con) {
    CJsonObject respObj;

    string content = con.getRequest().getBody().toString();
    CJsonObject reqContentParser(content);
    int iGroup;
    reqContentParser.Get(Label::GROUP, iGroup);
    if (iGroup >= XBUS_MAX_GROUP_NUM) {
        Errorf("group invalid");
        respObj.SetFail();
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    //获取整体内阻测试状态，如果处于内阻测试中返回错误
    BatManager *pBatMng = BatManager::Inst();
    E_BAT_STATUS eStatus = pBatMng->GetStatus();
    if (eStatus == BAT_AUTO_ADDRESS) {
        Errorf("GetStatus == BAT_AUTO_ADDRESS");
        respObj.SetFail();
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }
    if (BAT_R_TEST == eStatus) {
        respObj.SetFail(ERROR_UNKNOW, "内阻测试中，无法再进行手动测试");
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    XBatGroup *pGroup = pBatMng->GetGroup(iGroup);
    if (pGroup != nullptr) {
        pBatMng->SetStatus(BAT_R_TEST);
        pGroup->SetStatus(R_COL_TEST);
        auto rTestHandler = [&](int iGroupIndex) {
            BatManager *batMng = BatManager::Inst();
            XBatGroup *group = batMng->GetGroup(iGroupIndex);
            group->MeasureAllR();
        };
        std::thread th(rTestHandler, iGroup);
        th.detach();
    } else {
        Errorf("pGroup null");
        respObj.SetFail();
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    respObj.SetSucceed();
    con.getResponse().body = Slice(respObj.ToString());
}

//继电器常开触点状态获取
void getRelayHandler(const HttpConnPtr &con) {
    CJsonObject respObj, dataObj;
    int val1 = gpioGet(226);
    if (val1 == 1) {
        dataObj.Add("relay", true, true);
    } else {
        dataObj.Add("relay", false, false);
    }

    respObj.SetSucceedWithData(Label::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());
}

//继电器常开触点状态设置
void setRelayHandler(const HttpConnPtr &con) {
    string content = con.getRequest().getBody().toString();
    CJsonObject reqCont(content);
    CJsonObject respObj;

    if (gpioGet(97) < 0) {
        respObj.SetFail();
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    bool bRelay;
    if (!parseParamInfo<bool>(reqCont, con, "relay", bRelay)) {
        return;
    }

    if (bRelay) {
        gpioSet(226, "1"); // to 1
        gpioSet(97, "0");
        gpioSet(98, "1");
        msleep(20);
        gpioSet(98, "0");
    } else {
        gpioSet(226, "0"); // to 0
        gpioSet(97, "0");
        gpioSet(98, "1");
        msleep(20);
        gpioSet(98, "0");
    }
    respObj.SetSucceed();
    con.getResponse().body = Slice(respObj.ToString());
}

//根据端口、组号、模块类型获取模块地址列表
void getModIndexByPGHandler(const HttpConnPtr &con) {
    string content = con.getRequest().getBody().toString();
    CJsonObject reqCont(content);
    CJsonObject respObj;
    CJsonObject dataObj;

    string sPort, sGroup, sSensor_type;
    sPort = con.getRequest().getArg(Label::PORT);
    sGroup = con.getRequest().getArg(Label::GROUP);
    sSensor_type = con.getRequest().getArg("sensor_type");

    if (sPort.size() == 0 || sGroup.size() == 0 || sSensor_type.size() == 0) {
        Errorf("port or group error.");
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    BatManager *pBatManager = BatManager::Inst();
    XBatGroup *pGroup = pBatManager->GetGroup(DecStringToInt(sGroup));
    if (pGroup == nullptr) {
        Errorf("group error: %s.", sGroup.c_str());
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    std::vector<int> indexVct;
    if (sSensor_type == "0") {
        pGroup->GetRIndexList(DecStringToInt(sPort), indexVct);
    } else if (sSensor_type == "1"){
        pGroup->GetIIndexList(DecStringToInt(sPort), indexVct);
    } else {
        pGroup->GetVIndexList(DecStringToInt(sPort), indexVct);
    }

    dataObj.AddEmptySubArray(Label::LIST);
    for (auto &v : indexVct) {
        dataObj[Label::LIST].Add(v);
    }

    respObj.SetSucceedWithData(Label::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());
}

//采集模块测试
void modTestHandler(const HttpConnPtr &con) {
    string content = con.getRequest().getBody().toString();
    CJsonObject reqCont(content);
    CJsonObject respObj;
    CJsonObject dataObj;

    int iPort, iGroup, iSensorType, iIndex, iCmdType;
    if (parseParamInfo<int>(reqCont, con, Label::PORT, iPort) && parseParamInfo<int>(reqCont, con, Label::GROUP, iGroup)
        && parseParamInfo<int>(reqCont, con, "sensor_index", iIndex) && parseParamInfo<int>(reqCont, con, "sensor_type", iSensorType)
        && parseParamInfo<int>(reqCont, con, "cmd_type", iCmdType)) {
        //check pass
    } else {
        respObj.SetFail(ERROR_UNKNOWN, "参数错误");
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    float reValue = 0;
    BatManager *pBatMng = BatManager::Inst();
    XBatGroup *pGroup = pBatMng->GetGroup(iGroup);
    if (pGroup == nullptr) {
        respObj.SetFail(ERROR_UNKNOWN, "组参数错误，没有找到该组");
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }
    string errMsg = "";
    switch (iSensorType) {
        case SENSOR_R://内阻模块
            switch (iCmdType) {
                case TEST_R_V://电压测试
                    reValue = pGroup->MeasureV(iPort, iIndex);
                    break;
                case TEST_R_R://内阻测试
                    if (!pGroup->MeasureR(iPort, iIndex, reValue, errMsg)) {
                        respObj.SetFail(ERROR_UNKNOWN, errMsg);
                        con.getResponse().body = Slice(respObj.ToString());
                        return;
                    }
                    break;
                case TEST_R_T://温度测试
                    reValue = pGroup->MeasureT(iPort, iIndex);
                    break;
                default:
                    respObj.SetFail(ERROR_PARAM_ERROR, "参数错误");
                    con.getResponse().body = Slice(respObj.ToString());
                    return;
            }
            break;
        case SENSOR_I://电流模块
            reValue = pGroup->MeasureI(iPort, iIndex);
            break;
        case SENSOR_V://组电压模块
            reValue = pGroup->MeasureGV();
            break;
        default:
            //setResponse(con, HTTP_BAD_REQUEST, "sensor_type error");
            respObj.SetFail(ERROR_PARAM_ERROR, "参数错误");
            con.getResponse().body = Slice(respObj.ToString());
            return;
    }
    if (reValue <= ERROR_DATA_VALUE) {
        respObj.SetFail(ERROR_READ_FAIL,"采集测试失败，无法采集值");
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }
    dataObj.Set(Label::VALUE, reValue);
    respObj.SetSucceedWithData(Label::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());
}

//清除传感器告警状态
void clearPortAlarmHandler(const HttpConnPtr &con) {
    string content = con.getRequest().getBody().toString();
    CJsonObject reqCont(content);
    CJsonObject respObj;

    int iPort;
    if (!parseParamInfo<int>(reqCont, con, Label::PORT, iPort)) {
        Errorf("param not find port.");
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    XBusPort *pXBusPort = XBusPort::Inst(iPort);
    if (pXBusPort == nullptr) {
        Errorf("port error: %d", iPort);
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    auto rTestHandler = [&](int port) {
        XBusPort *pXBusPort = XBusPort::Inst(port);
        pXBusPort->ClearAlarm();
    };
    std::thread th(rTestHandler, iPort);
    th.detach();

    respObj.SetSucceed();
    con.getResponse().body = Slice(respObj.ToString());
}

//获取所有电池组和电池节列表
void getAllBatListHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    respObj.AddEmptySubArray(Label::DATA);

    BatManager *pBatManager = BatManager::Inst();
    for (int grpIdx = 0; grpIdx < XBUS_MAX_GROUP_NUM; grpIdx++) {
        XBatGroup *pGroup = pBatManager->GetGroup(grpIdx);
        if (pGroup != nullptr) {
            CJsonObject gObj;
            gObj.Add(Label::GROUP, grpIdx);
            gObj.AddEmptySubArray(Label::BAT_LIST);

            int iBatIndex = 1;
            for (int iPort = 0; iPort < 4; iPort++) {
                std::vector <T_RInfo> vctRInfo;
                pGroup->GetRInfoList(iPort, vctRInfo);
                for (T_RInfo r : vctRInfo) {
                    gObj[Label::BAT_LIST].Add(iBatIndex);
                    iBatIndex++;
                }
            }
            respObj[Label::DATA].Add(gObj);
        }
    }
    respObj.SetSucceed();
    con.getResponse().body = Slice(respObj.ToString());
}

//获取历史数据
void getHistoryDataHandler(const HttpConnPtr &con) {
    CJsonObject respObj;

    string time_start = con.getRequest().getArg(Label::TIME_START);
    string time_end = con.getRequest().getArg(Label::TIME_END);
    string type = con.getRequest().getArg(Label::N_TYPE);
    if (time_start.empty() || time_end.empty() || type.empty()) {
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }
    int iStartTime = DecStringToInt(time_start);
    int iEndTime = DecStringToInt(time_end);
    int iType = DecStringToInt(type);
    BatManager *pBatManager = BatManager::Inst();

    int data_cnt = 0;
    int total = 0;
    string context = "{\"error_code\":\"00\",\"error_msg\":\"Succeed\",\"data\":{\"type\":" + to_string(iType) + ",";
    switch (iType) {
        case 0://组电压
        case 1://组电流
        {
            string groupStr = con.getRequest().getArg(Label::GROUP_LIST);
            if (groupStr.empty()) {
                respObj.SetFail(ERROR_PARAM_ERROR);
                con.getResponse().body = Slice(respObj.ToString());
                return;
            }
            context += "\"group_list\":[";
            vector <string> vStr;
            vStr = SplitString(groupStr, "-");
            if (vStr.size() == 0) {
                vStr.push_back(groupStr);
            }
            pBatManager->GetGroupHistoryList(context, iStartTime, iEndTime, vStr, iType, data_cnt, total);
            break;
        }
        case 2://电压
        case 3://内阻
        case 4://温度
        {
            string batStr = con.getRequest().getArg(Label::BAT_LIST);
            if (batStr.empty()) {
                respObj.SetFail(ERROR_PARAM_ERROR);
                con.getResponse().body = Slice(respObj.ToString());
                return;
            }
            context += "\"bat_list\":[";

            string patternGroup = "-";
            vector <string> vStr;
            vStr = SplitString(batStr, patternGroup);
            if (vStr.size() == 0) {
                vStr.push_back(batStr);
            }
            pBatManager->GetBatHistoryList(context, iStartTime, iEndTime, vStr, iType, data_cnt, total);
            break;
        }
        default:
            respObj.SetFail(ERROR_PARAM_ERROR);
            con.getResponse().body = Slice(respObj.ToString());
            return;
    }

    context += "], \"data_cnt\":" + to_string(data_cnt) + ", \"total\":" + to_string(total) + "}}";
    con.getResponse().body = Slice(context);
}

//导出历史数据
void exportHistoryDataHandler(const HttpConnPtr &con) {
    HttpResponse &resp = con.getResponse();
    string strDateTime = GetSystemTime();
    string strTemp = StripString(StripString(strDateTime, "-"), ":");
    string strExpDate = StripString(strTemp, " ");
    string fpath = "/tmp/HistoryData_" + strExpDate + ".csv";

    //获取查询参数值 组号 开始时间 结束时间 要判断下
    string time_start = con.getRequest().getArg(Label::TIME_START);
    string time_end = con.getRequest().getArg(Label::TIME_END);
    string type = con.getRequest().getArg(Label::N_TYPE);

    if (time_start.empty() || time_end.empty() || type.empty()) {
        resp.clear();
        resp.headers["Content-Type"] = "application/octet-stream";
        resp.headers["Content-Disposition"] = "attachment; filename=HistoryData_" + strExpDate + ".csv";
        resp.setStatus(200, "OK");

        WriteFile(fpath, "");
        con.sendFile(fpath);
        ExecCmdWithoutResult("rm -rf " + fpath);
        return;
    }
    int iStartTime = DecStringToInt(time_start);
    int iEndTime = DecStringToInt(time_end);
    int iType = DecStringToInt(type);
    BatManager *pBatManager = BatManager::Inst();

    string context = "";
    switch (iType) {
        case 0://组电压
        case 1://组电流
        {
            string groupStr = con.getRequest().getArg(Label::GROUP_LIST);
            if (groupStr.empty()) {
                break;
            }
            map<unsigned int, vector<T_GroupHistoryData>> mHistory;
            vector <string> vStr;
            vStr = SplitString(groupStr, "-");
            if (vStr.size() == 0) {
                vStr.push_back(groupStr);
            }
            pBatManager->ExportGroupHistory(mHistory, iStartTime, iEndTime, vStr, iType);

            context = iType == 0 ? "电压\n" : "电流\n ";
            vector<int> groups;
            for (int i = 0; i < vStr.size(); i++) {
                string s = vStr[i];
                int iGroup = DecStringToInt(s);
                groups.push_back(iGroup);
                context += ",组" + to_string(iGroup + 1);
            }
            context += "\n";

            char tempChar[15];
            for (auto iter = mHistory.begin(); iter != mHistory.end(); iter++) {
                context += TimestampToString((time_t)(iter->first), 0);
                for (int &group : groups) {
                    context += ",";
                    for (T_GroupHistoryData gData : iter->second) {
                        if (gData.group == group && gData.value > ERROR_DATA_VALUE) {
                            memset(tempChar, 0, 15);
                            if (iType == 0) {
                                sprintf(tempChar, "%.3f", gData.value);
                            } else {
                                sprintf(tempChar, "%.2f", gData.value);
                            }
                            context += tempChar;
                            break;
                        }
                    }
                }
                context += "\n";
                if (context.length() > 100000) {
                    WriteFileAdd(fpath, context);
                    context = "";
                }
            }
            break;
        }
        case 2://电压
        case 3://内阻
        case 4://温度
        {
            string batStr = con.getRequest().getArg(Label::BAT_LIST);
            if (batStr.empty()) {
                break;
            }

            vector <string> batVct;
            batVct = SplitString(batStr, "-");
            if (batVct.size() == 0) {
                batVct.push_back(batStr);
            }
            if (iType == 2) {
                context = "电压\n";
            } else if (iType == 3) {
                context = "内阻\n";
            } else {
                context = "温度\n";
            }

            vector <T_BatHistoryData> vBat;
            map<unsigned int, vector<T_BatHistoryData>> mHistory;
            for (int i = 0; i < batVct.size(); i++) {
                string s = batVct[i];
                vector <string> vStr;
                vStr = SplitString(s, "_");
                if (vStr.size() < 2) {
                    continue;
                }
                T_BatHistoryData bData;
                bData.group = DecStringToInt(vStr[0]);
                bData.batIndex = DecStringToInt(vStr[1]);
                context += ",组" + to_string(bData.group + 1) + "-编号" + vStr[1];
                vBat.push_back(bData);
            }
            pBatManager->ExportBatHistory(mHistory, iStartTime, iEndTime, batVct, iType);
            context += "\n";

            char tempChar[15];
            for (auto iter = mHistory.begin(); iter != mHistory.end(); iter++) {
                context += TimestampToString((time_t)(iter->first), 0);
                for (T_BatHistoryData &bat : vBat) {
                    context += ",";
                    for (T_BatHistoryData &bData : iter->second) {
                        if (bData.group == bat.group && bData.batIndex == bat.batIndex && bData.value > ERROR_DATA_VALUE) {
                            memset(tempChar, 0, 15);
                            if (iType == 2) {
                                sprintf(tempChar, "%.3f", bData.value);
                            } else if (iType == 3) {
                                sprintf(tempChar, "%.2f", bData.value);
                            } else {
                                sprintf(tempChar, "%.1f", bData.value);
                            }
                            context += tempChar;
                            break;
                        }
                    }
                }
                context += "\n";
                if (context.length() > 100000) {
                    WriteFileAdd(fpath, context);
                    context = "";
                }
            }
            break;
        }
        default:
            break;
    }

    resp.clear();
    resp.headers["Content-Type"] = "application/octet-stream";
    resp.headers["Content-Disposition"] = "attachment; filename=HistoryData_" + strExpDate + ".csv";
    resp.setStatus(200, "OK");

    WriteFileAdd(fpath, context);
    con.sendFile(fpath);
    ExecCmdWithoutResult("rm -rf " + fpath);
}

