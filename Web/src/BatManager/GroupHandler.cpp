#include <BatManager/GroupHandler.h>
#include <GroupManager.h>
#include <cinatra/nlohmann_json.hpp>

using namespace nlohmann;
using namespace Xbat;

//获取全部组的概要信息
void handleGroupList(request& req, response& res) {
    //调用GroupManager获取对应组，然后调用接口获取
    GroupManager& xbatMgr = GroupManager::GetInstance();
    for (int i = 0; i < XBAT_MAX_GROUP_NUM; i++) {
        auto group = xbatMgr.GetGroup(i);
        if (group) {
            //GetInfo
        }
    }
}

//组的添加或修改
void handleAddGroup(request& req, response& res) {
//调用GroupManager 添加组
//addGroup
}

//删除组
void handleDelGroup(request& req, response& res) {
//调用GroupManager
//delGroup
//delGroupByPort
}

//参数导入
void handleImportParam(request& req, response& res) {
//
}

//参数导出
void handleExportParam(request& req, response& res) {

}

//添加或修改组时，获取组的详细信息
void handleGroupInfo(request& req, response& res) {
//调用GroupManager 获取对应组，然后调用接口获取
//updateGroup

}

//根据端口号和组号，获取当前组可以选择的电流模块
void handleICountByPort(request& req, response& res) {
//调用GroupManager
 //   getISensor
}

//根据端口号和组号，获取当前组可以选择的电压模块
void handleVCountByPort(request& req, response& res) {
//调用GroupManager
    //   getVSensor

}

//根据端口号查询内阻模块编号列表，返回哪些模块被占用，哪些没有
void handleRIdListByPort(request& req, response& res) {
//调用GroupManager获取到XBUS对象，然后调接口获取
//getRSensorList
}

//获取端口下有哪些组ID
void handleGroupIdByPort(request& req, response& res) {
//调用XbatManager获取到组对象，判断是否包含当前端口
//getGroupByPort
}


void InitGroupManager(std::shared_ptr<cinatra::http_server> server) {
    server->set_http_handler<GET>("/api/v3/bat/group/list", handleGroupList);//电池组 - 获取列表
    server->set_http_handler<POST>("/api/v3/bat/group/add", handleAddGroup);//电池组 - 新增/更改
    server->set_http_handler<DEL>("/api/v3/bat/group/delete", handleDelGroup);//电池组 - 删除
    server->set_http_handler<POST>("/api/v3/bat/group/param_import", handleImportParam);//电池组 - 导入放电参数
    server->set_http_handler<GET>("/api/v3/bat/group/param_export", handleExportParam);//电池组 - 导出放电参数
    server->set_http_handler<GET>("/api/v3/bat/group/one", handleGroupInfo);//获取单个电池组信息
    server->set_http_handler<GET>("/api/v3/bat/port/i_count", handleICountByPort);//根据端口获取电流编号
    server->set_http_handler<GET>("/api/v3/bat/port/v_count", handleVCountByPort);//根据端口获取组电压编号
    server->set_http_handler<GET>("/api/v3/bat/group/r_num_list", handleRIdListByPort);//查询内阻模块编号列表
    server->set_http_handler<GET>("/api/v3/bat/group/number_list", handleGroupIdByPort);//获取端口号下当前组号列表
}
