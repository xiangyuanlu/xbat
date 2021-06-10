#include <BatManager/XbusHandler.h>
#include <XbatManager.h>
#include <cinatra/nlohmann_json.hpp>

using namespace nlohmann;

//获取端口列表，包含模块数量、编址状态
void handlePortList(request& req, response& res) {
    json jsData;
    auto& mng = XbatManager::GetInstance();
    for (int i = 0; i < XBAT_MAX_XBUS_NUM; i++) {
        auto xbus = mng.getXbus(i);
        if (xbus) {
            auto js = xbus->getInfo();
            jsData.push_back(js);
        }
    }

    json rJson;
    rJson["data"] = jsData;
    rJson["error_code"] = "00";
    rJson["error_msg"] = "Successed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

//自动编址
void handleAutoAddr(request& req, response& res) {
    //调用GroupManager获取到对应的XBUS，然后调用XBUS的自动编址接口
    //编址中，无法再进行编址  内阻测试中，无法进行编址  波特率设置中，无法进行编址 端口忙，无法进行编址

    //原：编址前删除组  现在：不删除

    //直接编址并先返回已经启动自动编址
}

//获取全部组的概要信息
void handleGroupList(request& req, response& res) {
    //调用GroupManager获取对应组，然后调用接口获取
}

//组的添加或修改
void handleAddGroup(request& req, response& res) {
//调用GroupManager 添加组

}

//删除组
void handleDelGroup(request& req, response& res) {
//调用GroupManager
}

//参数导入
void handleImportParam(request& req, response& res) {

}

//参数导出
void handleExportParam(request& req, response& res) {

}

//添加或修改组时，获取组的详细信息
void handleGroupInfo(request& req, response& res) {
//调用GroupManager 获取对应组，然后调用接口获取
}

//根据端口号和组号，获取当前组可以选择的电流模块
void handleICountByPort(request& req, response& res) {
//调用GroupManager
}

//根据端口号和组号，获取当前组可以选择的电压模块
void handleVCountByPort(request& req, response& res) {
//调用GroupManager
}

//根据端口号查询内阻模块编号列表，返回哪些模块被占用，哪些没有
void handleRIdListByGroup(request& req, response& res) {
//调用GroupManager获取到XBUS对象，然后调接口获取
}

//获取端口下有哪些组ID
void handleGroupIdList(request& req, response& res) {
//调用GroupManager获取到组对象，判断是否包含当前端口
}


void initXbusHandler(std::shared_ptr<cinatra::http_server> server) {
    server->set_http_handler<GET>("/api/v3/bat/port/list", handlePortList);//获取端口列表
    server->set_http_handler<POST>("/api/v3/bat/port/autoaddress", handleAutoAddr);//端口 - 自动编址
    server->set_http_handler<GET>("/api/v3/bat/group/list", handleGroupList);//电池组 - 获取列表
    server->set_http_handler<POST>("/api/v3/bat/group/add", handleAddGroup);//电池组 - 新增/更改
    server->set_http_handler<DEL>("/api/v3/bat/group/delete", handleDelGroup);//电池组 - 删除
    server->set_http_handler<POST>("/api/v3/bat/group/param_import", handleImportParam);//电池组 - 导入放电参数
    server->set_http_handler<GET>("/api/v3/bat/group/param_export", handleExportParam);//电池组 - 导出放电参数
    server->set_http_handler<GET>("/api/v3/bat/group/one", handleGroupInfo);//获取单个电池组信息
    server->set_http_handler<GET>("/api/v3/bat/port/i_count", handleICountByPort);//根据端口获取电流编号
    server->set_http_handler<GET>("/api/v3/bat/port/v_count", handleVCountByPort);//根据端口获取组电压编号
    server->set_http_handler<GET>("/api/v3/bat/group/r_num_list", handleRIdListByGroup);//查询内阻模块编号列表
    server->set_http_handler<GET>("/api/v3/bat/group/number_list", handleGroupIdList);//获取端口号下当前组号列表
}
