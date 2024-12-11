
#ifndef __XBM_UI_V3__
#define __XBM_UI_V3__

#include "./wm/EventHandler.h"
#include "./wm/WindowManager.h"
#include "./wm/Window.h"
#include "./wm/widget/ListBox.h"
#include "./wm/widget/TextEditV3.h"
#include "./wm/widget/IPEdit.h"
#include "./wm/widget/Label.h"
#include "./wm/widget/ListAutoScroll.h"
#include "./wm/widget/DataGrid.h"
#include "./wm/widget/IPEditV3.h"
#include "./wm/widget/DataGridV2.h"

#include <iostream>

using namespace display::wm;
using namespace display::wm::widget;

using namespace std;

using display::wm::EventHandler;
using display::wm::WindowManager;
using display::wm::widget::IPEdit;
// using display::wm::widget::Label;
using display::wm::widget::ListBox;
using display::wm::widget::TextEditV3;
using display::wm::widget::ListAutoScroll;



class XbmUIV3 : public EventHandler
{
private:
    int menuLevel = 0;

    //auto scroll
    Window *wAutoScroll;
    ListAutoScroll *tScroll;

    //概览菜单
    Window *wSystem;
    ListBox *lbSystem;

    //主菜单 level0
    Window *wMain;
    ListBox *lbMain;
    //实时告警
    Window *wLV1;
    TextEditV3 *teLV1;
    widget::Label *lTip;
    //leve2 概览 详情
    Window *wLV2;
    ListBox *lbLV2;
    Window *wLV2_1;
    ListBox *lbLV2_1;

    //工程配置
    Window *wProjectSet;
    ListBox *lbProjectSet;

    Window *wNetSet;
    ListBox *lbNetSet;
    //北向设置选项
    Window *wNorthSet;
    ListBox *lbNorthSet;

    Window *wNorthModbusTcp;
    TextEditV3 *teNorthModbusTcp;
    widget::Label *lNorthModbusTcp;

    Window *wNorthModbusRTU;
    TextEditV3 *teNorthModbusRTU;
    widget::Label *lNorthModbusRTU;

    Window *wNorthModbusRTUS;
    TextEditV3 *teNorthModbusRTUS;
    widget::Label *lNorthModbusRTUS;

    Window *wNorthSnmp;
    TextEditV3 *teNorthSnmp;
    widget::Label *lNorthSnmp;

    Window *wIpSet;
    ListBox *lbIpSet;

    //ip mask gate设置
    Window *wMuitiIpSet;
    ListBox *lbMultiIpSet;
    Window *wMuitiMaskSet;
    ListBox *lbMultiMaskSet;
    Window *wMuitiGateSet;
    ListBox *lbMultiGateSet;

    // bat info
    Window *winDetail;
    DataGrid *dgDetail;
    DataGridV2 *dgv2Detail;

    Window *winAlarmDG;
    DataGrid *dgAlarmDG;

    Window *winEnvTempDG;
    DataGrid *dgEnvTemp;

    Window *wBatGrpOverview;
    TextEditV3 *teBatGrpOverview;
    widget::Label *lBatGrpOverview;
    Window *winGroupInfo;
    DataGrid *dgGroupInfo;

    Window *wTemparature;
    ListAutoScroll *tsTemparature;

    Window *wPasswd;
    TextEditV3 *tePasswd;
    widget::Label *lPasswd;

    int m_iGroupIndex=0;
    //电池组号
    Window *wBatGrp;
    TextEditV3 *teBatGrp;
    widget::Label *lBatGrp;
    //电池编号
    Window *wBatNum;
    TextEditV3 *teBatNum;
    widget::Label *lBatNum;
    bool batNumSet = false;

    ////////////////自动编地址
    Window *wPortSel;
    TextEditV3 *tePortSel;
    widget::Label *lPortSel;
    
    ////内阻测试
    Window *wRTest;
    ListBox *lbRTest;

    Window *wRManualTest;
    TextEditV3 *teRManualTest;
    widget::Label *lRManualTest;

    Window *wRRAutoTestSuper;
    TextEditV3 *teRAutoTestSuper;
    widget::Label *lRAutoTestSuper;

    Window *wRAutoTest;
    ListBox *lbRAutoTest;
    Window *wRAutoTestTime;
    TextEditV3 *teRAutoTestTime;
    widget::Label *lRAutoTestTime;

    Window *wRAutoTestCycle;
    TextEditV3 *teRAutoTestCycle;
    widget::Label *lRAutoTestCycle;

    ////leve5 网络设置
    Window *wNet;
    ListBox *lbNet;
    // lv5 IP输入
    Window *wIP1;
    IPEditV3 *teIP1;
    widget::Label *lIP1;
    Window *wIP2;
    IPEditV3 *teIP2;
    widget::Label *lIP2;

    Window *wMask1;
    IPEditV3 *teMask1;
    widget::Label *lMask1;
    Window *wMask2;
    IPEditV3 *teMask2;
    widget::Label *lMask2;

    Window *wGate1;
    IPEditV3 *teGate1;
    widget::Label *lGate1;
    Window *wGate2;
    IPEditV3 *teGate2;
    widget::Label *lGate2;

    Window *wIpBondSet;
    ListBox *lbIpBondSet;

    Window *wWhiteListSet;
    ListBox *lbWhiteListet;

    Window *wRestore;
    ListBox *lbRestore;

    Window *wVersion;
    widget::Label *lFwVersion;
    widget::Label *lOsVersion;

    Window *wMask;
    IPEdit *teMask;
    widget::Label *lMask;

    Window *wGateway;
    IPEdit *teGateway;
    widget::Label *lGateway;

    Window *wWhiteList;
    TextEditV3 *teWhiteList;
    widget::Label *lWhiteList;


    Window *wNetSetResult;
    widget::Label *lNetSetResult;

    Window *wSetResult;
    widget::Label *lSetResult;

//new password
    Window *wNewPasswd;
    TextEditV3 *teNewPasswd;
    widget::Label *lNewPasswd;
    Window *wChangePasswdResult;
    widget::Label *lChangePasswdResult;
    std::string passwdStore_;

    string ipaddress1="192.168.005.249";
    string netmask1="255.255.255.000";
    string gateway1="192.168.005.001";

    std::thread runLoopThread;
    int timeCount;//计时，当超过2min无操作时返回概览页面
private :

int parseInt(const char* txt);
void getNetWorkInfo();
int setNetConfig();
//get get field info from group bat
//std::function<std::string(int,int,char)> getter
// std::string getBatDetail(int group, int bat, char field);
void runLoop();

public:
    XbmUIV3();

protected:
    void OnItemSelected(Widget *w, int index);
    void OnInputFinished(Widget *w, char *txt);

public:
    void Run();
};

#endif