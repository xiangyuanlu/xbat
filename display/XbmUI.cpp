#include "XbmUI.h"

#include <string.h>


#include "../common/time_util.h"
#include "../web_server/component/net_manage.h"
#include "../bats/bat_manager.h"
#include "../bats/xbus/xbus_port.h"


XbmUI::XbmUI()
{
    WindowManager *wm = WindowManager::GetInstance();


    this->wMain = wm->CreateWindow("MainWindow");
    this->lbMain = new ListBox(this->wMain, 0, 0, 128, 32, true);
    this->lbMain->AddItem("[1]实时告警");
    this->lbMain->AddItem("[2]实时数据");
    this->lbMain->AddItem("[3]自动编址");
    this->lbMain->AddItem("[4]内阻测试");
    this->lbMain->AddItem("[5]网络设置");

    this->lbMain->AddEventHandler(this);
    this->wMain->AddWidget(this->lbMain);

    this->wLV1 = wm->CreateWindow("GroupInput");
    this->wLV1->SetParent(this->wMain);

    this->teLV1 = new TextEdit(this->wLV1, 0, 0, 128, 16);
    this->teLV1->SetTipMessage("输入组号:");
    this->teLV1->SetMaxInputLength(2);
    this->teLV1->AddEventHandler(this);

    this->lTip=new widget::Label(this->wLV1, 0, 16, 128, 16);
    this->wLV1->AddWidget(this->teLV1);
    this->wLV1->AddWidget(this->lTip);


    wAutoScroll=wm->CreateWindow("AutoScroll");
    wAutoScroll->SetParent(this->wLV1);
    tScroll=new ListAutoScroll(this->wAutoScroll, 0, 0, 128, 32);
    wAutoScroll->AddWidget(tScroll);


    //2 菜单
    //////////////////////////////////////////////
    this->wLV2 = wm->CreateWindow("LV2");
    this->wLV2->SetParent(this->wMain);
    this->lbLV2 = new ListBox(this->wLV2, 0, 0, 128, 32, true);
    this->lbLV2->AddItem("概览数据");
    this->lbLV2->AddItem("详情数据");
    this->lbLV2->AddEventHandler(this);
    this->wLV2->AddWidget(this->lbLV2);

    this->wBatGrp = wm->CreateWindow("BatGroup");
    this->wBatGrp->SetParent(this->wLV2);
    this->teBatGrp = new TextEdit(this->wBatGrp, 0, 0, 128, 16);
    this->teBatGrp->SetTipMessage("电池组号:");
    this->teBatGrp->SetMaxInputLength(2);
    this->teBatGrp->AddEventHandler(this);

    this->lBatGrp=new widget::Label(this->wBatGrp, 0, 16, 128, 16);
    this->wBatGrp->AddWidget(this->teBatGrp);
    this->wBatGrp->AddWidget(this->lBatGrp);

    this->wBatNum = wm->CreateWindow("BatNum");
    this->wBatNum->SetParent(this->wBatGrp);
    this->teBatNum = new TextEdit(this->wBatNum, 0, 0, 128, 16);
    this->teBatNum->SetTipMessage("电池编号:");
    this->teBatNum->SetMaxInputLength(3);
    this->teBatNum->AddEventHandler(this);

    this->lBatNum=new widget::Label(this->wBatNum, 0, 16, 128, 16);
    this->wBatNum->AddWidget(this->teBatNum);
    this->wBatNum->AddWidget(this->lBatNum);


    this->wLV2_1 = wm->CreateWindow("LV2_1");
    this->wLV2_1->SetParent(this->wLV2);
    this->lbLV2_1 = new ListBox(this->wLV2_1, 0, 0, 128, 32, true);
    this->lbLV2_1->AddItem("环境温度");
    this->lbLV2_1->AddItem("电池组信息");
    this->lbLV2_1->AddEventHandler(this);
    this->wLV2_1->AddWidget(this->lbLV2_1);

    wTemparature=wm->CreateWindow("Temprature");
    wTemparature->SetParent(this->wLV2_1);
    tsTemparature=new ListAutoScroll(this->wTemparature, 0, 0, 128, 32);
    wTemparature->AddWidget(tsTemparature);


    ///////自动编组
    this->wPortSel = wm->CreateWindow("PortSelect");
    this->wPortSel->SetParent(this->wMain);
    this->tePortSel = new TextEdit(this->wPortSel, 0, 0, 128, 16);
    this->tePortSel->SetTipMessage("端口编号:");
    this->tePortSel->SetMaxInputLength(2);
    this->tePortSel->AddEventHandler(this);

    this->lPortSel=new widget::Label(this->wPortSel, 0, 16, 128, 16);
    this->wPortSel->AddWidget(this->tePortSel);
    this->wPortSel->AddWidget(this->lPortSel);
    
    

    ///内阻测试
    this->wRTest = wm->CreateWindow("RTest");
    this->wRTest->SetParent(this->wMain);
    this->teRTest = new TextEdit(this->wRTest, 0, 0, 128, 16);
    this->teRTest->SetTipMessage("输入组号:");
    this->teRTest->SetMaxInputLength(2);
    this->teRTest->AddEventHandler(this);

    this->lRTest=new widget::Label(this->wRTest, 0, 16, 128, 16);
    this->wRTest->AddWidget(this->teRTest);
    this->wRTest->AddWidget(this->lRTest);


    //密码输入
    /////////////////////////////////////
    this->wPasswd = wm->CreateWindow("Password");
    this->wPasswd->SetParent(this->wMain);

    this->tePasswd = new TextEdit(this->wPasswd, 0, 15, 128, 16);
    this->tePasswd->SetTipMessage("  ");
    this->tePasswd->SetMaxInputLength(6);
    this->tePasswd->SetPassword(true);
    this->tePasswd->AddEventHandler(this);
    this->wPasswd->AddWidget(this->tePasswd);

    this->lPasswd = new widget::Label(this->wPasswd, 0, 0, 128, 16);
    this->lPasswd->SetText("请输入密码");
    this->wPasswd->AddWidget(this->lPasswd);

    this->wNet = wm->CreateWindow("Net");
    this->wNet->SetParent(this->wMain);
    this->lbNet = new ListBox(this->wNet, 0, 0, 128, 32, true);
    this->lbNet->AddItem("IP地址");
    this->lbNet->AddItem("子网掩码");
    this->lbNet->AddItem("默认网关");
    this->lbNet->AddItem("重置白名单");
    this->lbNet->AddEventHandler(this);
    this->wNet->AddWidget(this->lbNet);

    //IPAddress
    this->wIP = wm->CreateWindow("IPAddress");
    this->wIP->SetParent(this->wNet);
    this->teIP = new IPEdit(this->wIP, 0, 15, 128, 16);
    this->teIP->AddEventHandler(this);
    this->wIP->AddWidget(this->teIP);
    this->lIP = new widget::Label(this->wIP, 0, 0, 128, 16);
    this->lIP->SetText("输入IP:");
    this->wIP->AddWidget(this->lIP);

    // mask
    this->wMask = wm->CreateWindow("Mask");
    this->wMask->SetParent(this->wNet);
    this->teMask = new IPEdit(this->wMask, 0, 15, 128, 16);
    this->teMask->AddEventHandler(this);
    this->wMask->AddWidget(this->teMask);
    this->lMask = new widget::Label(this->wMask, 0, 0, 128, 16);
    this->lMask->SetText("输入子网掩码:");
    this->wMask->AddWidget(this->lMask);
    //Gateway
    this->wGateway = wm->CreateWindow("Gateway");
    this->wGateway->SetParent(this->wNet);
    this->teGateway = new IPEdit(this->wGateway, 0, 15, 128, 16);
    this->teGateway->AddEventHandler(this);
    this->wGateway->AddWidget(this->teGateway);
    this->lGateway = new widget::Label(this->wIP, 0, 0, 128, 16);
    this->lGateway->SetText("输入网关:");
    this->wGateway->AddWidget(this->lGateway);

    this->wWhiteList = wm->CreateWindow("WhiteList");
    this->wWhiteList->SetParent(this->wNet);
    this->teWhiteList = new TextEdit(this->wWhiteList, 0, 0, 128, 16);
    this->teWhiteList->SetTipMessage("确认重置白名单");
    this->teWhiteList->SetMaxInputLength(0);
    this->teWhiteList->AddEventHandler(this);
    this->lWhiteList=new widget::Label(this->wWhiteList, 0, 16, 128, 16);
    this->wWhiteList->AddWidget(this->teWhiteList);
    this->wWhiteList->AddWidget(this->lWhiteList);


    this->wNetSetResult= wm->CreateWindow("NetSet");
    this->wNetSetResult->SetParent(this->wNet);
    this->lNetSetResult = new widget::Label(this->wNetSetResult, 0,8, 128, 16);
    this->wNetSetResult->AddWidget(this->lNetSetResult);
}


void XbmUI::getNetWorkInfo() {
    NetManager netManager;
    netManager.searchNetConfig();
    S_NetConfig netConfig = netManager.getNetConfigs();

    string result = "000.000.000.000";
    if (netConfig.m_sInterfaceId.size() == 0) {
        return ;
    }
    ipaddress= netManager.IpFormat(netConfig.m_sIp);
    netmask=netManager.IpFormat(netConfig.m_sNetmask);
    gateway=netManager.IpFormat(netConfig.m_sGateway);
}

int XbmUI::setNetConfig() {
    NetManager netManager;
    netManager.searchNetConfig();
    S_NetConfig netConfig = netManager.getNetConfigs();

    if (netConfig.m_sInterfaceId.size() == 0) {
       
        return 1 ;
    }
    //校验IP值是否正确
    if (!netManager.IpCheck(ipaddress)) {
        return 2 ;
    }
    if (!netManager.IpCheck(netmask)) {
        return 2 ;
    }
    if (!netManager.IpCheck(gateway)) {
        return 2 ;
    }
    netConfig.m_sIp = ipaddress;
    netConfig.m_sNetmask = netmask;
    netConfig.m_sGateway = gateway;

    if (netManager.setNetConfig(netConfig)) {
        return 0;
    } else {
        return 3;
    }
}

int XbmUI::parseInt(const char* txt){

    if (txt[0]==0) return -1;

    int val=txt[0]-'0';
    int index=1;
    while (txt[index]!=0)
    {
        val=val*10+(txt[index]-'0');
        index++;
    }
    return val;
    
}
void XbmUI::OnItemSelected(Widget *w, int index)
{
    if (w == this->lbMain)
    {
        switch (index)
        {
        case 0:
            this->menuLevel = 1;
            this->lTip->SetText("");
            this->teLV1->ClearText();
            this->wLV1->Show();
            break;
        case 1:
            this->menuLevel = 2;
            this->wLV2->Show();
            break;
        case 2:
            this->menuLevel = 3;
            this->lPasswd->SetText("请输入密码");
            this->tePasswd->ClearText();
            this->wPasswd->Show();
            break;
        case 3:
            this->menuLevel = 4;
            this->lPasswd->SetText("请输入密码");
            this->tePasswd->ClearText();
            this->wPasswd->Show();
            break;
        case 4:
            this->menuLevel = 5;
            this->lPasswd->SetText("请输入密码");
            this->tePasswd->ClearText();
            this->wPasswd->Show();
            break;
        default:
            break;
        }
    }
    else if (w == this->lbNet)
    {
        switch (index)
        {
        case 0: //设置IP
            //TODO::获取当前地址,设置IP
            this->teIP->SetIP(ipaddress.c_str());
            this->wIP->Show();
            break;
        case 1: //设置掩码
            this->teMask->SetIP(netmask.c_str());
            this->wMask->Show();
            break;
        case 2: //设置网关
            this->teGateway->SetIP(gateway.c_str());
            this->wGateway->Show();
            break;
        case 3: //重置白名单
            this->wWhiteList->Show();
            break;
        default:
            break;
        }
    }
    else if (w == this->lbLV2)
    {
        switch (index)
        {
        case 0: //概览数据
            this->wLV2_1->Show();
            break;
        case 1: //详情数据
            lBatGrp->SetText("");
            this->teBatGrp->ClearText();
            wBatGrp->Show();
            break;
        }
    }
    else if (w == this->lbLV2_1)
    {
        switch (index)
        {
        case 0: //环境温度
           {
                BatManager *pBatMng = BatManager::Inst();
                T_EnvStatus envStatus;
                pBatMng->GetEnvStatus(envStatus);
                tsTemparature->ClearItems();
                tsTemparature->StartScroll();
                char buf[20];
                if (envStatus.fT1 <= ERROR_DATA_VALUE) {
                    tsTemparature->AddItem("T1(℃)","未知");
                } else {
                    memset(buf, 0, sizeof(char)*20);
                    sprintf(buf, "%.1f", envStatus.fT1);
                    tsTemparature->AddItem("T1(℃)",buf);
                }

                if (envStatus.fT2 <= ERROR_DATA_VALUE) {
                    tsTemparature->AddItem("T2(℃)","未知");
                } else {
                    memset(buf, 0, sizeof(char)*20);
                    sprintf(buf, "%.1f", envStatus.fT2);
                    tsTemparature->AddItem("T2(℃)",buf);
                }
                wTemparature->Show();
           }
            break;
        case 1: //电池组信息
            {
                std::vector<T_GroupStatus> vctGroupStatus;
                std::vector<T_GroupInfo> vctGroupInfo;

                BatManager *pBatMnger = BatManager::Inst();
                for (int i = 0; i < XBUS_MAX_GROUP_NUM; i++) {
                    XBatGroup *pGroup = pBatMnger->GetGroup(i);
                    if (pGroup != nullptr) {
                        T_GroupStatus groupStatus;
                        pGroup->GetGroupStatus(groupStatus);
                        vctGroupStatus.push_back(groupStatus);
                        T_GroupInfo tGroupInfo;
                        pGroup->GetGroupInfo(tGroupInfo);
                        vctGroupInfo.push_back(tGroupInfo);
                    }
                }
                int groupCnt = vctGroupStatus.size();
                tScroll->StartScroll();
                tScroll->ClearItems();
                tScroll->SetItemWidth(128/2+32);
                if(groupCnt>0){

                    for (int i = 0; i < groupCnt; i++) {
                        T_GroupStatus &groupStatus = vctGroupStatus[i];
                        T_GroupInfo &groupInfo = vctGroupInfo[i];
                        //组1:1节 12.0V 5.1A 充电 容量60%
                        tScroll->AddItem("组号",to_string(groupStatus.iGroupIndex + 1).c_str());
                        tScroll->AddItem("节数",to_string(groupInfo.iRCnt).c_str());

                        char buf[20];
                        memset(buf, 0, sizeof(char) * 20);
                        sprintf(buf, "%.1f", groupStatus.fV);
                        tScroll->AddItem("电压V",buf);

                        if (groupStatus.fI <= ERROR_DATA_VALUE) {
                            tScroll->AddItem("电流A","NA");
                        } else {
                            memset(buf, 0, sizeof(char) * 20);
                            sprintf(buf, "%.1f", groupStatus.fI);
                            tScroll->AddItem("电流A",buf);
                        }
                        if (groupStatus.eChargeStatus == BAT_STATUS_DISCHARGE) {
                            tScroll->AddItem("状态", "放电");
                        }else if (groupStatus.eChargeStatus == BAT_STATUS_CHARGE_FC) {
                            tScroll->AddItem("状态", "浮充");
                        }else if (groupStatus.eChargeStatus == BAT_STATUS_CHARGE_JC) {
                            tScroll->AddItem("状态", "均充");
                        }else{
                            tScroll->AddItem("状态", "未知");
                        }

                        if (groupInfo.fIStd >= 0) {
                            if (groupStatus.iRemainVolume <= 100 && groupStatus.iRemainVolume >= 0) {
                                int iTemp = 100 - groupStatus.iRemainVolume;
                                tScroll->AddItem("剩余容量%",to_string(groupStatus.iRemainVolume).c_str());
                                tScroll->AddItem("已放容量%",to_string(iTemp).c_str());
                            } else if (groupStatus.iRemainVolume > 100) {
                                tScroll->AddItem("剩余容量%","100");
                                tScroll->AddItem("已放容量%","0");
                            } else {
                                tScroll->AddItem("剩余容量%","-");
                                tScroll->AddItem("已放容量%","-");
                            }

                            if (groupStatus.iRemainTime >= 0) {
                                tScroll->AddItem("剩余时间Min",to_string(groupStatus.iRemainTime).c_str());
                            } else {
                                tScroll->AddItem("剩余时间Min","-");
                            }
                        } else {
                            tScroll->AddItem("剩余容量%","-");
                            tScroll->AddItem("已放容量%","-");
                            tScroll->AddItem("剩余时间Min","-");
                        }
                    }
                }else{
                    tScroll->AddItem("电池组信息","不存在");
                }
                wAutoScroll->SetParent(this->wLV2_1);
                wAutoScroll->Show();
            }
            break;
        }
    }
}

void XbmUI::OnInputFinished(Widget *w, char *txt)
{
    if (w == this->tePasswd) //密码确认输入
    {
        if (!strcmp(txt, "4321"))
        {
            switch (this->menuLevel)
            {
            case 3:
                {
                    this->lPortSel->SetText("");
                    this->tePortSel->ClearText();
                    wPortSel->Show();
                }
                break;
            case 4:
            {
                this->lRTest->SetText("");
                this->teRTest->ClearText();
                wRTest->Show();
                break;
            }
            case 5:
                //获取网络信息
                getNetWorkInfo();
                this->wNet->Show();
                break;

            default:
                break;
            }
        }
        else //提示密码输入有误
        {
            this->lPasswd->SetText("密码无效 :-(");
        }
    }else if(w==this->teLV1){

        int grpNum=parseInt(txt);
        if(grpNum<0 || grpNum>XBUS_MAX_GROUP_NUM){
            this->lTip->SetText("输入非法 :-(");
            return;
        }

        BatManager *pBatMng = BatManager::Inst();
        std::vector<T_AlarmHistory> vctAlarm;
        //组号为0，查询环境温度告警及端口通讯故障告警
        if (grpNum == 0) {
            pBatMng->GetEnvAlarmList(vctAlarm);
            for (int i = 0; i < XBUS_MAX_COM_NUM; i++) {
                XBusPort *pPort = XBusPort::Inst(i);
                pPort->GetAlarmList(vctAlarm);
            }
        } else {
            //查询单个组  注 输入从1开始  取数据从0开始
            XBatGroup *pGroup = pBatMng->GetGroup(grpNum-1);
            if (pGroup == nullptr) {
                Errorf("pGroup = nullptr. iGroup = %d", grpNum);
                this->lTip->SetText("无数据");
                return;
            }
            pGroup->GetAlarmList(vctAlarm);
        }

        tScroll->StartScroll();
        tScroll->ClearItems();
        tScroll->SetItemWidth(160/2+32);
        int alarmNum=0;
        for (auto &alarm : vctAlarm) {
            if (alarm.iRestoreTime != 0) {
                continue;
            }

            string content = "";
            if (alarm.iGroupIndex != XBUS_MAX_GROUP_NUM) {
                content += to_string(alarm.iGroupIndex+1);
                if (alarm.iSensorIndex != 0) {
                    content += "-" + to_string(alarm.iSensorIndex);
                }
                switch (alarm.iSensorType) {
                    case SENSOR_R:
                        if (alarm.iSensorIndex != 0) {
                            content += "内阻";
                        }
                        break;
                    case SENSOR_I:
                        content += "电流";
                        break;
                    case SENSOR_V:
                        content += "电压";
                        break;
                    default:
                        break;
                }
            } else {
                if (alarm.iAlarmType == ALARM_T_ENV_TOO_LARGE || alarm.iAlarmType == ALARM_T_ENV_TOO_SMALL) {
                    if (alarm.iSensorIndex != 0) {
                        content = "环境温度-" + to_string(alarm.iSensorIndex);
                    }
                } else if (alarm.iAlarmType == ALARM_PORT_COMMUNICATION_EXCEPTION) {
                    content = "端口-" + to_string(alarm.iPortIndex+1);
                }
            }

            string alarmCon = GetAlarmString((E_ALARM_TYPE) alarm.iAlarmType);
            vector <string> vStr;
            vStr = SplitString(alarmCon, "|");
            if (alarmCon.size() > 0 && vStr.size() == 0) {
                vStr.push_back(alarmCon);
            }

            char buf[30];
            memset(buf,0, sizeof(char) * 30);
            //0x40 温度告警 精度0.1
            if (alarm.iAlarmType > ALARM_T_START && alarm.iAlarmType < ALARM_T_MAX) {
                if (vStr.size() > 1) {
                    sprintf(buf, "%.1f%s", alarm.fAlarmValue, vStr[1].c_str());
                } else {
                    sprintf(buf, "%.1f", alarm.fAlarmValue);
                }
            } else if (alarm.iAlarmType > ALARM_V_START && alarm.iAlarmType < ALARM_V_MAX) {
                if (vStr.size() > 1) {
                    sprintf(buf, "%.3f%s", alarm.fAlarmValue, vStr[1].c_str());
                } else {
                    sprintf(buf, "%.3f", alarm.fAlarmValue);
                }
            } else {
                if (vStr.size() > 1) {
                    sprintf(buf, "%.2f%s", alarm.fAlarmValue, vStr[1].c_str());
                } else {
                    sprintf(buf, "%.2f", alarm.fAlarmValue);
                }
            }

            if (vStr.size() >= 1) {
                content+=vStr[0];
                //分生2行显示
                char line1[80];
                int line1Len=0;
                int cNum1=0;
                int cNum2=0;
                char line2[80];
                int line2Len=0;
                char *c=(char*)content.c_str();

                while(*c!='\0'){
                    if(line1Len<40 && cNum1<12 ){ //最大12个字符 汉字占2个

                       if(((*c) &0x80)==0){ //单字节
                            line1[line1Len]=*c;
                            line1Len++;
                            c++;
                            cNum1++;
                       }else if( ((*c) &0xe0) ==0xc0) { //双字节
                            line1[line1Len]=*c;
                            c++;
                            line1[line1Len+1]=*c;
                            c++;
                            line1Len+=2;
                            cNum1+=2;
                       }else if(((*c) &0xf0) ==0xe0){ //三字节
                            line1[line1Len]=*c;
                            c++;
                            line1[line1Len+1]=*c;
                            c++;
                            line1[line1Len+2]=*c;
                            c++;
                            line1Len+=3;
                            cNum1+=2;
                       }
                    }else{
                        line1[line1Len]=0;

                        if(((*c) &0x80)==0){ //单字节
                            line2[line2Len]=*c;
                            line2Len++;
                            c++;
                            cNum2++;
                       }else if( ((*c) &0xe0) ==0xc0) { //双字节
                            line2[line2Len]=*c;
                            c++;
                            line2[line2Len+1]=*c;
                            c++;
                            line2Len+=2;
                            cNum2+=2;
                       }else if(((*c) &0xf0) ==0xe0){ //三字节
                            line2[line2Len]=*c;
                            c++;
                            line2[line2Len+1]=*c;
                            c++;
                            line2[line2Len+2]=*c;
                            c++;
                            line2Len+=3;
                            cNum2+=2;
                       }
                    }
                }
                line2[line2Len]=0;

                tScroll->AddItem(line1,line2);
                
                tScroll->AddItem("触发值",buf);
                
            }
            alarmNum++;
        }
        if(alarmNum>0){
            wAutoScroll->SetParent(this->wLV1);
            wAutoScroll->Show();
        }else{
             this->lTip->SetText("无数据");
        }
    }else if(w==this->teBatGrp){
        int grpNum=parseInt(txt);
        if(grpNum > XBUS_MAX_GROUP_NUM || grpNum <= 0){
            lBatGrp->SetText("输入非法");
        }else{
            m_iGroupIndex=grpNum;
            lBatNum->SetText("");
            this->teBatNum->ClearText();
            wBatNum->Show();
        }
    }else if(w==this->teBatNum){
        int batNum=parseInt(txt);
        if (batNum <= 0 || batNum>XBUS_MAX_BAT_INDEX) {
            lBatNum->SetText("输入非法");
            return;
        }

        std::vector <T_RStatus> vctRStatus;

        BatManager *pBatMnger = BatManager::Inst();
        //注 m_iGroupIndex 显示输入从 1开始  但获取数据从0开始
        XBatGroup *pGroup = pBatMnger->GetGroup(m_iGroupIndex - 1);
        if (pGroup == nullptr) {
           lBatNum->SetText("输入非法");
            return;
        }
        S_Page page;
        page.number = 1;
        page.size = 160;
        int total;
        pGroup->GetRStatusList(vctRStatus, page, total);

        tScroll->StartScroll();
        tScroll->ClearItems();
        tScroll->SetItemWidth(-1);
        bool infoGet=false;

        for (int i = 0; i < vctRStatus.size(); i++) {
            T_RStatus &rStatus = vctRStatus[i];
            if (rStatus.iIndex == batNum) {

                infoGet=true;
                tScroll->AddItem("组号",to_string(m_iGroupIndex).c_str());
                tScroll->AddItem("编号",to_string(rStatus.iIndex).c_str());

                char buf[20];
                memset(buf, 0, sizeof(char) * 20);
                sprintf(buf, "%.3f", rStatus.fV);
                tScroll->AddItem("电压V",buf);

                memset(buf, 0, sizeof(char) * 20);
                sprintf(buf, "%.1f", rStatus.fT);
                tScroll->AddItem("温度℃",buf);

                if (rStatus.fR <= ERROR_DATA_VALUE) {
                    tScroll->AddItem("内阻mΩ","未知");
                } else {
                    memset(buf, 0, sizeof(char) * 20);
                    sprintf(buf, "%.2f", rStatus.fR);
                     tScroll->AddItem("内阻mΩ",buf);
                }
                if(rStatus.iSOH>=0 && rStatus.iSOH <=100){
                    tScroll->AddItem("SOH%",to_string(rStatus.iSOH).c_str());
                }else{
                    tScroll->AddItem("SOH%","未知");
                }
                if(rStatus.iRemainVolume>=0 && rStatus.iRemainVolume <=100){
                    tScroll->AddItem("剩余容量%",to_string(rStatus.iRemainVolume).c_str());
                }else{
                    tScroll->AddItem("剩余容量%","未知");
                }
            }
        }
        if(infoGet==false){

            tScroll->AddItem("电池信息","无");
        }
        wAutoScroll->SetParent(this->wBatNum);
        wAutoScroll->Show();
    }else if(w==tePortSel){
        int port=parseInt(txt);
         if (port <= 0 || port > XBUS_MAX_COM_NUM){
            lPortSel->SetText("输入非法");
            return;
        }
        XBusPort *pXBusPort = XBusPort::Inst(port-1);
        int R_cnt = 0, I_cnt = 0, V_cnt = 0;
        E_PORT_ADDRESS_STATUS status = pXBusPort->GetAddressStatus();
        E_BAT_STATUS bStatus = BatManager::Inst()->GetStatus();
        if (status != PORT_ADDRESSING && bStatus == BAT_IDLE) {
            //自动编址之前  删除包含端口的组
            lPortSel->SetText("编址中...");
            BatManager::Inst()->DeleteGroupByPort(port-1);
            pXBusPort->AutoAddressing();
            pXBusPort->GetRICnt(R_cnt, I_cnt, V_cnt);
            string tempStr = "";
            if (pXBusPort->GetAddressStatus() == PORT_ADDRESSED) {
                tempStr = "√,R:";
            } else {
                tempStr = "×,R:";
            }
            tempStr += to_string(R_cnt) + ",I:";
            tempStr += to_string(I_cnt);
            if (V_cnt > 0) {
                tempStr += ",V:" +  to_string(V_cnt);
            }
            lPortSel->SetText(tempStr.c_str());

        } else {
            lPortSel->SetText("编址失败");
        }
    }else if(w==teRTest){

        int iGroup = parseInt(txt);
        if (iGroup <= 0 || iGroup > XBUS_MAX_GROUP_NUM){
            Errorf("group invalid");
            lRTest->SetText("输入非法");
            return;
        }

        BatManager *pBatMng = BatManager::Inst();
        if (pBatMng->GetStatus() == BAT_R_TEST) {
            lRTest->SetText("测试中,请稍后");
            return;
        }

        XBatGroup *pGroup = pBatMng->GetGroup(iGroup-1);
        if (pGroup == nullptr) {
            lRTest->SetText("内阻测试失败");
            Errorf("pGroup null");
            return;
        }
        lRTest->SetText("内阻测试中..");
        auto rTestHandler = [&](int iGroupIndex) {
            BatManager *batMng = BatManager::Inst();
            XBatGroup *group = batMng->GetGroup(iGroupIndex);
            group->MeasureAllR();
            lRTest->SetText("内阻测试成功");
        };
        std::thread th(rTestHandler, iGroup - 1);
        th.detach();
    }else if(w==teIP){
        ipaddress=string(txt);
        int r=setNetConfig();
        if(r == 0){
            lNetSetResult->SetText("设置成功");
        }else{
            lNetSetResult->SetText("设置失败");
        }
        wNetSetResult->Show();
    }else if(w==teMask){
        netmask=string(txt);
        int r=setNetConfig();
        if(r==0){
            lNetSetResult->SetText("设置成功");
        }else{
            lNetSetResult->SetText("设置失败");
        }
        wNetSetResult->Show();
    }else if(w==teGateway){
        gateway=string(txt);
        int r=setNetConfig();
        if(r==0){
            lNetSetResult->SetText("设置成功");
        }else{
            lNetSetResult->SetText("设置失败");
        }
        wNetSetResult->Show();
    } else if(w==teWhiteList) {
        BatManager *pBatMng = BatManager::Inst();
        pBatMng->DelAllWhiteList();
        lNetSetResult->SetText("白名单重置成功");
        wNetSetResult->Show();
    }
}
void XbmUI::Run()
{
    WindowManager *wm = WindowManager::GetInstance();
    wm->Run();
    this->wMain->Show();
}