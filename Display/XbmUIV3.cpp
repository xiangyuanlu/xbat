#include "XbmUIV3.h"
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
#include <ConfigAuth.h>
#include "Capacity/DcManager.h"
#include "Capacity/CapacityCheck.h"
#include <ConfigNorth.h>
#include <NorthManager.h>
#include "fmt/format.h"
#include <Network.h>
#include <ConfigLanguageSel.h>

using namespace Xbat;
using namespace Xbat::Transfer;
using namespace Xbat::Util;
using namespace Xbat::Config;

static const string FAILED = "FAILED";
static const string SUCCESS = "SUCCESS";

// static  ConfigLanguage &language = ConfigLanguage::GetInstance();

// static string last_language = language.GetLanguage();
// static string dev_state = language.Get("DEVICE_STATE");
// static string alarm_info = language.Get("ALARM_INFO");

// static string real_time_alarm =  language.Get("REAL_TIME_ALARM");
// static string real_time_data =  language.Get("REAL_TIME_DATA");
// static string auto_address =  language.Get("AUTO_ADDRESS");
// static string r_test =  language.Get("R_TEST");
// static string network_set =  language.Get("NETWORK_SET");

// static string input_g_num =  language.Get("INPUT_G_NUM");
// static string input_passwd =  language.Get("INPUT_PASSWD");
// static string input_new_passwd =  language.Get("INPUT_NEW_PASSWD");
// static string input_ip =  language.Get("INPUT_IP");
// static string input_netmask =  language.Get("INPUT_NETMASK");
// static string input_gw =  language.Get("INPUT_GW");
// static string summary_data =  language.Get("SUMMARY_DATA");
// static string detail_data =  language.Get("DETAIL_DATA");
// static string group_no =  language.Get("GROUP_NO");
// static string group_info =  language.Get("GROUP_INFO");
// static string battery_no =  language.Get("BAT_NO");
// static string env_temp =  language.Get("ENV_TEMP");
// static string port_no =  language.Get("PORT_NO");
// static string ip_address =  language.Get("IP_ADDRESS");
// static string netmask_str =  language.Get("NETMASK");
// static string default_gw =  language.Get("DEFAULT_GW");
// static string reset_whitelist =  language.Get("RESET_WHITELIST");
// static string confirm_wl =  language.Get("CONFIRM_WHITE_LIST");
// static string unknown =  language.Get("UNKNOWN");
// static string bat_count =  language.Get("BAT_COUNT");
// static string vv =  language.Get("VV");
// static string aa =  language.Get("AA");
// static string state =  language.Get("STATE");
// static string discharge =  language.Get("DISCHARGE");
// static string float_charge =  language.Get("FLOAT_CHARGE");
// static string equal_charge =  language.Get("EQUAL_CHARGE");
// static string remain_vol =  language.Get("REMAIN_VOL");
// static string miss_vol =  language.Get("MISS_VOL");
// static string remain_time =  language.Get("REMAIN_TIME");
// static string no_exist =  language.Get("NO_EXIST");
// static string passwd_invalid =  language.Get("PASSWD_INVALID");
// static string input_illegal =  language.Get("INPUT_ILLEGAL");
// static string no_data =  language.Get("NO_DATA");
// static string trigger_v =  language.Get("TRIGGER_V");
// static string number =  language.Get("NUMBER");
// static string temp =  language.Get("TEMP");
// static string r_str =  language.Get("R");
// static string bat_info =  language.Get("BAT_INFO");
// static string no =  language.Get("NO");
// static string address_f =  language.Get("ADDRESS_F");
// static string r_test_f =  language.Get("R_TEST_F");
// static string r_testing =  language.Get("R_TESTING");
// static string r_test_ok =  language.Get("R_TEST_OK");
// static string set_ok =  language.Get("SET_OK");
// static string set_f =  language.Get("SET_F");
// static string wl_reset_ok =  language.Get("WHITE_LIST_RESET_OK");
// static string running =  language.Get("RUNNING");
// static string alarm_str =  language.Get("ALARM");
// static string normal =  language.Get("NORMAL");
// //for cn
// static string project_config =  language.Get("PROJECT_CONFIG_03");
// static string version =  language.Get("VERSION");
// static string net_set_1 =  language.Get("NETWORK_SET_01");
// static string auto_addr_2 =  language.Get("AUTO_ADDRESS_02");
// static string r_test_3 =  language.Get("R_TEST_03");
// static string res_factory =  language.Get("R_FACTORY");
// static string change_passwd =  language.Get("CHANGE_PASSWD");
// static string change_success =  language.Get("CHANGE_SUCCESS");
// static string north_set_1 =  language.Get("NORTH_SET_1");
// static string ip_set_2 =  language.Get("IP_SET_2");
// static string ip_whitelist_3 =  language.Get("IP_WHITE_3");
// static string north_dev_addr =  language.Get("NORTH_DEV_ADDR");
// static string north_port_num =  language.Get("NORTH_PORT");
// static string ip_addr_1 =  language.Get("IP_ADDR_1");
// static string net_mask_2 =  language.Get("NET_MASK_2");
// static string net_gate_3 =  language.Get("NET_GATE_3");
// static string ip_bond_4 =  language.Get("IP_BOND_4");
// static string ip_addr_1_1 =  language.Get("IP_ADDR_1_1");
// static string ip_addr_2_2 =  language.Get("IP_ADDR_2_2");
// static string ip_mask_1_1 =  language.Get("IP_MASK_1_1");
// static string ip_mask_2_2 =  language.Get("IP_MASK_2_2");
// static string ip_gate_1_1 =  language.Get("IP_GATE_1_1");
// static string ip_gate_2_2 =  language.Get("IP_GATE_2_2");
// static string bond_open =  language.Get("OPEN");
// static string bond_close =  language.Get("CLOSE");
// static string restore =  language.Get("RESTORE");
// static string sure_rfactory =  language.Get("SURE_R_FACTORY");
// static string restarting =  language.Get("RESTARTING");


// static  ConfigLanguage &language = ConfigLanguage::GetInstance();


static string last_language = "-";
static string dev_state = "-";
static string alarm_info = "-";

static string real_time_alarm =  "-";
static string real_time_data =  "-";
static string auto_address =  "-";
static string r_test =  "-";
static string r_manual_test =  "-";
static string r_auto_test =  "-";
static string network_set =  "-";
static string input_g_num =  "-";
static string input_time =  "-";
static string input_cycle =  "-";
static string input_time_colon =  "-";
static string input_cycle_colon =  "-";
static string input_passwd =  "-";
static string input_new_passwd =  "-";
static string input_ip =  "-";
static string input_netmask =  "-";
static string input_gw =  "-";
static string summary_data =  "-";
static string detail_data =  "-";
static string group_no =  "-";
static string group_info =  "-";
static string battery_no =  "-";
static string env_temp =  "-";
static string port_no =  "-";
static string ip_address =  "-";
static string netmask_str =  "-";
static string default_gw =  "-";
static string reset_whitelist =  "-";
static string confirm_wl =  "-";
static string unknown =  "-";
static string bat_count =  "-";
static string vv =  "-";
static string aa =  "-";
static string state =  "-";
static string discharge =  "-";
static string float_charge =  "-";
static string equal_charge =  "-";
static string remain_vol =  "-";
static string miss_vol =  "-";
static string remain_time =  "-";
static string no_exist =  "-";
static string passwd_invalid =  "-";
static string input_illegal =  "-";
static string no_data =  "-";
static string trigger_v =  "-";
static string number =  "-";
static string temp =  "-";
static string r_str =  "-";
static string bat_info =  "-";
static string no =  "-";
static string address_f =  "-";
static string r_test_f =  "-";
static string r_testing =  "-";
static string r_test_ok =  "-";
static string set_ok =  "-";
static string set_f =  "-";
static string wl_reset_ok =  "-";
static string running =  "-";
static string alarm_str =  "-";
static string normal =  "-";
//for cn
static string project_config =  "-";
static string version =  "-";
static string net_set_1 =  "-";
static string auto_addr_2 =  "-";
static string r_test_3 =  "-";
static string res_factory =  "-";
static string change_passwd =  "-";
static string change_success =  "-";
static string north_set_1 =  "-";
static string ip_set_2 =  "-";
static string ip_whitelist_3 =  "-";
static string north_dev_addr =  "-";
static string north_port_num =  "-";
static string ip_addr_1 =  "-";
static string net_mask_2 =  "-";
static string net_gate_3 =  "-";
static string ip_bond_4 =  "-";
static string ip_addr_1_1 =  "-";
static string ip_addr_2_2 =  "-";
static string ip_mask_1_1 =  "-";
static string ip_mask_2_2 =  "-";
static string ip_gate_1_1 =  "-";
static string ip_gate_2_2 =  "-";
static string bond_open =  "-";
static string bond_close =  "-";
static string restore =  "-";
static string sure_rfactory =  "-";
static string restarting =  "-";
static string monitor =  "-";
static string work_mod =  "-";
static string st_full_charge =  "-";
static string st_charge =  "-";
static string st_discharge = "-";
static string st_bat_offline =  "-";
static string st_r_test =  "-";
static string st_cap_check =  "-";
static string st_cap_discharge = "-";
static string st_cap_wait =  "-";
static string st_cap_charge =  "-";
static string cap_check = "-";
static string addressing = "-";

static void RloadLanguage(){
    auto &language = ConfigLanguage::GetInstance();
    string lg_cfg = ConfigLanguageSel::GetInstance().GetLanguage();
    if(lg_cfg == last_language){
        return;
    }
    SPDLOG_TRACE("ui language changed from:{0}  to:{1}", last_language, lg_cfg);
    last_language = lg_cfg;

    dev_state = language.Get("DEVICE_STATE");
    alarm_info = language.Get("ALARM_INFO");
    real_time_alarm =  language.Get("REAL_TIME_ALARM");
    real_time_data =  language.Get("REAL_TIME_DATA");
    auto_address =  language.Get("AUTO_ADDRESS");
    r_test =  language.Get("R_TEST");
    r_manual_test =  language.Get("R_MANUAL_TEST");
    r_auto_test =  language.Get("R_AUTO_TEST");
    network_set =  language.Get("NETWORK_SET");
    input_time =  language.Get("INPUT_TIME");
    input_cycle =  language.Get("INPUT_CYCLE");
    input_time_colon =  language.Get("INPUT_TIME_COLON");
    input_cycle_colon =  language.Get("INPUT_CYCLE_COLON");
    input_g_num =  language.Get("INPUT_G_NUM");
    input_passwd =  language.Get("INPUT_PASSWD");
    change_passwd =  language.Get("CHANGE_PASSWD");
    change_success =  language.Get("CHANGE_SUCCESS");
    input_new_passwd =  language.Get("INPUT_NEW_PASSWD");
    input_ip =  language.Get("INPUT_IP");
    input_netmask =  language.Get("INPUT_NETMASK");
    input_gw =  language.Get("INPUT_GW");
    summary_data =  language.Get("SUMMARY_DATA");
    detail_data =  language.Get("DETAIL_DATA");
    group_no =  language.Get("GROUP_NO");
    group_info =  language.Get("GROUP_INFO");
    battery_no =  language.Get("BAT_NO");
    env_temp =  language.Get("ENV_TEMP");
    port_no =  language.Get("PORT_NO");
    ip_address =  language.Get("IP_ADDRESS");
    netmask_str =  language.Get("NETMASK");
    default_gw =  language.Get("DEFAULT_GW");
    reset_whitelist =  language.Get("RESET_WHITELIST");
    confirm_wl =  language.Get("CONFIRM_WHITE_LIST");
    unknown =  language.Get("UNKNOWN");
    bat_count =  language.Get("BAT_COUNT");
    vv =  language.Get("VV");
    aa =  language.Get("AA");
    state =  language.Get("STATE");
    discharge =  language.Get("DISCHARGE");
    float_charge =  language.Get("FLOAT_CHARGE");
    equal_charge =  language.Get("EQUAL_CHARGE");
    remain_vol =  language.Get("REMAIN_VOL");
    miss_vol =  language.Get("MISS_VOL");
    remain_time =  language.Get("REMAIN_TIME");
    no_exist =  language.Get("NO_EXIST");
    passwd_invalid =  language.Get("PASSWD_INVALID");
    input_illegal =  language.Get("INPUT_ILLEGAL");
    no_data =  language.Get("NO_DATA");
    trigger_v =  language.Get("TRIGGER_V");
    number =  language.Get("NUMBER");
    temp =  language.Get("TEMP");
    r_str =  language.Get("R");
    bat_info =  language.Get("BAT_INFO");
    no =  language.Get("NO");
    address_f =  language.Get("ADDRESS_F");
    r_test_f =  language.Get("R_TEST_F");
    r_testing =  language.Get("R_TESTING");
    r_test_ok =  language.Get("R_TEST_OK");
    set_ok =  language.Get("SET_OK");
    set_f =  language.Get("SET_F");
    wl_reset_ok =  language.Get("WHITE_LIST_RESET_OK");
    running =  language.Get("RUNNING");
    alarm_str =  language.Get("ALARM");
    normal =  language.Get("NORMAL");
    //new add
    project_config =  language.Get("PROJECT_CONFIG_03");
    version =  language.Get("VERSION");
    net_set_1 =  language.Get("NETWORK_SET_01");
    auto_addr_2 =  language.Get("AUTO_ADDRESS_02");
    r_test_3 =  language.Get("R_TEST_03");
    res_factory =  language.Get("R_FACTORY");
    north_set_1 =  language.Get("NORTH_SET_1");
    ip_set_2 =  language.Get("IP_SET_2");
    ip_whitelist_3 =  language.Get("IP_WHITE_3");
    north_dev_addr =  language.Get("NORTH_DEV_ADDR");
    north_port_num =  language.Get("NORTH_PORT");
    ip_addr_1 =  language.Get("IP_ADDR_1");
    net_mask_2 =  language.Get("NET_MASK_2");
    net_gate_3 =  language.Get("NET_GATE_3");
    ip_bond_4 =  language.Get("IP_BOND_4");
    ip_addr_1_1 =  language.Get("IP_ADDR_1_1");
    ip_addr_2_2 =  language.Get("IP_ADDR_2_2");
    ip_mask_1_1 =  language.Get("IP_MASK_1_1");
    ip_mask_2_2 =  language.Get("IP_MASK_2_2");
    ip_gate_1_1 =  language.Get("IP_GATE_1_1");
    ip_gate_2_2 =  language.Get("IP_GATE_2_2");
    bond_open =  language.Get("OPEN");
    bond_close =  language.Get("CLOSE");
    restore =  language.Get("RESTORE");
    sure_rfactory =  language.Get("SURE_R_FACTORY");
    restarting =  language.Get("RESTARTING");
    monitor =  language.Get("MONITOR");
    work_mod =  language.Get("WORK_MOD");
    st_full_charge =  language.Get("ST_FULL_CHARGE");
    st_charge =  language.Get("ST_CHARGE");
    st_discharge =  language.Get("ST_DISCHARGE");
    st_bat_offline =  language.Get("ST_OFFLINE");
    st_r_test =  language.Get("ST_R_TEST");
    st_cap_check =  language.Get("ST_CAP_CHECK");
    st_cap_discharge =  language.Get("ST_CAP_DISCHARGE");
    st_cap_wait =  language.Get("ST_CAP_WAIT");
    st_cap_charge =  language.Get("ST_CAP_CHARGE");
    cap_check =  language.Get("CAP_CHECK");
    addressing =  language.Get("ADDRESSING");
}
//   AddTelemetry(pid, "1_0_4", "剩余容量", "float", "%",
//                [&]() -> shared_ptr<Metric> { return make_shared<Metric>(remainVolume_, 1); });

XbmUIV3::XbmUIV3()
{
    RloadLanguage();
    WindowManager *wm = WindowManager::GetInstance();

    this->wSystem = wm->CreateWindow("SystemWindow");
    this->lbSystem = new ListBox(this->wSystem, 0, 0, 128, 32, false);
    //todo  只添加一个元素,要合并字符串
    this->lbSystem->AddItem((char*)(dev_state.c_str())); //设备运行状态
    this->lbSystem->AddItem((char*)(alarm_info.c_str()));   //告警信息
    this->lbSystem->AddEventHandler(this);
    this->wSystem->AddWidget(this->lbSystem);

    this->wMain = wm->CreateWindow("MainWindow");
    this->lbMain = new ListBox(this->wMain, 0, 0, 128, 32, true);
    this->lbMain->AddItem((char*)(real_time_alarm.c_str()));    //[1]实时告警
    this->lbMain->AddItem((char*)(real_time_data.c_str()));     //[2]实时数据"  //子页面有概览数据 +  详情数据
    this->lbMain->AddItem((char*)(project_config.c_str()));     //[3]工程配置   //need pwd
    this->lbMain->AddItem((char*)(version.c_str()));            //[4]版本信息

    this->lbMain->AddEventHandler(this);
    this->wMain->AddWidget(this->lbMain);

    this->wLV1 = wm->CreateWindow("GroupInput");
    this->wLV1->SetParent(this->wMain);
    this->teLV1 = new TextEditV3(this->wLV1, 0, 0, 128, 16);
    this->teLV1->SetTipMessage((char*)(input_g_num.c_str()));   //"输入组号:
    this->teLV1->SetMaxInputLength(2);
    this->teLV1->AddEventHandler(this);

    //组号输入框有edit和label
    this->lTip=new widget::Label(this->wLV1, 0, 16, 128, 16);
    this->wLV1->AddWidget(this->teLV1);
    this->wLV1->AddWidget(this->lTip);

    //use DataGrid but AutoScroll
    // wAutoScroll=wm->CreateWindow("AutoScroll");
    // wAutoScroll->SetParent(this->wLV1);
    // tScroll=new ListAutoScroll(this->wAutoScroll, 0, 0, 128, 32);
    // wAutoScroll->AddWidget(tScroll);

    winAlarmDG=wm->CreateWindow("AlarmDataGrid");
    winAlarmDG->SetParent(this->wLV1);


    //fill winDG at end of the file
    //菜单选中实时告警 - 输入组号 - 告警信息显示
    //2 菜单
    //////////////////////////////////////////////
    this->wLV2 = wm->CreateWindow("LV2");
    this->wLV2->SetParent(this->wMain);
    this->lbLV2 = new ListBox(this->wLV2, 0, 0, 128, 32, true);
    this->lbLV2->AddItem((char*)summary_data.c_str());  //概览数据
    this->lbLV2->AddItem((char*)detail_data.c_str());   //详情数据
    this->lbLV2->AddEventHandler(this);
    this->wLV2->AddWidget(this->lbLV2);



    this->wBatGrp = wm->CreateWindow("BatGroup");
    this->wBatGrp->SetParent(this->wLV2);
    this->teBatGrp = new TextEditV3(this->wBatGrp, 0, 0, 128, 16);
    this->teBatGrp->SetTipMessage((char*)input_g_num.c_str());     //电池组号
    this->teBatGrp->SetMaxInputLength(2);
    this->teBatGrp->AddEventHandler(this);

    this->lBatGrp=new widget::Label(this->wBatGrp, 0, 16, 128, 16);
    this->wBatGrp->AddWidget(this->teBatGrp);
    this->wBatGrp->AddWidget(this->lBatGrp);

    this->wBatNum = wm->CreateWindow("BatNum");
    this->wBatNum->SetParent(this->wBatGrp);
    this->teBatNum = new TextEditV3(this->wBatNum, 0, 0, 128, 16);
    this->teBatNum->SetTipMessage((char*)battery_no.c_str());  //电池编号
    this->teBatNum->SetMaxInputLength(3);
    this->teBatNum->AddEventHandler(this);

    this->lBatNum=new widget::Label(this->wBatNum, 0, 16, 128, 16);
    this->wBatNum->AddWidget(this->teBatNum);
    this->wBatNum->AddWidget(this->lBatNum);

    winDetail=wm->CreateWindow("BatDetailDataGrid");
    winDetail->SetParent(this->wBatNum);   //如果esc,退回到输入电池号的windows页面

    this->wLV2_1 = wm->CreateWindow("LV2_1");
    this->wLV2_1->SetParent(this->wLV2);
    this->lbLV2_1 = new ListBox(this->wLV2_1, 0, 0, 128, 32, true);
    this->lbLV2_1->AddItem((char*)env_temp.c_str());        //环境温度
    this->lbLV2_1->AddItem((char*)group_info.c_str());      //电池组信息
    this->lbLV2_1->AddEventHandler(this);
    this->wLV2_1->AddWidget(this->lbLV2_1);

    // wTemparature=wm->CreateWindow("Temprature");
    // wTemparature->SetParent(this->wLV2_1);
    // tsTemparature=new ListAutoScroll(this->wTemparature, 0, 0, 128, 32);
    // wTemparature->AddWidget(tsTemparature);

    winEnvTempDG=wm->CreateWindow("EnvTempDataGrid");
    winEnvTempDG->SetParent(this->wLV2_1);

    this->wBatGrpOverview = wm->CreateWindow("BatGroupOverview");
    this->wBatGrpOverview->SetParent(this->wLV2_1);
    this->teBatGrpOverview = new TextEditV3(this->wBatGrpOverview, 0, 0, 128, 16);
    this->teBatGrpOverview->SetTipMessage((char*)input_g_num.c_str());     //电池组号
    this->teBatGrpOverview->SetMaxInputLength(2);
    this->teBatGrpOverview->AddEventHandler(this);

    this->lBatGrpOverview=new widget::Label(this->wBatGrpOverview, 0, 16, 128, 16);
    this->wBatGrpOverview->AddWidget(this->teBatGrpOverview);
    this->wBatGrpOverview->AddWidget(this->lBatGrpOverview);

    winGroupInfo=wm->CreateWindow("GroupInfoOverview");
    winGroupInfo->SetParent(this->wBatGrpOverview);


    this->wProjectSet = wm->CreateWindow("POJECT_SET");
    this->wProjectSet->SetParent(this->wMain);
    this->lbProjectSet = new ListBox(this->wProjectSet, 0, 0, 128, 32, true);
    this->lbProjectSet->AddItem((char*)net_set_1.c_str());      //网络设置
    this->lbProjectSet->AddItem((char*)auto_addr_2.c_str());    //自动编址
    this->lbProjectSet->AddItem((char*)r_test_3.c_str());       //内阻测试
    this->lbProjectSet->AddItem((char*)res_factory.c_str());    //恢复出厂
    // this->lbProjectSet->AddItem((char*)change_passwd.c_str());    //修改密码

    this->lbProjectSet->AddEventHandler(this);
    this->wProjectSet->AddWidget(this->lbProjectSet);

    this->wNetSet = wm->CreateWindow("NETWORK_SET_WIN");
    this->wNetSet->SetParent(this->wProjectSet);
    this->lbNetSet = new ListBox(this->wNetSet, 0, 0, 128, 32, true);
    this->lbNetSet->AddItem((char*)north_set_1.c_str());    //北向设置
    this->lbNetSet->AddItem((char*)ip_set_2.c_str());       //IP设置
    this->lbNetSet->AddItem((char*)ip_whitelist_3.c_str()); //IP白名单
    this->lbNetSet->AddEventHandler(this);
    this->wNetSet->AddWidget(this->lbNetSet);

    this->wNorthSet = wm->CreateWindow("NETWORK_NORTH_SET");
    this->wNorthSet->SetParent(this->wNetSet);
    this->lbNorthSet = new ListBox(this->wNorthSet, 0, 0, 128, 32, true);
    this->lbNorthSet->AddItem("ModbusTCP");    //modbus-tcp
    this->lbNorthSet->AddItem("ModbusRTU");       //modbus-rtu
    this->lbNorthSet->AddItem("ModbusRTU-S"); //modbus-rtu-s
    // this->lbNorthSet->AddItem("SNMP"); //snmp
    this->lbNorthSet->AddEventHandler(this);
    this->wNorthSet->AddWidget(this->lbNorthSet);

    this->wNorthModbusTcp = wm->CreateWindow("NORTH_MODBUS_TCP");
    this->wNorthModbusTcp->SetParent(this->wNorthSet);
    this->teNorthModbusTcp = new TextEditV3(this->wNorthModbusTcp, 0, 0, 128, 16);
    this->teNorthModbusTcp->SetTipMessage((char *)north_port_num.c_str());
    this->teNorthModbusTcp->SetMaxInputLength(5);
    std::string defPort = "00502";
    this->teNorthModbusTcp->SetDefaultText(defPort);
    this->teNorthModbusTcp->AddEventHandler(this);
    this->wNorthModbusTcp->AddWidget(this->teNorthModbusTcp);
    //add label can work well, but no need now
    this->lNorthModbusTcp=new widget::Label(this->wNorthModbusTcp, 0, 16, 128, 16);
    this->wNorthModbusTcp->AddWidget(this->lNorthModbusTcp);

    this->wNorthModbusRTU = wm->CreateWindow("NORTH_MODBUS_RTU");
    this->wNorthModbusRTU->SetParent(this->wNorthSet);
    this->teNorthModbusRTU = new TextEditV3(this->wNorthModbusRTU, 0, 0, 128, 16);
    this->teNorthModbusRTU->SetTipMessage((char *)north_dev_addr.c_str());
    this->teNorthModbusRTU->SetMaxInputLength(2);
    std::string defAddr = "01";
    this->teNorthModbusRTU->SetDefaultText(defAddr);
    this->teNorthModbusRTU->AddEventHandler(this);
    this->wNorthModbusRTU->AddWidget(this->teNorthModbusRTU);
    this->lNorthModbusRTU=new widget::Label(this->wNorthModbusRTU, 0, 16, 128, 16);
    this->wNorthModbusRTU->AddWidget(this->lNorthModbusRTU);

    this->wNorthModbusRTUS = wm->CreateWindow("NORTH_MODBUS_RTU_S");
    this->wNorthModbusRTUS->SetParent(this->wNorthSet);
    this->teNorthModbusRTUS = new TextEditV3(this->wNorthModbusRTUS, 0, 0, 128, 16);
    this->teNorthModbusRTUS->SetTipMessage((char *)north_dev_addr.c_str());
    this->teNorthModbusRTUS->SetMaxInputLength(2);
    // this->teNorthModbusRTUS->SetDefaultText(defAddr);
    this->teNorthModbusRTUS->AddEventHandler(this);
    this->wNorthModbusRTUS->AddWidget(this->teNorthModbusRTUS);
    this->lNorthModbusRTUS=new widget::Label(this->wNorthModbusRTUS, 0, 16, 128, 16);
    this->wNorthModbusRTUS->AddWidget(this->lNorthModbusRTUS);

    // this->wNorthSnmp = wm->CreateWindow("NORTH_SNMP");
    // this->wNorthSnmp->SetParent(this->wNorthSet);
    // this->teNorthSnmp = new TextEditV3(this->wNorthSnmp, 0, 0, 128, 16);
    // this->teNorthSnmp->SetTipMessage((char *)north_port_num.c_str());
    // this->teNorthSnmp->SetMaxInputLength(4);
    // this->teNorthSnmp->AddEventHandler(this);
    // this->wNorthSnmp->AddWidget(this->teNorthSnmp);
    // this->lNorthSnmp=new widget::Label(this->wNorthSnmp, 0, 16, 128, 16);
    // this->wNorthSnmp->AddWidget(this->lNorthSnmp);

    this->wIpSet = wm->CreateWindow("WIN_TOP_IP_SET");
    this->wIpSet->SetParent(this->wNetSet);
    this->lbIpSet = new ListBox(this->wIpSet, 0, 0, 128, 32, true);
    this->lbIpSet->AddItem((char*)ip_addr_1.c_str());   //[1]ip地址
    this->lbIpSet->AddItem((char*)net_mask_2.c_str());  //[2]子网掩码
    this->lbIpSet->AddItem((char*)net_gate_3.c_str());  //[3]默认
    this->lbIpSet->AddItem((char*)ip_bond_4.c_str());   //[3]ip绑定
    this->lbIpSet->AddEventHandler(this);    //
    this->wIpSet->AddWidget(this->lbIpSet);

    this->wMuitiIpSet = wm->CreateWindow("WIN_MULTI_TOP_IP_SET");
    this->wMuitiIpSet->SetParent(this->wIpSet);
    this->lbMultiIpSet = new ListBox(this->wMuitiIpSet, 0, 0, 128, 32, true);
    this->lbMultiIpSet->AddItem((char*)ip_addr_1_1.c_str());   //[1]ip1
    this->lbMultiIpSet->AddItem((char*)ip_addr_2_2.c_str());  //[2]ip2
    this->lbMultiIpSet->AddEventHandler(this);    //
    this->wMuitiIpSet->AddWidget(this->lbMultiIpSet);

    //IP BOND
    this->wIpBondSet = wm->CreateWindow("WIN_IP_BOND");
    this->wIpBondSet->SetParent(this->wIpSet);
    this->lbIpBondSet = new ListBox(this->wIpBondSet, 0, 0, 128, 32, true);
    //顺序与bondsttus一致
    this->lbIpBondSet->AddItem((char*)bond_close.c_str());
    this->lbIpBondSet->AddItem((char*)bond_open.c_str());
    this->lbIpBondSet->AddEventHandler(this);    //
    this->wIpBondSet->AddWidget(this->lbIpBondSet);

    //重置白名单
    this->wWhiteListSet = wm->CreateWindow("WIN_WHITE_LIST_RESTORE");
    this->wWhiteListSet->SetParent(this->wIpSet);
    this->lbWhiteListet = new ListBox(this->wWhiteListSet, 0, 0, 128, 32, true);
    this->lbWhiteListet->AddItem((char*)restore.c_str());   //[1]ip1
    this->lbWhiteListet->AddEventHandler(this);    //
    this->wWhiteListSet->AddWidget(this->lbWhiteListet);

    this->wRestore = wm->CreateWindow("WIN_RESTORE");
    this->wRestore->SetParent(this->wMain);
    this->lbRestore = new ListBox(this->wRestore, 0, 0, 128, 16, true);
    this->lbRestore->AddItem((char*)sure_rfactory.c_str());   //[1]ip1
    this->lbRestore->AddEventHandler(this);    //
    this->wRestore->AddWidget(this->lbRestore);
    // Window *wNetSetResult;
    // widget::Label *lNetSetResult;

    this->wIP1 = wm->CreateWindow("WIM_IP_SET_1");
    this->wIP1->SetParent(this->wMuitiIpSet);
    this->teIP1 = new IPEditV3(this->wIP1, 0, 16, 128, 16);
    this->teIP1->AddEventHandler(this);
    this->wIP1->AddWidget(this->teIP1);
    this->lIP1 = new widget::Label(this->wIP1, 0, 0, 128, 16);
    this->lIP1->SetText(input_ip.c_str());
    this->wIP1->AddWidget(this->lIP1);

    this->wIP2 = wm->CreateWindow("WIM_IP_SET_2");
    this->wIP2->SetParent(this->wMuitiIpSet);
    this->teIP2 = new IPEditV3(this->wIP2, 0, 16, 128, 16);
    this->teIP2->AddEventHandler(this);
    this->wIP2->AddWidget(this->teIP2);
    this->lIP2 = new widget::Label(this->wIP2, 0, 0, 128, 16);
    this->lIP2->SetText(input_ip.c_str());
    this->wIP2->AddWidget(this->lIP1);

    this->wMuitiMaskSet = wm->CreateWindow("WIN_TOP_MASK_SET");
    this->wMuitiMaskSet->SetParent(this->wIpSet);
    this->lbMultiMaskSet = new ListBox(this->wMuitiMaskSet, 0, 0, 128, 32, true);
    this->lbMultiMaskSet->AddItem((char*)ip_mask_1_1.c_str());   //[1]ip地址
    this->lbMultiMaskSet->AddItem((char*)ip_mask_2_2.c_str());  //[2]子网掩码
    this->lbMultiMaskSet->AddEventHandler(this);    //
    this->wMuitiMaskSet->AddWidget(this->lbMultiMaskSet);

    this->wMask1 = wm->CreateWindow("WIM_MASK_SET_1");
    this->wMask1->SetParent(this->wMuitiMaskSet);
    this->teMask1 = new IPEditV3(this->wMask1, 0, 16, 128, 16);
    this->teMask1->AddEventHandler(this);
    this->wMask1->AddWidget(this->teMask1);
    this->lMask1 = new widget::Label(this->wMask1, 0, 0, 128, 16);
    this->lMask1->SetText(input_netmask.c_str());
    this->wMask1->AddWidget(this->lMask1);

    this->wMask2 = wm->CreateWindow("WIM_MASK _SET_2");
    this->wMask2->SetParent(this->wMuitiMaskSet);
    this->teMask2 = new IPEditV3(this->wMask2, 0, 16, 128, 16);
    this->teMask2->AddEventHandler(this);
    this->wMask2->AddWidget(this->teMask2);
    this->lMask2 = new widget::Label(this->wMask2, 0, 0, 128, 16);
    this->lMask2->SetText(input_netmask.c_str());
    this->wMask2->AddWidget(this->lMask2);

    //gateway
    this->wMuitiGateSet = wm->CreateWindow("WIN_TOP_GATE_SET");
    this->wMuitiGateSet->SetParent(this->wIpSet);
    this->lbMultiGateSet = new ListBox(this->wMuitiGateSet, 0, 0, 128, 32, true);
    this->lbMultiGateSet->AddItem((char*)ip_gate_1_1.c_str());   //[1]ip地址
    this->lbMultiGateSet->AddItem((char*)ip_gate_2_2.c_str());  //[2]子网掩码
    this->lbMultiGateSet->AddEventHandler(this);    //
    this->wMuitiGateSet->AddWidget(this->lbMultiGateSet);

    this->wGate1 = wm->CreateWindow("WIM_GATE_SET_1");
    this->wGate1->SetParent(this->wMuitiGateSet);
    this->teGate1 = new IPEditV3(this->wGate1, 0, 16, 128, 16);
    this->teGate1->AddEventHandler(this);
    this->wGate1->AddWidget(this->teGate1);
    this->lGate1 = new widget::Label(this->wGate1, 0, 0, 128, 16);
    this->lGate1->SetText(input_gw.c_str());
    this->wGate1->AddWidget(this->lGate1);

    this->wGate2 = wm->CreateWindow("WIM_GATE _SET_2");
    this->wGate2->SetParent(this->wMuitiGateSet);
    this->teGate2 = new IPEditV3(this->wGate2, 0, 16, 128, 16);
    this->teGate2->AddEventHandler(this);
    this->wGate2->AddWidget(this->teGate2);
    this->lGate2 = new widget::Label(this->wGate2, 0, 0, 128, 16);
    this->lGate2->SetText(input_gw.c_str());
    this->wGate2->AddWidget(this->lGate2);

    ///////自动编组
    this->wPortSel = wm->CreateWindow("PortSelect");
    this->wPortSel->SetParent(this->wProjectSet);
    this->tePortSel = new TextEditV3(this->wPortSel, 0, 0, 128, 16);
    this->tePortSel->SetTipMessage((char*)port_no.c_str());     //端口编号
    this->tePortSel->SetMaxInputLength(1);
    std::string defXbusNo = "1";
    this->tePortSel->SetDefaultText(defXbusNo);
    this->tePortSel->AddEventHandler(this);

    this->lPortSel=new widget::Label(this->wPortSel, 0, 16, 128, 16);
    this->wPortSel->AddWidget(this->tePortSel);
    this->wPortSel->AddWidget(this->lPortSel);

    ///内阻测试,手动 + 自动
    this->wRTest = wm->CreateWindow("RTest");
    this->wRTest->SetParent(this->wProjectSet);
    this->lbRTest = new ListBox(this->wRTest, 0, 0, 128, 32, true);
    this->lbRTest->AddItem((char*)r_manual_test.c_str());
    this->lbRTest->AddItem((char*)r_auto_test.c_str());
    this->lbRTest->AddEventHandler(this);
    this->wRTest->AddWidget(this->lbRTest);


//this win will be used as wingno
    this->wRManualTest = wm->CreateWindow("RManualTest");
    this->wRManualTest->SetParent(this->wRTest);
    this->teRManualTest = new TextEditV3(this->wRManualTest, 0, 0, 128, 16);
    this->teRManualTest->SetTipMessage((char*)input_g_num.c_str());
    this->teRManualTest->SetMaxInputLength(2);
    this->teRManualTest->SetDefaultText("01");
    this->teRManualTest->AddEventHandler(this);
    this->wRManualTest->AddWidget(this->teRManualTest);
    this->lRManualTest=new widget::Label(this->wRManualTest, 0, 16, 128, 16);
    this->wRManualTest->AddWidget(this->lRManualTest);

    this->wRRAutoTestSuper = wm->CreateWindow("RManualTest");
    this->wRRAutoTestSuper->SetParent(this->wRTest);
    this->teRAutoTestSuper = new TextEditV3(this->wRRAutoTestSuper, 0, 0, 128, 16);
    this->teRAutoTestSuper->SetTipMessage((char*)input_g_num.c_str());
    this->teRAutoTestSuper->SetMaxInputLength(2);
    this->teRAutoTestSuper->SetDefaultText("01");
    this->teRAutoTestSuper->AddEventHandler(this);
    this->wRRAutoTestSuper->AddWidget(this->teRAutoTestSuper);
    this->lRAutoTestSuper=new widget::Label(this->wRRAutoTestSuper, 0, 16, 128, 16);
    this->wRRAutoTestSuper->AddWidget(this->lRAutoTestSuper);

//auto test need input gno first, so parent should be wingno
    this->wRAutoTest = wm->CreateWindow("RAutoTest");
    this->wRAutoTest->SetParent(this->wRRAutoTestSuper);
    this->lbRAutoTest = new ListBox(this->wRAutoTest, 0, 0, 128, 32, true);
    this->lbRAutoTest->AddItem((char*)input_cycle.c_str());
    this->lbRAutoTest->AddItem((char*)input_time.c_str());
    this->lbRAutoTest->AddEventHandler(this);    //
    this->wRAutoTest->AddWidget(this->lbRAutoTest);

    this->wRAutoTestCycle = wm->CreateWindow("RAutoTestCycle");
    this->wRAutoTestCycle->SetParent(this->wRAutoTest);
    this->teRAutoTestCycle = new TextEditV3(this->wRAutoTestCycle, 0, 0, 128, 16);
    this->teRAutoTestCycle->SetTipMessage((char *)input_cycle_colon.c_str());
    this->teRAutoTestCycle->SetMaxInputLength(2);
    this->teRAutoTestCycle->SetDefaultText("30");
    this->teRAutoTestCycle->AddEventHandler(this);
    this->wRAutoTestCycle->AddWidget(this->teRAutoTestCycle);
    this->lRAutoTestCycle=new widget::Label(this->wRAutoTestCycle, 0, 16, 128, 16);
    this->wRAutoTestCycle->AddWidget(this->lRAutoTestCycle);

//cycle set
    this->wRAutoTestTime = wm->CreateWindow("RAutoTestTime");
    this->wRAutoTestTime->SetParent(this->wRAutoTest);
    this->teRAutoTestTime = new TextEditV3(this->wRAutoTestTime, 0, 0, 128, 16);
    this->teRAutoTestTime->SetTipMessage((char*)input_time_colon.c_str());
    teRAutoTestTime->SwitchTime(true);
    this->teRAutoTestTime->SetMaxInputLength(5);
    this->teRAutoTestTime->SetDefaultText("13:00");
    this->teRAutoTestTime->AddEventHandler(this);
    this->wRAutoTestTime->AddWidget(this->teRAutoTestTime);
    this->lRAutoTestTime = new widget::Label(this->wRAutoTestTime, 0, 16, 128, 16);
    this->wRAutoTestTime->AddWidget(this->lRAutoTestTime);
    //密码输入
    /////////////////////////////////////
    this->wPasswd = wm->CreateWindow("Password");
    this->wPasswd->SetParent(this->wMain);

    this->tePasswd = new TextEditV3(this->wPasswd, 0, 15, 128, 16);
    this->tePasswd->SetTipMessage((char*)"  ");
    this->tePasswd->SetMaxInputLength(4);
    this->tePasswd->SetPassword(true);
    this->tePasswd->AddEventHandler(this);
    this->wPasswd->AddWidget(this->tePasswd);

    this->lPasswd = new widget::Label(this->wPasswd, 0, 0, 128, 16);
    // this->lPasswd->SetText("请输入密码");
    this->lPasswd->SetText(input_passwd.c_str());
    this->wPasswd->AddWidget(this->lPasswd);

////////////////////////////////new passwd
    this->wNewPasswd = wm->CreateWindow("NewPassword");
    this->wNewPasswd->SetParent(this->wMain);
    this->teNewPasswd = new TextEditV3(this->wNewPasswd, 0, 15, 128, 16);
    this->teNewPasswd->SetTipMessage((char*)"  ");
    this->teNewPasswd->SetMaxInputLength(4);
    this->teNewPasswd->SetPassword(true);
    this->teNewPasswd->AddEventHandler(this);
    this->wNewPasswd->AddWidget(this->teNewPasswd);
    this->lNewPasswd = new widget::Label(this->wNewPasswd, 0, 0, 128, 16);
    // this->lPasswd->SetText("请输入密码");
    this->lNewPasswd->SetText(input_new_passwd.c_str());
    this->wNewPasswd->AddWidget(this->lNewPasswd);

    this->wChangePasswdResult= wm->CreateWindow("NewPasswordResult");
    this->wChangePasswdResult->SetParent(this->wNewPasswd);
    this->lChangePasswdResult = new widget::Label(this->wChangePasswdResult, 0,8, 128, 16);
    this->wChangePasswdResult->AddWidget(this->lChangePasswdResult);

    this->wNet = wm->CreateWindow("Net");
    this->wNet->SetParent(this->wMain);
    this->lbNet = new ListBox(this->wNet, 0, 0, 128, 32, true);
    // this->lbNet->AddItem((char*)"IP地址");
    // this->lbNet->AddItem((char*)"子网掩码");
    // this->lbNet->AddItem((char*)"默认网关");
    // this->lbNet->AddItem((char*)"重置白名单");
    this->lbNet->AddItem((char*)ip_address.c_str());
    this->lbNet->AddItem((char*)netmask_str.c_str());
    this->lbNet->AddItem((char*)default_gw.c_str());
    this->lbNet->AddItem((char*)reset_whitelist.c_str());
    this->lbNet->AddEventHandler(this);
    this->wNet->AddWidget(this->lbNet);

    //网络设置-IP设置-ip地址
    // this->wIP1 = wm->CreateWindow("IPAddress");
    // this->wIP1->SetParent(this->wNet);
    // this->teIP1 = new IPEdit(this->wIP1, 0, 15, 128, 16);
    // this->teIP1->AddEventHandler(this);
    // this->wIP1->AddWidget(this->teIP1);
    // this->lIP1 = new widget::Label(this->wIP1, 0, 0, 128, 16);
    // // this->lIP1->SetText("输入IP:");
    // this->lIP1->SetText(input_ip.c_str());
    // this->wIP1->AddWidget(this->lIP1);

    // mask
    this->wMask = wm->CreateWindow("Mask");
    this->wMask->SetParent(this->wNet);
    this->teMask = new IPEdit(this->wMask, 0, 15, 128, 16);
    this->teMask->AddEventHandler(this);
    this->wMask->AddWidget(this->teMask);
    this->lMask = new widget::Label(this->wMask, 0, 0, 128, 16);
    // this->lMask->SetText("输入子网掩码:");
    this->lMask->SetText(input_netmask.c_str());
    this->wMask->AddWidget(this->lMask);
    //Gateway
    this->wGateway = wm->CreateWindow("Gateway");
    this->wGateway->SetParent(this->wNet);
    this->teGateway = new IPEdit(this->wGateway, 0, 15, 128, 16);
    this->teGateway->AddEventHandler(this);
    this->wGateway->AddWidget(this->teGateway);
    this->lGateway = new widget::Label(this->wIP1, 0, 0, 128, 16);
    // this->lGateway->SetText("输入网关:");
    this->lGateway->SetText(input_gw.c_str());
    this->wGateway->AddWidget(this->lGateway);

    this->wWhiteList = wm->CreateWindow("WhiteList");
    this->wWhiteList->SetParent(this->wNet);
    //the max len need be modified
    this->teWhiteList = new TextEditV3(this->wWhiteList, 0, 0, 128, 16);
    // this->teWhiteList->SetTipMessage((char*)"确认重置白名单");
    this->teWhiteList->SetTipMessage((char*)confirm_wl.c_str());
    this->teWhiteList->SetMaxInputLength(3);
    this->teWhiteList->AddEventHandler(this);
    this->lWhiteList=new widget::Label(this->wWhiteList, 0, 16, 128, 16);
    this->wWhiteList->AddWidget(this->teWhiteList);
    this->wWhiteList->AddWidget(this->lWhiteList);

    this->wNetSetResult= wm->CreateWindow("NetSet");
    this->lNetSetResult = new widget::Label(this->wNetSetResult, 0,8, 128, 16);
    this->wNetSetResult->AddWidget(this->lNetSetResult);

    this->wSetResult= wm->CreateWindow("NetSet");
    this->lSetResult = new widget::Label(this->wSetResult, 0,8, 128, 16);
    this->wSetResult->AddWidget(this->lSetResult);

    this->wVersion= wm->CreateWindow("VERSION");
    this->lOsVersion = new widget::Label(this->wVersion, 0,0, 128, 16);
    this->wVersion->AddWidget(this->lOsVersion);
    this->lFwVersion = new widget::Label(this->wVersion, 0,16, 128, 16);
    this->wVersion->AddWidget(this->lFwVersion);
    this->wVersion->SetParent(wMain);


    timeCount = UtilTime::GetSystemTimeCount();
    //because
    //mod x or y. mod用于设置父子关系.
    // dgDetail = new DataGrid(this->winDetail, 0, 0, 128, 16, true,2,
    //     [&](char mod, int field, int batNum)->std::string{
    //         SPDLOG_TRACE("------00 in detail getter mod:{0} x_field:{1} batNum:{2}", mod,field,batNum);

    //         std::string ret = "FAILED";
    //         std::string batNumStr = this->teBatNum->GetText();
    //         int batNumIput = parseInt(batNumStr.c_str());
    //         int dstBatNum = batNum;

    //         auto group = GroupManager::GetInstance().GetGroup(m_iGroupIndex -1);
    //         if (nullptr == group ){
    //             return "GROUP NOT FOUND";
    //         }
    //         //first in Detail win
    //         int batCount = 0;
    //         if(true == batNumSet){
    //             dstBatNum = batNumIput;
    //             batNumSet = false;
    //             batCount = group->GetBatsSize();
    //             dgDetail->SetMaxXY(3,batCount);
    //         }else{
    //             dstBatNum +=1;  //group need [1...n]
    //         }
    //         //special char ＜  ＞ △ ∧  ∨
    //         SPDLOG_TRACE("------01 in detail getter mod:{0} x_field:{1} y_bat:{2} bC:{3}", mod,field,dstBatNum, batCount);

    //         auto bat = group->GetBattery(dstBatNum);
    //         if(nullptr == bat){
    //             return "BAT NOT FOUND";
    //         }
    //         auto bmd = bat->GetMeasureData();
    //         float v = std::get<0>(bmd);
    //         float t = std::get<1>(bmd);
    //         float r = std::get<2>(bmd);
    //         float tR = std::get<6>(bmd);
    //         auto bcd = bat->GetCalcData();
    //         float vE = std::get<0>(bcd);
    //         float rR = std::get<2>(bcd);
    //         // 0:v 1:t 2:r
    //         int pos_1 = 28;
    //         int pos_2 = 74;
    //         int pos_3 = 118;
    //         switch (field)
    //         {
    //         case 0:{
    //             dgDetail->ClearItems();
    //             if('x' == mod){
    //                 dgDetail->AddItem("<", UtilString::IntToFString(dstBatNum, 3).c_str(),0 );     //电压V
    //             }else{
    //                 dgDetail->AddItem("^", UtilString::IntToFString(dstBatNum, 3).c_str(), 0);     //电压V
    //             }
    //             string v_str = "NA";
    //             if(v > -99998){
    //                 v_str = UtilString::FloatToString(v, 3);
    //             }
    //             string ve_str = "NA";
    //             if(vE > -99998){
    //                 ve_str = UtilString::FloatToString(vE, 3);
    //             }
    //             v_str = "13.12";
    //             ve_str = "-2.12";
    //             dgDetail->AddItem("V(v)", v_str.c_str(),pos_1);     //第二列
    //             dgDetail->AddItem("△V(v)", ve_str.c_str(),pos_2);     //第三列
    //             if('x' == mod){
    //                 dgDetail->AddItem(">", " ", pos_3);     //电压V
    //             }else{
    //                 dgDetail->AddItem("v", " ", pos_3);     //电压V
    //             }
    //             break;}
    //         case 1:
    //             dgDetail->ClearItems();
    //             if('x' == mod){
    //                 dgDetail->AddItem("<", UtilString::IntToFString(dstBatNum, 3).c_str(), 0);     //电压V
    //             }else{
    //                 dgDetail->AddItem("^", UtilString::IntToFString(dstBatNum, 3).c_str(), 0);     //电压V
    //             }
    //             dgDetail->AddItem("T(℃)",UtilString::FloatToString(t, 3).c_str(), pos_1);
    //             dgDetail->AddItem("△T(℃/S)", UtilString::FloatToString(vE, 3).c_str(), 64);     //电压均衡度

    //             if('x' == mod){
    //                 dgDetail->AddItem(">", " ", pos_3);     //电压V
    //             }else{
    //                 dgDetail->AddItem("v", " ", pos_3);     //电压V
    //             }
    //             // tScroll->AddItem((temp+"℃").c_str() ,UtilString::FloatToString(t, 1).c_str());  //温度℃
    //             break;
    //         case 2:
    //             dgDetail->ClearItems();
    //             if('x' == mod){
    //                 dgDetail->AddItem("<", UtilString::IntToFString(dstBatNum, 3).c_str(), 0);     //电压V
    //             }else{
    //                 dgDetail->AddItem("^", UtilString::IntToFString(dstBatNum, 3).c_str(), 0);     //电压V
    //             }
    //             dgDetail->AddItem("R(mΩ)",UtilString::FloatToString(t, 3).c_str(),pos_1);
    //             dgDetail->AddItem("△R(%)", UtilString::FloatToString(rR, 3).c_str(), 64);     //电压均衡度                if('x' == mod){
    //             if('x' == mod){
    //                 dgDetail->AddItem(">", " ", pos_3);     //电压V
    //             }else{
    //                 dgDetail->AddItem("v", " ", pos_3);     //电压V
    //             }
    //             // tScroll->AddItem((r_str+"mΩ").c_str(),UtilString::FloatToString(r, 2).c_str());     //内阻mΩ
    //             break;
    //         default:
    //             break;
    //         }
    //     return SUCCESS;
    //     });
    // winDetail->AddWidget(dgDetail);
//new dg
    dgv2Detail = new DataGridV2(this->winDetail, 0, 0, 128, 16, true,2,
        [&](char mod, int field, int batNum)->std::string{
            SPDLOG_TRACE("------00 in detail getter mod:{0} x_field:{1} batNum:{2}", mod,field,batNum);

            std::string ret = "FAILED";
            std::string batNumStr = this->teBatNum->GetText();
            int batNumIput = parseInt(batNumStr.c_str());
            int dstBatNum = batNum;

            auto group = GroupManager::GetInstance().GetGroup(m_iGroupIndex -1);
            if (nullptr == group ){
                SPDLOG_ERROR("group not found, gno:{0}", m_iGroupIndex);
                return "GROUP NOT FOUND";
            }
            //first in Detail win
            int batCount = 0;
            if(true == batNumSet){
                dstBatNum = batNumIput;
                batNumSet = false;
                batCount = group->GetBatsSize();
                dgv2Detail->SetMaxXY(3,batCount);
            }else{
                dstBatNum +=1;  //group need [1...n]
            }
            //special char ＜  ＞ △ ∧  ∨
            SPDLOG_TRACE("------01 in detail getter mod:{0} x_field:{1} y_bat:{2} bC:{3}", mod,field,dstBatNum, batCount);

            auto bat = group->GetBattery(dstBatNum);
            if(nullptr == bat){
                SPDLOG_ERROR("group not found, gno:{0} batno:{1}", m_iGroupIndex, dstBatNum);
                return "BAT NOT FOUND";
            }
            auto bmd = bat->GetMeasureData();
            float v = std::get<0>(bmd);
            float t = std::get<1>(bmd);
            float r = std::get<2>(bmd);
            float tR = std::get<6>(bmd);
            auto bcd = bat->GetCalcData();
            float vE = std::get<0>(bcd);
            float rR = std::get<2>(bcd);
            SPDLOG_ERROR("------ttt after bat get data v:{0} t:{1} r:{2} ve:{3} rr:{4}", v,t,r,vE,rR);

            // 0:v 1:t 2:r
            switch (field)
            {
            case 0:
            {
                dgv2Detail->ClearItems();
                string v_str = "NA";
                if(v > -99998){
                    v_str = UtilString::FloatToString(v, 2);
                }
                string ve_str = "NA";
                if(vE > -99998){
                    ve_str = UtilString::FloatToString(vE, 2);
                }
                std::vector<std::string> values_1 = {"<","V(v)","△V(v)",">"};
                std::vector<int> poses_1 = {0, 20, 66, 120};
                std::vector<std::string> values_2 = {UtilString::IntToFString(dstBatNum, 3), v_str, ve_str};
                std::vector<int> poses_2 = {0, 28, 88};
                if('y' == mod){
                    values_1 = {"^","V(v)","△V(v)","v"};
                }
                dgv2Detail->AddItem(values_1, poses_1);
                dgv2Detail->AddItem(values_2, poses_2);
                break;
            }
            case 1:
            {
                dgv2Detail->ClearItems();

                string v_str = "NA";
                if(t > -99998){
                    v_str = UtilString::FloatToString(t, 2);
                }
                string ve_str = "NA";
                if(tR > -99998){
                    ve_str = UtilString::FloatToString(tR, 2);
                }
                std::vector<std::string> values_1 = {"<","T(℃)","△T(℃/S)",">"};
                std::vector<int> poses_1 = {0, 10, 50, 120};
                std::vector<std::string> values_2 = {UtilString::IntToFString(dstBatNum, 3), v_str, ve_str};
                std::vector<int> poses_2 = {0, 28, 88};
                if('y' == mod){
                    values_1 = {"^","T(℃)","△T(℃/S)","v"};
                }
                dgv2Detail->AddItem(values_1, poses_1);
                dgv2Detail->AddItem(values_2, poses_2);
                break;
            }
            case 2:
            {
                dgv2Detail->ClearItems();

                string v_str = "NA";
                if(t > -99998){
                    v_str = UtilString::FloatToString(r, 2);
                }
                string ve_str = "NA";
                if(rR > -99998){
                    ve_str = UtilString::FloatToString(rR, 2);
                }
                std::vector<std::string> values_1 = {"<","R(mΩ)","△R(%)",">"};
                std::vector<int> poses_1 = {0, 16, 66, 120};
                std::vector<std::string> values_2 = {UtilString::IntToFString(dstBatNum, 3), v_str, ve_str};
                std::vector<int> poses_2 = {0, 28, 88};
                if('y' == mod){
                    values_1 = {"^","R(mΩ)","△R(%)","v"};
                }
                dgv2Detail->AddItem(values_1, poses_1);
                dgv2Detail->AddItem(values_2, poses_2);
                break;
            }
            default:
                break;
            }
        return SUCCESS;
        });
    winDetail->AddWidget(dgv2Detail);

    //mod only x in alarm
    dgAlarmDG = new DataGrid(this->winAlarmDG, 0, 0, 128, 16, true,1,
        [&](int mod, int alarm_no, int field)->std::string{
            int grpNum = m_iGroupIndex;
            auto& aMng = AlarmManager::GetInstance();
            auto[alarm_ptr, alarm_c] = aMng.GetSpecificRealTimeAlarm(grpNum, alarm_no);
            dgAlarmDG->SetMaxXY(alarm_c, -1);
            SPDLOG_TRACE("------ alarm getter mod:{0} alarm_no:{1} field:{2} alarm_c:{3}", mod,alarm_no,field, alarm_c);

            if(nullptr != alarm_ptr){
                dgAlarmDG->ClearItems();
                auto[sName, sContent] = alarm_ptr->GetAlarmModuleAndMsg();
                if (sName != "" || sContent != "") {
                    //分生2行显示
                    char line1[80];
                    int line1Len=0;
                    int cNum1=0;
                    int cNum2=0;
                    char line2[80];
                    int line2Len=0;
                    memset(line1,0, 80);
                    memset(line2,0, 80);
                    char *c1=(char*)sName.c_str();
                    char *c2=(char*)sContent.c_str();

                    while(*c1!='\0'){
                        if(((*c1) &0x80)==0){ //单字节
                            line1[line1Len]=*c1;
                            line1Len++;
                            c1++;
                            cNum1++;
                        }else if( ((*c1) &0xe0) ==0xc0) { //双字节
                            line1[line1Len]=*c1;
                            c1++;
                            line1[line1Len+1]=*c1;
                            c1++;
                            line1Len+=2;
                            cNum1+=2;
                        }else if(((*c1) &0xf0) ==0xe0){ //三字节
                            line1[line1Len]=*c1;
                            c1++;
                            line1[line1Len+1]=*c1;
                            c1++;
                            line1[line1Len+2]=*c1;
                            c1++;
                            line1Len+=3;
                            cNum1+=2;
                        }
                    }

                    while(*c2!='\0'){
                        if(((*c2) &0x80)==0){ //单字节
                            line2[line2Len]=*c2;
                            line2Len++;
                            c2++;
                            cNum2++;
                        }else if( ((*c2) &0xe0) ==0xc0) { //双字节
                            line2[line2Len]=*c2;
                            c2++;
                            line2[line2Len+1]=*c2;
                            c2++;
                            line2Len+=2;
                            cNum2+=2;
                        }else if(((*c2) &0xf0) ==0xe0){ //三字节
                            line2[line2Len]=*c2;
                            c2++;
                            line2[line2Len+1]=*c2;
                            c2++;
                            line2[line2Len+2]=*c2;
                            c2++;
                            line2Len+=3;
                            cNum2+=2;
                        }
                    }

                    SPDLOG_TRACE("------ alarm line1:{0}  line2:{1}", line1, line2);
                    dgAlarmDG->AddItem(line1,line2);
                }
            }
            return "dummy";
        });
    winAlarmDG->AddWidget(dgAlarmDG);

    dgEnvTemp = new DataGrid(this->winEnvTempDG, 0, 0, 128, 16, true,1,
        [&](int mod, int batNum, int field)->std::string{
        SPDLOG_TRACE("------ in env temp getter");
            //mod batNum field do not use in alarm
            dgEnvTemp->SetMaxXY(1, -1);
            dgEnvTemp->ClearItems();
            auto data = G3000Manager::GetInstance().GetEnvData();
            float fT1 = std::get<0>(data);
            float fT2 = std::get<1>(data);

            if (fT1 <= ERROR_DATA_VALUE) {
                dgEnvTemp->AddItem("T1(℃)", unknown.c_str());
            } else {
                dgEnvTemp->AddItem("T1(℃)",UtilString::FloatToString(fT1,1).c_str());
            }

            if (fT2 <= ERROR_DATA_VALUE) {
                dgEnvTemp->AddItem("T2(℃)",unknown.c_str());
            } else {
                dgEnvTemp->AddItem("T2(℃)",UtilString::FloatToString(fT2,1).c_str());
            }
            return SUCCESS;
        });
    winEnvTempDG->AddWidget(dgEnvTemp);

    dgGroupInfo = new DataGrid(this->winGroupInfo, 0, 0, 128, 16, true,1,
        [&](int mod, int x, int y)->std::string{
        SPDLOG_TRACE("------ in group info getter mod:{0} x:{1} y:{2}", mod,x,y);

        if(x < 0 || x>2){
            return FAILED;
        }
            //mod batNum field do not use in alarm
        auto& gMng = GroupManager::GetInstance();
        auto group = gMng.GetGroup(m_iGroupIndex -1);
        if (group != nullptr) {
            auto[batNum, fI, fV, status, remainVolume, remainTime] = group->GetGroupData();
            switch (x)
            {
            case 0:
                dgGroupInfo->ClearItems();
                dgGroupInfo->AddItem(bat_count.c_str(), to_string(batNum).c_str());
                if (status == GROUP_DISCHARGE) {
                    dgGroupInfo->AddItem(state.c_str(), discharge.c_str());
                }else if (status == GROUP_FULLCHARGE) {
                    dgGroupInfo->AddItem(state.c_str(), float_charge.c_str());   //"状态", "浮充"
                }else if (status == GROUP_CHARGE) {
                    dgGroupInfo->AddItem(state.c_str(), equal_charge.c_str());   //"状态", "均充"
                }else{
                    dgGroupInfo->AddItem(state.c_str(), unknown.c_str());   //"状态", "未知"
                }
                break;
            case 1:
                dgGroupInfo->ClearItems();
                if (fV <= ERROR_DATA_VALUE) {
                    dgGroupInfo->AddItem(vv.c_str(),"NA"); //电流A
                }else{
                    dgGroupInfo->AddItem(vv.c_str(), UtilString::FloatToString(fV, 1).c_str());
                }
                if (fI <= ERROR_DATA_VALUE) {
                    dgGroupInfo->AddItem(aa.c_str(),"NA"); //电流A
                } else {
                    dgGroupInfo->AddItem(aa.c_str() , UtilString::FloatToString(fI, 1).c_str());    //电流A
                }
                break;
            case 2:
                dgGroupInfo->ClearItems();
                if (remainVolume > INIT_DATA_VALUE && remainTime > INIT_DATA_VALUE) {
                    if (remainVolume <= 100 && remainVolume >= 0) {
                        int iTemp = 100 - remainVolume;
                        dgGroupInfo->AddItem("SOC(%)", to_string(remainVolume).c_str());  //剩余容量%
                    } else if (remainVolume > 100) {
                        dgGroupInfo->AddItem("SOC(%)", "100");    //剩余容量%
                    } else {
                        dgGroupInfo->AddItem("SOC(%)","-");      //剩余容量%
                    }

                    if (remainTime >= 0) {
                        dgGroupInfo->AddItem(remain_time.c_str(),to_string(remainTime).c_str());  //剩余时间Min
                    } else {
                        dgGroupInfo->AddItem(remain_time.c_str(),"-");    //剩余时间Min
                    }
                } else {
                    dgGroupInfo->AddItem("SOC(%)","-");  //剩余容量%
                    dgGroupInfo->AddItem(remain_time.c_str(),"-");    //剩余时间Min
                }
                break;
            default:
                break;
            }
            return SUCCESS;
        }
        return "dummy";
    });
    dgGroupInfo->SetMaxXY(3,-1);
    winGroupInfo->AddWidget(dgGroupInfo);
    passwdStore_ = ConfigAuth::GetInstance().GetLcdPasswd();
}

void XbmUIV3::getNetWorkInfo() {
    auto data = Network::GetNetWork();
    ipaddress1= Network::IpFormat(std::get<0>(data));
    netmask1= Network::IpFormat(std::get<1>(data));
    gateway1= Network::IpFormat(std::get<2>(data));
}

int XbmUIV3::setNetConfig() {
    //校验IP值是否正确
    if (!Network::CheckIp(ipaddress1)) {
        return 2 ;
    }
    if (!Network::CheckIp(netmask1)) {
        return 2 ;
    }
    if (!Network::CheckIp(gateway1)) {
        return 2 ;
    }
    Network::SetNetwork(ipaddress1, netmask1, gateway1);
    return 0;
}

int XbmUIV3::parseInt(const char* txt){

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
void XbmUIV3::OnItemSelected(Widget *w, int index)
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
        case 0:     //alarm,需输入组号
            this->menuLevel = 1;
            this->lTip->SetText("");
            this->teLV1->ClearText();
            this->wLV1->Show();
            break;
        case 1:     //realtime
            this->menuLevel = 2;
            this->wLV2->Show();
            break;
        case 2:     //config
            this->menuLevel = 3;
            this->lPasswd->SetText(input_passwd.c_str());
            this->tePasswd->ClearText();
            this->wPasswd->Show();
            break;
        case 3:     //ver
        {
            this->menuLevel = 4;
            auto data = G3000Manager::GetInstance().GetVersion();
            string hw = std::get<0>(data);
            string sw = std::get<1>(data);
            lOsVersion->SetText("V1.0.3");      //etc/type_version.txt
            lFwVersion->SetText(sw.c_str());
            this->wVersion->Show();
            break;
        }
        default:
            break;
        }
    }
    else if (w == this->lbIpSet)
    {
        switch (index)
        {
        case 0: //设置IP
            //获取当前地址,设置IP
            this->wMuitiIpSet->Show();
            break;
        case 1: //设置掩码
            this->wMuitiMaskSet->Show();
            break;
        case 2: //设置网关
            this->wMuitiGateSet->Show();
            break;
        case 3:
        {
            int b_status = Network::GetBondStatus();
            lbIpBondSet->SetSelectIndex(b_status);
            this->wIpBondSet->Show();
            break;
        }
        default:
            break;
        }
    }else if (w == this->lbMultiIpSet){
        int b_status = Network::GetBondStatus();
        switch (index)
        {
        case 0:
            {
                string card = b_status == 1? "bond0" : "eth0";
                auto network = Network::GetNetWorkByName(card.c_str());
                string ip  = std::get<0>(network);
                string ip_f = Network::IpFormat(ip);
                if(ip_f.empty()){
                    ip_f = "192.168.005.249";
                }
                this->teIP1->SetIP(ip_f.c_str());
                this->wIP1->Show();
                break;
            }
        case 1: //设置掩码
            {
                string ip = "";
                if(0 == b_status){
                    auto network = Network::GetNetWorkByName("eth1");
                    string tmp  = std::get<0>(network);
                    ip = Network::IpFormat(tmp);
                }
                if(ip.empty()){
                    ip = "192.168.088.249";
                }
                this->teIP2->SetIP(ip.c_str());
                this->wIP2->Show();
                break;
            }
        default:
            break;
        }
    }else if (w == this->lbMultiMaskSet){
        int b_status = Network::GetBondStatus();
        SPDLOG_TRACE("------------------ select mask set index:{0}", index);

        switch (index)
        {
        case 0:
            {
                string card = b_status == 1? "bond0" : "eth0";
                auto network = Network::GetNetWorkByName(card.c_str());
                string mask_o  = std::get<1>(network);
                string mask = Network::IpFormat(mask_o);
                if(mask.empty()){
                    mask = "255.255.255.000";
                }
                this->teMask1->SetIP(mask.c_str());
                this->wMask1->Show();
                break;
            }
        case 1:
            {
                string mask = "";
                if(0 == b_status){
                    auto network = Network::GetNetWorkByName("eth1");
                    string mask_o  = std::get<1>(network);
                    mask = Network::IpFormat(mask_o);
                }
                if(mask.empty()){
                    mask = "255.255.255.000";
                }
                this->teMask2->SetIP(mask.c_str());
                this->wMask2->Show();
                break;
            }
        default:
            break;
        }
    }else if (w == this->lbMultiGateSet){
        int b_status = Network::GetBondStatus();
        switch (index)
        {
        case 0:
            {
                string card = b_status == 1? "bond0" : "eth0";
                auto network = Network::GetNetWorkByName(card.c_str());
                string gw_o  = std::get<2>(network);
                string gw = Network::IpFormat(gw_o);
                if(gw.empty()){
                    gw = "192.168.005.001";
                }
                this->teGate1->SetIP(gw.c_str());
                this->wGate1->Show();
                break;
            }
        case 1:
        {
            string gw = "";
            if(0 == b_status){
                auto network = Network::GetNetWorkByName("eth1");
                string gw_o  = std::get<2>(network);
                gw = Network::IpFormat(gw_o);
            }
            if(gw.empty()){
                gw = "192.168.088.001";
            }
            this->teGate2->SetIP(gw.c_str());
            this->wGate2->Show();
            break;
        }
        default:
            break;
        }
    }else if (w == this->lbIpBondSet)
    {
        int b_status = Network::GetBondStatus();
        //no change, do nothing
        if(index == b_status){
            wNetSetResult->SetParent(wIpBondSet);
            lNetSetResult->SetText( set_ok.c_str());
            wNetSetResult->Show();
            return;
        }
        switch (index)
        {
        case 0://bond close, bond0 -> eth0
        {
            auto network = Network::GetNetWorkByName("bond0");
            string ip = std::get<0>(network);
            string mask  = std::get<1>(network);
            string gw = std::get<2>(network);
            SPDLOG_INFO("lcd bond close ip:{0} mask:{1} gw:{2}", ip, mask, gw);
            Network::SetNetworkV1("eth0", ip, mask, gw, 0);
            lNetSetResult->SetText( set_ok.c_str());
            wNetSetResult->Show();
            break;
        }
        case 1: //设置掩码
        {
            auto network = Network::GetNetWorkByName("eth0");
            string ip = std::get<0>(network);
            string mask  = std::get<1>(network);
            string gw = std::get<2>(network);
            SPDLOG_INFO("lcd bond open ip:{0} mask:{1} gw:{2}", ip, mask, gw);
            Network::SetNetworkV1("bond0", ip, mask, gw, 1);
            lNetSetResult->SetText( set_ok.c_str());
            wNetSetResult->Show();
            break;
        }
        default:
            break;
        }
    }else if (w == this->lbWhiteListet){
        ConfigSystem::GetInstance().DelAllWhiteList();
        wNetSetResult->SetParent(wWhiteListSet);
        lNetSetResult->SetText( wl_reset_ok.c_str());   //白名单重置成功
        wNetSetResult->Show();
    }else if (w == this->lbRestore){
        SPDLOG_TRACE("------ listbox select restore");
        wNetSetResult->SetParent(wRestore);
        lNetSetResult->SetText( restarting.c_str());
        wNetSetResult->Show();
        G3000Manager::GetInstance().RestoreFactory();
    }else if (w == this->lbLV2){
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
            SPDLOG_TRACE("------ before env temp select");
            this->winEnvTempDG->Show();
            break;
        case 1: //电池组信息
            SPDLOG_TRACE("------ before group info overview select");
            this->lBatGrpOverview->SetText("");
            this->teBatGrpOverview->ClearText();
            this->wBatGrpOverview->Show();
            break;
        }
    }else if (w == this->lbProjectSet)
    {
        SPDLOG_TRACE("------ before lbProjectSet select index:{0}", index);
        switch (index)
        {
        case 0:     //网络设置
            this->wNetSet->Show();
            break;
        case 1:     //自动编址
            this->lPortSel->SetText("");
            this->tePortSel->ClearText();
            this->wPortSel->Show();
            break;
        case 2:     //内阻测试
            this->wRTest->Show();
            break;
        case 3:     //恢复出厂
            this->wRestore->Show();
            break;
        // case 4:    //修改密码
        //     this->wNewPasswd->Show();
        //     this->teNewPasswd->ClearText();
        //     break;
        default:
            break;
        }
    }else if (w == this->lbNetSet){
        SPDLOG_TRACE("------ before lbNetSet select index:{0}", index);
        switch (index)
        {
        case 0:     //北向设置
            this->wNorthSet->Show();
            break;
        case 1:     //IP设置
            this->wIpSet->Show();
            break;
        case 2:     //IP白名单
            wNetSetResult->SetParent(this->wWhiteListSet);
            this->wWhiteListSet->Show();
            break;
        default:
            break;
        }
    }else if (w == this->lbNorthSet){
        switch (index)
        {
        case 0:
        {
            auto [cur_port, model] = ConfigNorth::GetInstance().GetModbusTcpInfo();
            this->teNorthModbusTcp->SetDefaultText(fmt::format("{0:0>5}", cur_port));
            teNorthModbusTcp->ClearText();
            lNorthModbusTcp->SetText("");
            this->wNorthModbusTcp->Show();
            break;
        }
        case 1:
        {
            auto [slave_addr, baudrate, data_format, com, byteModel] = ConfigNorth::GetInstance().GetModbusRtuInfo();
            teNorthModbusRTU->SetDefaultText(fmt::format("{0:0>2}", slave_addr));
            this->teNorthModbusRTU->ClearText();
            lNorthModbusRTU->SetText("");
            this->wNorthModbusRTU->Show();
            break;
        }
        case 2:
        {
            auto [slave_addr, baudrate, data_format, com, byteModel] = ConfigNorth::GetInstance().GetModbusRtuSInfo();
            teNorthModbusRTUS->SetDefaultText(fmt::format("{0:0>2}", slave_addr));
            SPDLOG_DEBUG("-- 11 after te set default");
            this->teNorthModbusRTUS->ClearText();
            SPDLOG_DEBUG("-- 12 after te clear");
            lNorthModbusRTUS->SetText("");
            SPDLOG_DEBUG("-- 12 after l clear");
            this->wNorthModbusRTUS->Show();
            break;
        }
        //no need snmp
        // case 3:
        //     this->teNorthSnmp->ClearText();
        //     this->wNorthSnmp->Show();
        //     break;
        default:
            break;
        }
    }else if (w == this->lbRTest){
        SPDLOG_TRACE("------ before lbRTest select index:{0}", index);
        switch (index)
        {
        case 0:
            teRManualTest->ClearText();
            this->wRManualTest->Show();
        break;
        case 1:
            teRAutoTestSuper->ClearText();
            this->wRRAutoTestSuper->Show();
        break;

        default:
            break;
        }
    }else if (w == this->lbRAutoTest){
        int gno = parseInt(teRAutoTestSuper->GetText().c_str());
        SPDLOG_INFO("set R auto test gno:{0}", gno);
        auto group = GroupManager::GetInstance().GetGroup(gno - 1);
        if(nullptr == group){
            SPDLOG_ERROR("set R auto test gno:{0} group is null", gno);
            return;
        }
        auto rinfo = group->GetRCollectParam();
        int cyc = std::get<0>(rinfo);
        int tm_s = std::get<1>(rinfo);
        int tm_h = tm_s / 3600;
        int tm_m = (tm_s % 3600) / 60;
        SPDLOG_TRACE("------ r_auto_test cycle:{0}  tm_s:{1} tm_h:{2} tm_m:{3}", cyc, tm_s, tm_h, tm_m);

        std::string tm_str = fmt::format("{0:0>2}", tm_h)+ ":" + fmt::format("{0:0>2}", tm_m);
        string cyc_str = fmt::format("{0:0>2}", cyc);
        // std::string tm_str = "23:00";
        // string cyc_str = "30";
        switch (index)
        {
        case 0:
            teRAutoTestCycle->SetDefaultText(cyc_str);
            teRAutoTestCycle->ClearText();
            lRAutoTestCycle->ClearText();
            wRAutoTestCycle->Show();
            break;
        case 1:
            teRAutoTestTime->SetDefaultText(tm_str);
            teRAutoTestTime->ClearText();   //set text to default
            lRAutoTestTime->ClearText();   //set text to default
            wRAutoTestTime->Show();
        break;

        default:
            break;
        }
    }
}

void XbmUIV3::OnInputFinished(Widget *w, char *txt)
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
        if (!strcmp(txt, passwdStore_.c_str()))
        {
            switch (this->menuLevel)
            {
            case 3:
                {
                    // this->lPortSel->SetText("");
                    // this->tePortSel->ClearText();
                    // wPortSel->Show();
                    this->wProjectSet->Show();
                }
                break;
            case 4:
            {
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
            this->lPasswd->SetText((passwd_invalid + " :-(").c_str());     //密码无效 :-(
        }
    }else if(w==this->teLV1){   //TextEdit只是控件类型,要生成不同的Edit对象,根据需要.

        int grpNum=parseInt(txt);
        if(grpNum < 0 || grpNum > XBAT_MAX_GROUP_NUM){
            this->lTip->SetText((input_illegal + " :-(").c_str());    //输入非法 :-(
            return;
        }
        //组号为0，查询环境温度告警及端口通讯故障告警
        //查询单个组  注 输入从1开始  取数据从0开始, 应该i用 :?表达式来计算
        if (grpNum == 0) {
            grpNum = XBAT_MAX_GROUP_NUM;
        } else {
            grpNum -= 1;
        }

        auto& aMng = AlarmManager::GetInstance();
        std::list<std::shared_ptr<Xbat::AlarmInfo>> alarmList;
        //组号为0，查询环境温度告警及端口通讯故障告警
        //查询单个组  注 输入从1开始  取数据从0开始
        aMng.GetRealTimeAlarm(grpNum, alarmList);
        if(alarmList.empty()){
            this->lTip->SetText(no_data.c_str());  //无数据
            return;
        }

        SPDLOG_TRACE("------ 01 group num:{0}", grpNum);
        m_iGroupIndex=grpNum;
        this->winAlarmDG->Show();

    }else if(w==this->teBatGrp){
        int grpNum=parseInt(txt);
        if(grpNum > XBAT_MAX_GROUP_NUM || grpNum <= 0){
            lBatGrp->SetText(input_illegal.c_str());   //输入非法
        }else{
            m_iGroupIndex=grpNum;
            lBatNum->SetText("");
            this->teBatNum->ClearText();
            wBatNum->Show();
        }
    }else if(w==this->teBatNum){
        int batNum=parseInt(txt);
        SPDLOG_TRACE("------ enter edit group:{0} batNum:{1}", m_iGroupIndex, batNum);

        if (batNum <= 0 || batNum > XBAT_MAX_BAT_NUM+1) {
            lBatNum->SetText(input_illegal.c_str());   //输入非法
            return;
        }

        auto& gMng = GroupManager::GetInstance();
        //注 m_iGroupIndex 显示输入从 1开始  但获取数据从0开始
        auto group = gMng.GetGroup(m_iGroupIndex - 1);
        if (group == nullptr) {
            lBatNum->SetText(input_illegal.c_str());   //输入非法
            return;
        }
        batNumSet = true;
        this->dgv2Detail->Reset();
        this->winDetail->Show();
    }else if(w==tePortSel){
        int port=parseInt(txt);
        if (port <= 0 || port > XBAT_MAX_XBUS_NUM){
            lPortSel->SetText(input_illegal.c_str());      //输入非法
            return;
        }
        SPDLOG_TRACE("------Autoaddress TextEdit port:{0}", port);
        auto& mng = XbusManager::GetInstance();
        auto xbus = mng.GetXbus(port - 1);
        if (xbus) {
            auto status = xbus->GetXbusStatus();
            if (status == XBUS_FREE) {
                //自动编址之前  删除包含端口的组
                lPortSel->SetText((addressing + "...").c_str());     //编址中...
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
                lPortSel->SetText(address_f.c_str());  //编址失败
            }
        }
    }else if(w==teRManualTest){
        SPDLOG_INFO("------R Test type:{0}", lbRTest->GetSelectIndex());
        if(0 == lbRTest->GetSelectIndex()){
            int iGroup = parseInt(txt);
            auto group = GroupManager::GetInstance().GetGroup(iGroup-1);
            if (nullptr == group){
                lRManualTest->SetText(input_illegal.c_str());    //输入非法
                return;
            }

            string errMsg = "";
            int rc = group->MeasureAllR(1, errMsg);
            if (rc != 0) {
                string s = r_test_f + to_string(rc);  //内阻测试失败
                lRManualTest->SetText(s.c_str());
                return;
            }
            lRManualTest->SetText((r_testing+"...").c_str());    //内阻测试中...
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
                lRManualTest->SetText(r_test_ok.c_str());    //内阻测试成功
            };
            std::thread th(rTestHandler, iGroup - 1);
            th.detach();
        }
        // }else{
        //     wRAutoTest->Show();
        // }
    }else if(w==teRAutoTestSuper){
        SPDLOG_INFO("------R Test type:{0}", lbRTest->GetSelectIndex());
        if(1 == lbRTest->GetSelectIndex()){
            int iGroup = parseInt(txt);
            auto group = GroupManager::GetInstance().GetGroup(iGroup-1);
            if (nullptr == group){
                lRAutoTestSuper->SetText(input_illegal.c_str());    //输入非法
                return;
            }
            wRAutoTest->Show();
        }
    }else if(w==teRAutoTestCycle){
        int cycle = parseInt(txt);
        if(cycle < 7 || cycle > 60){    //web check condition
            lRAutoTestCycle->SetText(input_illegal.c_str());    //内阻测试成功
        }else{
            string gno_str = teRAutoTestSuper->GetText();
            int gno = parseInt(gno_str.c_str());
            SPDLOG_INFO("r auto test cycyl group:{0}", gno_str);
            auto group = GroupManager::GetInstance().GetGroup(gno - 1);
            if(nullptr == group){
                lRAutoTestCycle->SetText(input_illegal.c_str());
                return;
            }
            auto rinfo = group->GetRCollectParam();
            int tm_s = std::get<1>(rinfo);
            group->SetParam(cycle, tm_s);
            lRAutoTestCycle->SetText(set_ok.c_str());
            SPDLOG_INFO("R Test set cycle group:{0}  cycle:{1}", gno, cycle);
        }
    }else if(w==teRAutoTestTime){
        string set_val = string(txt);
        int pos = set_val.find(":");
        string h_str = set_val.substr(0,pos);
        string m_str = set_val.substr(pos+1);
        int h_int = std::atoi(h_str.c_str());
        int m_int = std::atoi(m_str.c_str());

        if( h_int > 23 || m_int > 59){
            lRAutoTestTime->SetText(input_illegal.c_str());    //内阻测试成功
        }else{
            int tm = h_int * 3600 + m_int * 60;
            string gno_str = teRAutoTestSuper->GetText();
            int gno = parseInt(gno_str.c_str());
            SPDLOG_INFO("r auto test time group:{0}", gno_str);
            auto group = GroupManager::GetInstance().GetGroup(gno - 1);
            if(nullptr == group){
                lRAutoTestTime->SetText(input_illegal.c_str());
                return;
            }
            auto rinfo = group->GetRCollectParam();
            int cyc_s = std::get<0>(rinfo);
            group->SetParam(cyc_s, tm);
            lRAutoTestTime->SetText(set_ok.c_str());    //内阻测试成功
            SPDLOG_INFO("R Test set time group:{0}  plantime:{1}", gno, tm);
        }
    }else if(w==teIP1){
        string set_val = string(txt);
        wNetSetResult->SetParent(wIP1);
        if(false == Network::CheckIp(set_val)){
            lNetSetResult->SetText( input_illegal.c_str());
            wNetSetResult->Show();
        }else{
            int b_status = Network::GetBondStatus();
            string card = b_status == 1? "bond0" : "eth0";
            auto network = Network::GetNetWorkByName(card.c_str());
            string mask  = std::get<1>(network);
            string gw = std::get<2>(network);
            SPDLOG_INFO("lcd ip_set card:{0} ip:{1}  mask:{2} gw:{3}", card, set_val, mask, gw);
            Network::SetNetworkV1(card, set_val, mask, gw, b_status);
            lNetSetResult->SetText( set_ok.c_str());
            wNetSetResult->Show();
        }
    }else if(w==teIP2){
        string set_val = string(txt);
        wNetSetResult->SetParent(wIP2);
        int b_status = Network::GetBondStatus();
        if(false == Network::CheckIp(set_val) || 1 == b_status){
            lNetSetResult->SetText( input_illegal.c_str());
            wNetSetResult->Show();
        }else{
            string card = "eth1";
            auto network = Network::GetNetWorkByName(card.c_str());
            string mask  = std::get<1>(network);
            string gw = std::get<2>(network);
            SPDLOG_INFO("lcd ip_set card:{0} ip:{1}  mask:{2} gw:{3}", card, set_val, mask, gw);
            Network::SetNetworkV1(card, set_val, mask, gw, b_status);
            lNetSetResult->SetText( set_ok.c_str());
            wNetSetResult->Show();
        }
    }else if(w==teMask1){
        string set_val = string(txt);
        wNetSetResult->SetParent(wMask1);
        if(false == Network::CheckIp(set_val)){
            lNetSetResult->SetText( input_illegal.c_str());
            wNetSetResult->Show();
        }else{
            int b_status = Network::GetBondStatus();
            string card = b_status == 1? "bond0" : "eth0";
            auto network = Network::GetNetWorkByName(card.c_str());
            string ip  = std::get<0>(network);
            string gw = std::get<2>(network);
            SPDLOG_INFO("lcd mask_set card:{0} ip:{1}  mask:{2} gw:{3}", card,ip, set_val, gw);
            Network::SetNetworkV1(card, ip, set_val, gw, b_status);
            lNetSetResult->SetText( set_ok.c_str());
            wNetSetResult->Show();
        }
    }else if(w==teMask2){
        string set_val = string(txt);
        wNetSetResult->SetParent(wMask2);
        int b_status = Network::GetBondStatus();
        if(false == Network::CheckIp(set_val) || 1 == b_status){
            lNetSetResult->SetText( input_illegal.c_str());
            wNetSetResult->Show();
        }else{
            string card = "eth1";
            auto network = Network::GetNetWorkByName(card.c_str());
            string ip  = std::get<0>(network);
            string gw = std::get<2>(network);
            SPDLOG_INFO("lcd mask_set card:{0} ip:{1}  mask:{2} gw:{3}", card,ip, set_val, gw);
            Network::SetNetworkV1(card, ip,set_val, gw, b_status);
            lNetSetResult->SetText( set_ok.c_str());
            wNetSetResult->Show();
        }
    }else if(w==teGate1){
        string set_val = string(txt);
        wNetSetResult->SetParent(wGate1);
        if(false == Network::CheckIp(set_val)){
            lNetSetResult->SetText( input_illegal.c_str());
            wNetSetResult->Show();
        }else{
            int b_status = Network::GetBondStatus();
            string card = b_status == 1? "bond0" : "eth0";
            auto network = Network::GetNetWorkByName(card.c_str());
            string ip  = std::get<0>(network);
            string mask = std::get<1>(network);
            SPDLOG_INFO("lcd gateway_set card:{0} ip:{1}  mask:{2} gw:{3}", card, ip, mask, set_val);
            Network::SetNetworkV1(card, ip, mask, set_val, b_status);
            lNetSetResult->SetText( set_ok.c_str());
            wNetSetResult->Show();
        }
    }else if(w==teGate2){
        string set_val = string(txt);
        wNetSetResult->SetParent(wGate2);
        int b_status = Network::GetBondStatus();
        if(false == Network::CheckIp(set_val) || 1 == b_status){
            lNetSetResult->SetText( input_illegal.c_str());
            wNetSetResult->Show();
        }else{
            string card = "eth1";
            auto network = Network::GetNetWorkByName(card.c_str());
            string ip  = std::get<0>(network);
            string mask = std::get<1>(network);
            SPDLOG_INFO("lcd gateway_set card:{0} ip:{1}  mask:{2} gw:{3}", card, ip, mask, set_val);
            Network::SetNetworkV1(card, ip,mask, set_val, b_status);
            lNetSetResult->SetText( set_ok.c_str());
            wNetSetResult->Show();
        }
    }else if(w==teMask){
        netmask1=string(txt);
        if(0 == setNetConfig()){ //NOSONAR
            lNetSetResult->SetText(set_ok.c_str());     //设置成功
        }else{
            lNetSetResult->SetText(set_f.c_str());     //设置失败
        }
        wNetSetResult->Show();
    }else if(w==teGateway){
        gateway1=string(txt);
        if(0 == setNetConfig()){     //NOSONAR
            lNetSetResult->SetText(set_ok.c_str());     //设置成功
        }else{
            lNetSetResult->SetText(set_ok.c_str());     //设置失败
        }
        wNetSetResult->Show();
    } else if(w==teWhiteList) {
        ConfigSystem::GetInstance().DelAllWhiteList();
        lNetSetResult->SetText( wl_reset_ok.c_str());   //白名单重置成功
        wNetSetResult->Show();
    }else if(w==this->teBatGrpOverview){   //TextEdit只是控件类型,要生成不同的Edit对象,根据需要.

        int grpNum=parseInt(txt);
        if(0 >= grpNum|| grpNum >= XBAT_MAX_GROUP_NUM){
            this->lBatGrpOverview->SetText((input_illegal + " :-(").c_str());    //输入非法 :-(
            return;
        }
        m_iGroupIndex=grpNum;
        this->winGroupInfo->Show();
    }else if(w==teNewPasswd) {
        passwdStore_ = std::string(txt);
        ConfigAuth::GetInstance().SetLcdPasswd(passwdStore_);
        lChangePasswdResult->SetText("密码修改成功");
        wChangePasswdResult->Show();
    }else if(w == teNorthModbusTcp){
        int port = 502;
        if(nullptr != txt){
            port = std::atoi(txt);
        }

        auto& nConfig = ConfigNorth::GetInstance();
        auto [cur_port, model] = nConfig.GetModbusTcpInfo();
        SPDLOG_INFO("lcd north set modbus-tcp port:{0}  old_port:{1}", port, cur_port);
        // if(cur_port != port)
        {
            nConfig.SetCurProtocol(N_Modbus_TCP);
            nConfig.SetModbusTcpInfo(port);
            nConfig.FileChange();
            nConfig.Save();
            XNorth::NorthManager::GetInstance().StartNorth(N_Modbus_TCP);
        }
        lNorthModbusTcp->SetText("设置成功");
        wNorthModbusTcp->Show();
    }else if(w == teNorthModbusRTU){
        int addr = 1;
        if(nullptr != txt){
            addr = std::atoi(txt);
        }

        auto& nConfig = ConfigNorth::GetInstance();
        SPDLOG_INFO("lcd north set modbus-rtu add:{0}  baud:9600", addr);
        // if(cur_port != port)
        {
            nConfig.SetCurProtocol(N_Modbus_RTU);
            nConfig.SetModbusRtuInfo(addr, 9600);
            nConfig.FileChange();
            nConfig.Save();
            XNorth::NorthManager::GetInstance().StartNorth(N_Modbus_RTU);
        }
        lNorthModbusRTU->SetText("设置成功");
        wNorthModbusRTU->Show();
    }else if(w == teNorthModbusRTUS){
        int addr = 1;
        if(nullptr != txt){
            addr = std::atoi(txt);
            SPDLOG_INFO("lcd north set modbus-rtu-s add edit null ,use default addr:1");
        }

        auto& nConfig = ConfigNorth::GetInstance();
        SPDLOG_INFO("lcd north set modbus-rtu-s add:{0}  baud:9600", addr);
        // if(cur_port != port)
        {
            nConfig.SetCurProtocol(N_Modbus_RTU_S);
            nConfig.SetModbusRtuSInfo(addr, 9600);
            nConfig.FileChange();
            nConfig.Save();
            XNorth::NorthManager::GetInstance().StartNorth(N_Modbus_RTU_S);
        }
        lNorthModbusRTUS->SetText("设置成功");
        wNorthModbusRTUS->Show();
    }
}

void XbmUIV3::Run()
{
    WindowManager *wm = WindowManager::GetInstance();
    wm->Run();
    this->runLoopThread = std::thread(&XbmUIV3::runLoop, this);
}

void XbmUIV3::runLoop()
{
    this->menuLevel = -1;
    this->wSystem->Show();
    auto &language = ConfigLanguage::GetInstance();
    while (true)
    {
        RloadLanguage();
        auto[c1,c2] = Capacity::DcManager::GetInstance().GetDcCount();
        //当前为概览页面，3秒刷新一次
        if (this->menuLevel < 0) {
            string str1 = dev_state+":" ;   //运行
            int size = AlarmManager::GetInstance().GetAlarmSize();
            if (size) {
                str1 += alarm_str ; //告警
            } else {
                str1 += normal; //正常
            }
            string str2 = alarm_info+ ":" + to_string(size);    //告警信息:
            if( true){
            // if(c1 >0 || c2 > 0){
                str2 = str1;
                str1 = work_mod + ":";
//                GetGroupChargeStatus()
                auto group = GroupManager::GetInstance().GetGroup(0);
                if(nullptr != group)
                {
                auto cap_check_s = group->GetGroupChargeStatus();
                switch(cap_check_s){
                    case 0:
                        str1 += monitor;
                        str2 = dev_state + ":" + st_full_charge;
                        break;
                    case 1:
                        str1 += monitor;
                        str2 = dev_state + ":" + st_charge;
                        break;
                    case 2:
                        str1 += monitor;
                        str2 = dev_state + ":" + st_discharge;
                        break;
                    case 3:
                        str1 += monitor;
                        str2 = dev_state + ":" + st_bat_offline;
                        break;
                    case 4:
                        str1 += monitor;
                        str2 = dev_state + ":" + st_r_test;
                        break;
                    case 5:
                        str1 += cap_check;
                        str2 = dev_state + ":" + st_cap_check;
                        break;
                    case 6:
                        str1 += cap_check;
                        str2 = dev_state + ":" + st_cap_discharge;
                        break;
                    case 7:
                        str1 += cap_check;
                        str2 = dev_state + ":" + st_cap_wait;
                        break;
                    case 8:
                        str1 += cap_check;
                        str2 = dev_state + ":" + st_cap_charge;
                        break;
                    default:
                    break;
                }
                }else{
                    str1 += monitor;
                }
            }
            this->lbSystem->SetItem(0, (char*)str1.c_str());
            this->lbSystem->SetItem(1, (char*)str2.c_str());
            this->wSystem->Show();
            std::this_thread::sleep_for(3000ms);
            //std::this_thread::sleep_for(120000ms);
// {GROUP_FULLCHARGE, GROUP_CHARGE, GROUP_DISCHARGE, GROUP_OFFLINE, GROUP_R_TEST, CAP_CHECK, CAP_DISCHARGE, CAP_WAIT_CHARGE, CAP_CHARGE};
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
//dataGrid version1
    // winBatDG = new DataGrid(this->wLV2_1, 0, 0, 128, 32, true,
    //     [&](int mod, int batNum, int field)->std::string{
    //         std::string ret = "FAILED";
    //         std::string batNumStr = this->teBatNum->GetText();
    //         auto group = GroupManager::GetInstance().GetGroup(m_iGroupIndex);
    //         if (nullptr == group ){
    //             return "GROUP NOT FOUND";
    //         }

    //         auto bat = group->GetBattery(batNum);
    //         if(nullptr == bat){
    //             return "BAT NOT FOUND";
    //         }
    //         auto bmd = bat->GetMeasureData();
    //         float v = std::get<0>(bmd);
    //         float t = std::get<1>(bmd);
    //         float r = std::get<2>(bmd);
    //             // 0:v 1:t 2:r
    //             switch (field)
    //             {
    //             case 0:
    //                 // tScroll->AddItem(vv.c_str(), UtilString::FloatToString(v, 3).c_str());     //电压V
    //                 break;
    //             case 1:
    //                 // tScroll->AddItem((temp+"℃").c_str() ,UtilString::FloatToString(t, 1).c_str());  //温度℃
    //                 break;
    //             case 2:
    //                 // tScroll->AddItem((r_str+"mΩ").c_str(),UtilString::FloatToString(r, 2).c_str());     //内阻mΩ
    //                 break;
    //             default:
    //                 break;
    //             }
    //     });
    // winDG->AddWidget(winBatDG);