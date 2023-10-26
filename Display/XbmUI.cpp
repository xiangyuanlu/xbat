#include "XbmUI.h"
#include <Network.h>
#include <string.h>
#include <G3000Manager.h>
#include <Transfer/XbusManager.h>
#include <GroupManager.h>
#include <AlarmManager.h>
#include <UtilString.h>
#include <ConfigSystem.h>
#include <UtilTime.h>
#include <ConfigLanguage.h>
#include <spdlog/spdlog.h>

using namespace Xbat;
using namespace Xbat::Transfer;
using namespace Xbat::Util;
using namespace Xbat::Config;

static  ConfigLanguage &language = ConfigLanguage::GetInstance();
static string last_language = language.GetLanguage();
static string dev_state = language.Get("DEVICE_STATE");
static string alarm_info = language.Get("ALARM_INFO");

static string real_time_alarm =  language.Get("REAL_TIME_ALARM");
static string real_time_data =  language.Get("REAL_TIME_DATA");
static string auto_address =  language.Get("AUTO_ADDRESS");
static string r_test =  language.Get("R_TEST");
static string network_set =  language.Get("NETWORK_SET");

static void RloadLanguage(){
    string lg_cfg = language.GetLanguage();
    if(lg_cfg == last_language){
        return;
    }
    real_time_alarm =  language.Get("REAL_TIME_ALARM");
    real_time_data =  language.Get("REAL_TIME_DATA");
    auto_address =  language.Get("AUTO_ADDRESS");
    r_test =  language.Get("R_TEST");
    network_set =  language.Get("NETWORK_SET");
}

XbmUI::XbmUI()
{
    WindowManager *wm = WindowManager::GetInstance();

    this->wSystem = wm->CreateWindow("SystemWindow");
    this->lbSystem = new ListBox(this->wSystem, 0, 0, 128, 32, false);
    this->lbSystem->AddItem((char*)(dev_state.c_str())); //设备运行状态
    this->lbSystem->AddItem((char*)(alarm_info.c_str()));   //告警信息
    this->lbSystem->AddEventHandler(this);
    this->wSystem->AddWidget(this->lbSystem);

    this->wMain = wm->CreateWindow("MainWindow");
    this->lbMain = new ListBox(this->wMain, 0, 0, 128, 32, true);
    this->lbMain->AddItem((char*)(real_time_alarm.c_str()));    //[1]实时告警
    this->lbMain->AddItem((char*)(real_time_data.c_str()));     //[2]实时数据"
    this->lbMain->AddItem((char*)(auto_address.c_str()));       //[3]自动编址
    this->lbMain->AddItem((char*)(r_test.c_str()));             //[4]内阻测试
    this->lbMain->AddItem((char*)(network_set.c_str()));        //[5]网络设置

    this->lbMain->AddEventHandler(this);
    this->wMain->AddWidget(this->lbMain);

    this->wLV1 = wm->CreateWindow("GroupInput");
    this->wLV1->SetParent(this->wMain);

    this->teLV1 = new TextEdit(this->wLV1, 0, 0, 128, 16);
    this->teLV1->SetTipMessage((char*)(language.Get("INPUT_G_NUM").c_str()));   //"输入组号:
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
    this->lbLV2->AddItem((char*)language.Get("SUMMARY_DATA").c_str());  //概览数据
    this->lbLV2->AddItem((char*)language.Get("DETAIL_DATA").c_str());   //详情数据
    this->lbLV2->AddEventHandler(this);
    this->wLV2->AddWidget(this->lbLV2);

    this->wBatGrp = wm->CreateWindow("BatGroup");
    this->wBatGrp->SetParent(this->wLV2);
    this->teBatGrp = new TextEdit(this->wBatGrp, 0, 0, 128, 16);
    this->teBatGrp->SetTipMessage((char*)language.Get("GROUP_NO").c_str());     //电池组号
    this->teBatGrp->SetMaxInputLength(2);
    this->teBatGrp->AddEventHandler(this);

    this->lBatGrp=new widget::Label(this->wBatGrp, 0, 16, 128, 16);
    this->wBatGrp->AddWidget(this->teBatGrp);
    this->wBatGrp->AddWidget(this->lBatGrp);

    this->wBatNum = wm->CreateWindow("BatNum");
    this->wBatNum->SetParent(this->wBatGrp);
    this->teBatNum = new TextEdit(this->wBatNum, 0, 0, 128, 16);
    this->teBatNum->SetTipMessage((char*)language.Get("BATTERY_NO ").c_str());  //电池编号
    this->teBatNum->SetMaxInputLength(3);
    this->teBatNum->AddEventHandler(this);

    this->lBatNum=new widget::Label(this->wBatNum, 0, 16, 128, 16);
    this->wBatNum->AddWidget(this->teBatNum);
    this->wBatNum->AddWidget(this->lBatNum);


    this->wLV2_1 = wm->CreateWindow("LV2_1");
    this->wLV2_1->SetParent(this->wLV2);
    this->lbLV2_1 = new ListBox(this->wLV2_1, 0, 0, 128, 32, true);
    this->lbLV2_1->AddItem((char*)language.Get("ENV_TEMP").c_str());        //环境温度
    this->lbLV2_1->AddItem((char*)language.Get("GROUP_INFO").c_str());      //电池组信息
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
    this->tePortSel->SetTipMessage((char*)language.Get("PORT_NO").c_str());     //端口编号
    this->tePortSel->SetMaxInputLength(2);
    this->tePortSel->AddEventHandler(this);

    this->lPortSel=new widget::Label(this->wPortSel, 0, 16, 128, 16);
    this->wPortSel->AddWidget(this->tePortSel);
    this->wPortSel->AddWidget(this->lPortSel);
    
    

    ///内阻测试
    this->wRTest = wm->CreateWindow("RTest");
    this->wRTest->SetParent(this->wMain);
    this->teRTest = new TextEdit(this->wRTest, 0, 0, 128, 16);
    // this->teRTest->SetTipMessage((char*)"输入组号:");
    this->teRTest->SetTipMessage((char*)language.Get("INPUT_G_NUM").c_str());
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
    this->tePasswd->SetTipMessage((char*)"  ");
    this->tePasswd->SetMaxInputLength(6);
    this->tePasswd->SetPassword(true);
    this->tePasswd->AddEventHandler(this);
    this->wPasswd->AddWidget(this->tePasswd);

    this->lPasswd = new widget::Label(this->wPasswd, 0, 0, 128, 16);
    // this->lPasswd->SetText("请输入密码");
    this->lPasswd->SetText(language.Get("INPUT_PASSWD").c_str());
    this->wPasswd->AddWidget(this->lPasswd);

    this->wNet = wm->CreateWindow("Net");
    this->wNet->SetParent(this->wMain);
    this->lbNet = new ListBox(this->wNet, 0, 0, 128, 32, true);
    // this->lbNet->AddItem((char*)"IP地址");
    // this->lbNet->AddItem((char*)"子网掩码");
    // this->lbNet->AddItem((char*)"默认网关");
    // this->lbNet->AddItem((char*)"重置白名单");
    this->lbNet->AddItem((char*)language.Get("IP_ADDRESS").c_str());
    this->lbNet->AddItem((char*)language.Get("NETMASK").c_str());
    this->lbNet->AddItem((char*)language.Get("DEFAULT_GW").c_str());
    this->lbNet->AddItem((char*)language.Get("RESET_WHITELIST").c_str());
    this->lbNet->AddEventHandler(this);
    this->wNet->AddWidget(this->lbNet);

    //IPAddress
    this->wIP = wm->CreateWindow("IPAddress");
    this->wIP->SetParent(this->wNet);
    this->teIP = new IPEdit(this->wIP, 0, 15, 128, 16);
    this->teIP->AddEventHandler(this);
    this->wIP->AddWidget(this->teIP);
    this->lIP = new widget::Label(this->wIP, 0, 0, 128, 16);
    // this->lIP->SetText("输入IP:");
    this->lIP->SetText(language.Get("INPUT_IP").c_str());
    this->wIP->AddWidget(this->lIP);

    // mask
    this->wMask = wm->CreateWindow("Mask");
    this->wMask->SetParent(this->wNet);
    this->teMask = new IPEdit(this->wMask, 0, 15, 128, 16);
    this->teMask->AddEventHandler(this);
    this->wMask->AddWidget(this->teMask);
    this->lMask = new widget::Label(this->wMask, 0, 0, 128, 16);
    // this->lMask->SetText("输入子网掩码:");
    this->lMask->SetText(language.Get("INPUT_NETMASK").c_str());
    this->wMask->AddWidget(this->lMask);
    //Gateway
    this->wGateway = wm->CreateWindow("Gateway");
    this->wGateway->SetParent(this->wNet);
    this->teGateway = new IPEdit(this->wGateway, 0, 15, 128, 16);
    this->teGateway->AddEventHandler(this);
    this->wGateway->AddWidget(this->teGateway);
    this->lGateway = new widget::Label(this->wIP, 0, 0, 128, 16);
    // this->lGateway->SetText("输入网关:");
    this->lGateway->SetText(language.Get("INPUT_GW").c_str());
    this->wGateway->AddWidget(this->lGateway);

    this->wWhiteList = wm->CreateWindow("WhiteList");
    this->wWhiteList->SetParent(this->wNet);
    this->teWhiteList = new TextEdit(this->wWhiteList, 0, 0, 128, 16);
    // this->teWhiteList->SetTipMessage((char*)"确认重置白名单");
    this->teWhiteList->SetTipMessage((char*)language.Get("CONFIRM_WHITE_LIST").c_str());
    this->teWhiteList->SetMaxInputLength(0);
    this->teWhiteList->AddEventHandler(this);
    this->lWhiteList=new widget::Label(this->wWhiteList, 0, 16, 128, 16);
    this->wWhiteList->AddWidget(this->teWhiteList);
    this->wWhiteList->AddWidget(this->lWhiteList);


    this->wNetSetResult= wm->CreateWindow("NetSet");
    this->wNetSetResult->SetParent(this->wNet);
    this->lNetSetResult = new widget::Label(this->wNetSetResult, 0,8, 128, 16);
    this->wNetSetResult->AddWidget(this->lNetSetResult);

    timeCount = UtilTime::GetSystemTimeCount();

}


void XbmUI::getNetWorkInfo() {
    auto data = Network::GetNetWork();
    ipaddress= Network::IpFormat(std::get<0>(data));
    netmask= Network::IpFormat(std::get<1>(data));
    gateway= Network::IpFormat(std::get<2>(data));
}

int XbmUI::setNetConfig() {
    //校验IP值是否正确
    if (!Network::CheckIp(ipaddress)) {
        return 2 ;
    }
    if (!Network::CheckIp(netmask)) {
        return 2 ;
    }
    if (!Network::CheckIp(gateway)) {
        return 2 ;
    }
    Network::SetNetwork(ipaddress, netmask, gateway);
    return 0;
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
    timeCount = UtilTime::GetSystemTimeCount();
    if (this->menuLevel < 0) {
        this->wMain->Show();
        this->menuLevel = 0;
        return;
    }
    auto &language = ConfigLanguage::GetInstance();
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
            this->lPasswd->SetText(language.Get("INPUT_PASSWD").c_str());
            this->tePasswd->ClearText();
            this->wPasswd->Show();
            break;
        case 3:
            this->menuLevel = 4;
            this->lPasswd->SetText(language.Get("INPUT_PASSWD").c_str());
            this->tePasswd->ClearText();
            this->wPasswd->Show();
            break;
        case 4:
            this->menuLevel = 5;
            this->lPasswd->SetText(language.Get("INPUT_PASSWD").c_str());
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
            //获取当前地址,设置IP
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
                auto data = G3000Manager::GetInstance().GetEnvData();
                tsTemparature->ClearItems();
                tsTemparature->StartScroll();
                float fT1 = std::get<0>(data);
                float fT2 = std::get<1>(data);
                char buf[20];
                if (fT1 <= ERROR_DATA_VALUE) {
                    tsTemparature->AddItem("T1(℃)", language.Get("UNKNOWN").c_str());
                } else {
                    tsTemparature->AddItem("T1(℃)",UtilString::FloatToString(fT1,1).c_str());
                }

                if (fT2 <= ERROR_DATA_VALUE) {
                    tsTemparature->AddItem("T2(℃)",language.Get("UNKNOWN").c_str());
                } else {
                    tsTemparature->AddItem("T2(℃)",UtilString::FloatToString(fT2,1).c_str());
                }
                wTemparature->Show();
           }
            break;
        case 1: //电池组信息
            {
                int groupCnt = 0;
                tScroll->StartScroll();
                tScroll->ClearItems();
                tScroll->SetItemWidth(128/2+32);
                auto& gMng = GroupManager::GetInstance();
                for (int i = 0; i < XBAT_MAX_GROUP_NUM; i++) {
                    auto group = gMng.GetGroup(i);
                    if (group != nullptr) {
                        groupCnt++;
                        //组1:1节 12.0V 5.1A 充电 容量60%
                        tScroll->AddItem(language.Get("GROUP_NO").c_str(), to_string(i + 1).c_str());  //组号
                        tScroll->AddItem(language.Get("BAT_COUNT").c_str() ,to_string(std::get<0>(group->GetGroupData())).c_str()); //节数

                        auto[batNum, fI, fV, status, remainVolume, remainTime] = group->GetGroupData();
                        tScroll->AddItem(language.Get("VV").c_str(), UtilString::FloatToString(fV, 1).c_str());    //电压V

                        if (fI <= ERROR_DATA_VALUE) {
                            tScroll->AddItem(language.Get("AA").c_str(),"NA"); //电流A
                        } else {
                            tScroll->AddItem(language.Get("AA").c_str() , UtilString::FloatToString(fI, 1).c_str());    //电流A
                        }
                        if (status == GROUP_DISCHARGE) {
                            tScroll->AddItem(language.Get("STATE").c_str(), language.Get("DISCHARGE").c_str());   //"状态", "放电"
                        }else if (status == GROUP_FULLCHARGE) {
                            tScroll->AddItem(language.Get("STATE").c_str(), language.Get("FLOAT_CHARGE").c_str());   //"状态", "浮充"
                        }else if (status == GROUP_CHARGE) {
                            tScroll->AddItem(language.Get("STATE").c_str(), language.Get("EQUAL_CHARGE").c_str());   //"状态", "均充"
                        }else{
                            tScroll->AddItem(language.Get("STATE").c_str(), language.Get("UNKNOWN").c_str());   //"状态", "未知"
                        }
// REMAIN_VOL = "剩余容量%"
// MISS_VOL = "已放容量%"
// REMAIN_TIME = "剩余时间Min"
// NOT_EXIST = "不存在"
                        if (remainVolume > INIT_DATA_VALUE && remainTime > INIT_DATA_VALUE) {
                            if (remainVolume <= 100 && remainVolume >= 0) {
                                int iTemp = 100 - remainVolume;
                                tScroll->AddItem(language.Get("REMAIN_VOL").c_str(), to_string(remainVolume).c_str());  //剩余容量%
                                tScroll->AddItem(language.Get("MISS_VOL").c_str(),to_string(iTemp).c_str()); //已放容量%
                            } else if (remainVolume > 100) {
                                tScroll->AddItem(language.Get("REMAIN_VOL").c_str(), "100");    //剩余容量%
                                tScroll->AddItem(language.Get("MISS_VOL").c_str(), "0");  //已放容量%
                            } else {
                                tScroll->AddItem(language.Get("REMAIN_VOL").c_str(),"-");      //剩余容量%
                                tScroll->AddItem(language.Get("MISS_VOL").c_str(),"-");      //已放容量%
                            }

                            if (remainTime >= 0) {
                                tScroll->AddItem(language.Get("REMAIN_TIME").c_str(),to_string(remainTime).c_str());  //剩余时间Min
                            } else {
                                tScroll->AddItem(language.Get("REMAIN_TIME").c_str(),"-");    //剩余时间Min
                            }
                        } else {
                            tScroll->AddItem(language.Get("REMAIN_VOL").c_str(),"-");  //剩余容量%
                            tScroll->AddItem(language.Get("MISS_VOL").c_str(),"-");  //已放容量%
                            tScroll->AddItem(language.Get("REMAIN_TIME").c_str(),"-");    //剩余时间Min
                        }
                    }
                }
                if(groupCnt == 0){
                    tScroll->AddItem(language.Get("GROUP_INFO").c_str(),language.Get("NOT_EXIST").c_str());    //"电池组信息","不存在"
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
    timeCount = UtilTime::GetSystemTimeCount();
    if (this->menuLevel < 0) {
        this->wMain->Show();
        this->menuLevel = 0;
        return;
    }
    auto &language = ConfigLanguage::GetInstance();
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
            this->lPasswd->SetText((language.Get("PASSWD_INVALID") + " :-(").c_str());     //密码无效 :-(
        }
    }else if(w==this->teLV1){

        int grpNum=parseInt(txt);
        if(grpNum < 0 || grpNum > XBAT_MAX_GROUP_NUM){
            this->lTip->SetText((language.Get("INPUT_ILLEGAL") + " :-(").c_str());    //输入非法 :-(
            return;
        }

        auto& aMng = AlarmManager::GetInstance();
        std::list<std::shared_ptr<Xbat::AlarmInfo>> alarmList;
        //组号为0，查询环境温度告警及端口通讯故障告警
        //查询单个组  注 输入从1开始  取数据从0开始
        if (grpNum == 0) {
            grpNum = XBAT_MAX_GROUP_NUM;
        } else {
            grpNum -= 1;
        }
        aMng.GetRealTimeAlarm(grpNum, alarmList);
        if (alarmList.empty()) {
            this->lTip->SetText(language.Get("NO_DATA").c_str());  //无数据
            return;
        }
        tScroll->StartScroll();
        tScroll->ClearItems();
        tScroll->SetItemWidth(160/2+32);
        for (auto &alarm : alarmList) {
            auto[sName, sValue] = alarm->GetAlarmData();
            if (sName != "" || sValue != "") {
                //分生2行显示
                char line1[80];
                int line1Len=0;
                int cNum1=0;
                int cNum2=0;
                char line2[80];
                int line2Len=0;
                char *c=(char*)sName.c_str();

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

                tScroll->AddItem(language.Get("TRIGGER_V").c_str(),sValue.c_str());  //触发值
            }
            wAutoScroll->SetParent(this->wLV1);
            wAutoScroll->Show();
        }
    }else if(w==this->teBatGrp){
        int grpNum=parseInt(txt);
        if(grpNum > XBAT_MAX_GROUP_NUM || grpNum <= 0){
            lBatGrp->SetText(language.Get("INPUT_ILLEGAL").c_str());   //输入非法
        }else{
            m_iGroupIndex=grpNum;
            lBatNum->SetText("");
            this->teBatNum->ClearText();
            wBatNum->Show();
        }
    }else if(w==this->teBatNum){
        int batNum=parseInt(txt);
        if (batNum <= 0 || batNum > XBAT_MAX_BAT_NUM+1) {
            lBatNum->SetText(language.Get("INPUT_ILLEGAL").c_str());   //输入非法
            return;
        }

        auto& gMng = GroupManager::GetInstance();
        //注 m_iGroupIndex 显示输入从 1开始  但获取数据从0开始
        auto group = gMng.GetGroup(m_iGroupIndex - 1);
        if (group == nullptr) {
            lBatNum->SetText(language.Get("INPUT_ILLEGAL").c_str());   //输入非法
            return;
        }

        tScroll->StartScroll();
        tScroll->ClearItems();
        tScroll->SetItemWidth(-1);
        auto bat = group->GetBattery(batNum);
        if (bat) {
            tScroll->AddItem(language.Get("GROUP_NO").c_str(),to_string(m_iGroupIndex).c_str());  //组号
            tScroll->AddItem(language.Get("NUMBER").c_str(),to_string(batNum).c_str()); //编号

            auto md = bat->GetMeasureData();
            float v = std::get<0>(md);
            float t = std::get<1>(md);
            float r = std::get<2>(md);
            tScroll->AddItem(language.Get("VV").c_str(), UtilString::FloatToString(v, 3).c_str());     //电压V
            tScroll->AddItem((language.Get("TEMP")+"℃").c_str() ,UtilString::FloatToString(t, 1).c_str());  //温度℃

            if (r <= ERROR_DATA_VALUE) {
                tScroll->AddItem((language.Get("R")+"mΩ").c_str(),language.Get("UNKNOWN").c_str());  //内阻mΩ
            } else {
                tScroll->AddItem((language.Get("R")+"mΩ").c_str(),UtilString::FloatToString(r, 2).c_str());     //内阻mΩ
            }

            auto rd = bat->GetRemainData();
            float remainVolume = std::get<0>(rd);
//            int remainTime = std::get<0>(rd);
            int soh = std::get<2>(rd);
            if(soh >= 0 && soh <= 100){
                tScroll->AddItem("SOH%",to_string(soh).c_str());
            }else{
                tScroll->AddItem("SOH%",language.Get("UNKNOWN").c_str());    //未知
            }
            if(remainVolume>=0 && remainVolume <=100){
                tScroll->AddItem(language.Get("REMAIN_VOL").c_str(),to_string(remainVolume).c_str());   //剩余容量%
            }else{
                tScroll->AddItem(language.Get("REMAIN_VOL").c_str(),language.Get("UNKNOWN").c_str());   //"剩余容量%","未知"
            }
        } else {
            tScroll->AddItem(language.Get("BAT_INFO").c_str(),language.Get("NO").c_str());  //"电池信息","无"
        }

        wAutoScroll->SetParent(this->wBatNum);
        wAutoScroll->Show();
    }else if(w==tePortSel){
        int port=parseInt(txt);
        if (port <= 0 || port > XBAT_MAX_XBUS_NUM){
            lPortSel->SetText(language.Get("INPUT_ILLEGAL").c_str());      //输入非法
            return;
        }

        auto& mng = XbusManager::GetInstance();
        auto xbus = mng.GetXbus(port - 1);
        if (xbus) {
            auto status = xbus->GetXbusStatus();
            if (status == XBUS_FREE) {
                //自动编址之前  删除包含端口的组
                lPortSel->SetText((language.Get("INPUT_ILLEGAL") + "...").c_str());     //编址中...
                xbus->ExcAutoAddress();
                while (true) {
                    status = xbus->GetXbusStatus();
                    if (status == XBUS_FREE) {
                        break;
                    }
                    std::this_thread::sleep_for(100ms);
                }
                auto[R_cnt, I_cnt, V_cnt] = xbus->GetSensorNum();
                string tempStr = "";
                if (xbus->GetAddressStatus() == ADDRESSED_OK) {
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
                lPortSel->SetText(language.Get("ADDRESS_F").c_str());  //编址失败
            }
        }
    }else if(w==teRTest){

        int iGroup = parseInt(txt);
        if (iGroup <= 0 || iGroup > XBAT_MAX_GROUP_NUM){
            lRTest->SetText(language.Get("INPUT_ILLEGAL").c_str());    //输入非法
            return;
        }

        auto group = GroupManager::GetInstance().GetGroup(iGroup-1);
        if (group == nullptr) {
            lRTest->SetText(language.Get("R_TEST_F").c_str());    //内阻测试失败
            return;
        }
        string errMsg = "";
        int rc = group->MeasureAllR(1, errMsg);
        if (rc != 0) {
            string s = language.Get("R_TEST_F") + to_string(rc);  //内阻测试失败
            lRTest->SetText(s.c_str());
            return;
        }
        lRTest->SetText((language.Get("R_TESTING")+"...").c_str());    //内阻测试中...
        auto rTestHandler = [&](int iGroupIndex) {
            auto g = GroupManager::GetInstance().GetGroup(iGroup-1);
            if (g) {
                while (true) {
                    if (g->GetRCollectStatus() == 0) {
                        break;
                    }
                    std::this_thread::sleep_for(100ms);
                }
            }
            lRTest->SetText(language.Get("R_TEST_OK").c_str());    //内阻测试成功
        };
        std::thread th(rTestHandler, iGroup - 1);
        th.detach();
    }else if(w==teIP){
        ipaddress=string(txt);
        int r=setNetConfig();
        if(r == 0){
            lNetSetResult->SetText(language.Get("SET_OK").c_str());     //设置成功
        }else{
            lNetSetResult->SetText(language.Get("SET_F").c_str());      //设置失败
        }
        wNetSetResult->Show();
    }else if(w==teMask){
        netmask=string(txt);
        int r=setNetConfig();
        if(r==0){
            lNetSetResult->SetText(language.Get("SET_OK").c_str());     //设置成功
        }else{
            lNetSetResult->SetText(language.Get("SET_F").c_str());     //设置失败
        }
        wNetSetResult->Show();
    }else if(w==teGateway){
        gateway=string(txt);
        int r=setNetConfig();
        if(r==0){
            lNetSetResult->SetText(language.Get("SET_OK").c_str());     //设置成功
        }else{
            lNetSetResult->SetText(language.Get("SET_OK").c_str());     //设置失败
        }
        wNetSetResult->Show();
    } else if(w==teWhiteList) {
        ConfigSystem::GetInstance().DelAllWhiteList();
        lNetSetResult->SetText( language.Get("WHITE_LIST_RESET_OK").c_str());   //白名单重置成功
        wNetSetResult->Show();
    }
}
void XbmUI::Run()
{
    WindowManager *wm = WindowManager::GetInstance();
    wm->Run();
    this->runLoopThread = std::thread(&XbmUI::runLoop, this);
}

void XbmUI::runLoop()
{
    this->menuLevel = -1;
    this->wSystem->Show();
    auto &language = ConfigLanguage::GetInstance();
    while (true)
    {
        //当前为概览页面，3秒刷新一次
        if (this->menuLevel < 0) {
            RloadLanguage();
            string str1 = language.Get("RUNNING")+":" ;   //运行
            int size = AlarmManager::GetInstance().GetAlarmSize();
            if (size) {
                str1 += language.Get("ALARM") ; //告警
            } else {
                str1 += language.Get("NORMAL"); //正常
            }
            string str2 = language.Get("ALARM_INFO")+ ":" + to_string(size);    //告警信息:

            this->lbSystem->SetItem(0, (char*)str1.c_str());
            this->lbSystem->SetItem(1, (char*)str2.c_str());
            this->wSystem->Show();
            std::this_thread::sleep_for(120000ms);

        } else {
            //当前非概览页面，检测时间，如果2min无操作则跳回概览页面
            if (UtilTime::GetSystemTimeCount() - timeCount > 120) {
                this->menuLevel = -1;
                this->wSystem->Show();
            }
            std::this_thread::sleep_for(1000ms);
        }
    }
}