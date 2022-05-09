
#ifndef __XBM_UI__
#define __XBM_UI__

#include "./wm/EventHandler.h"
#include "./wm/WindowManager.h"
#include "./wm/Window.h"
#include "./wm/widget/ListBox.h"
#include "./wm/widget/TextEdit.h"
#include "./wm/widget/IPEdit.h"
#include "./wm/widget/Label.h"
#include "./wm/widget/ListAutoScroll.h"


#include <iostream>

using namespace display::wm;
using namespace display::wm::widget;

using namespace std;

using display::wm::EventHandler;
using display::wm::WindowManager;
using display::wm::widget::IPEdit;
// using display::wm::widget::Label;
using display::wm::widget::ListBox;
using display::wm::widget::TextEdit;
using display::wm::widget::ListAutoScroll;



class XbmUI : public EventHandler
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
    TextEdit *teLV1;
    widget::Label *lTip;
    //leve2 概览 详情
    Window *wLV2;
    ListBox *lbLV2;
    Window *wLV2_1;
    ListBox *lbLV2_1;

    Window *wTemparature;
    ListAutoScroll *tsTemparature;

    Window *wPasswd;
    TextEdit *tePasswd;
    widget::Label *lPasswd;

    int m_iGroupIndex=0;
    //电池组号
    Window *wBatGrp;
    TextEdit *teBatGrp;
    widget::Label *lBatGrp;
    //电池编号
    Window *wBatNum;
    TextEdit *teBatNum;
    widget::Label *lBatNum;

    ////////////////自动编地址

    Window *wPortSel;
    TextEdit *tePortSel;
    widget::Label *lPortSel;
    
    ////内阻测试
    Window *wRTest;
    TextEdit *teRTest;
    widget::Label *lRTest;

    ////leve5 网络设置
    Window *wNet;
    ListBox *lbNet;
    // lv5 IP输入
    Window *wIP;
    IPEdit *teIP;
    widget::Label *lIP;

    Window *wMask;
    IPEdit *teMask;
    widget::Label *lMask;

    Window *wGateway;
    IPEdit *teGateway;
    widget::Label *lGateway;

    Window *wWhiteList;
    TextEdit *teWhiteList;
    widget::Label *lWhiteList;


    Window *wNetSetResult;
    widget::Label *lNetSetResult;

    ////leve6 修改密码
    Window *wChangePasswd;
    ListBox *lbChangePasswd;
    // lv6 新IP输入
    Window *wNewPasswd;
    TextEdit *teNewPasswd;
    widget::Label *lNewPasswd;
    std::string passwd;

    Window *wChangePasswdResult;
    widget::Label *lChangePasswdResult;

    string ipaddress="192.168.005.249";
    string netmask="255.255.255.000";
    string gateway="192.168.005.001";

    std::thread runLoopThread;
    int timeCount;//计时，当超过2min无操作时返回概览页面
private :

int parseInt(const char* txt);
void getNetWorkInfo();
int setNetConfig();

void runLoop();

public:
    XbmUI();

protected:
    void OnItemSelected(Widget *w, int index);
    void OnInputFinished(Widget *w, char *txt);

public:
    void Run();
};

#endif