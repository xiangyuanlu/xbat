#ifndef XBAT_HANDLER_H
#define XBAT_HANDLER_H
#include <handy/handy.h>

#include "../component/component.h"
#include "../../common/log/log.h"
#include "../../common/json/CJsonObject.h"
#include "../../common/typedef.h"
#include "../../common/time_util.h"
#include "../../common/http/multipart_parser.h"
#include "../../common/http/http_define.h"
#include "../../xbat_define.h"
#include "../../bats/bat_manager.h"
#include "../../bats/FirmwareManager.h"
#include "../../bats/xbus/xbus_port.h"
using namespace handy;

#define ALL_GROUP 16

//鉴权
void loginHandler(const HttpConnPtr &con);//登录
void logoutHandler(const HttpConnPtr &con);//注销
void changePasswordHandler(const HttpConnPtr &con);//修改密码
void checkClientIpHandler(const HttpConnPtr &con);//校验ip白名单

//系统
void getNetworkInfoHandler(const HttpConnPtr &con);//网络配置 - 获取
void setNetworkInfoHandler(const HttpConnPtr &con);//网络配置 - 以太网配置
void getWhitelistHandler(const HttpConnPtr &con);//IP白名单获取
void setWhitelistHandler(const HttpConnPtr &con);//IP白名单添加/修改
void delWhitelistHandler(const HttpConnPtr &con);//IP白名单删除

//南北向配置
void getXbusInfoHandler(const HttpConnPtr &con);//南向通讯参数获取
void setXbusInfoHandler(const HttpConnPtr &con);//南向通讯参数配置
void getNorthInterHandler(const HttpConnPtr &con);//北向通讯参数获取
void setNorthInterHandler(const HttpConnPtr &con);//北向通讯参数配置

//系统管理
void sysRebootHandler(const HttpConnPtr &con);//设备操作 - 重启
void sysRestoreHandler(const HttpConnPtr &con);//恢复出厂设置
void sysFileUploadHandler(const HttpConnPtr &con);//系统文件上传
void sysUpgradeHandler(const HttpConnPtr &con);//系统升级
void sysCancelUpgrHandler(const HttpConnPtr &con);//取消系统升级


void setSysTimeHandler(const HttpConnPtr &con);//设置时间
void getSysTimeHandler(const HttpConnPtr &con);//获取时间
void systemTimeSyncHandler(const HttpConnPtr &con);//时间同步设置
void getSysInfoHandler(const HttpConnPtr &con);//获取系统信息

//告警
void getThresholdHandler(const HttpConnPtr &con);//告警阈值 - 获取
void setThresholdHandler(const HttpConnPtr &con);//告警阈值 - 更改
void setEnvThresholdHandler(const HttpConnPtr &con);//设置环境阈值
void importAlarmFileHandler(const HttpConnPtr &con);//告警设置文件导入 csv
void exportAlarmFileHandler(const HttpConnPtr &con);//告警设置文件导出 csv


//采集模块校准
void caliHandler(const HttpConnPtr &con);//校准
void caliStopHandler(const HttpConnPtr &con);//停止校准

//实时数据
void getEnvStatusHandler(const HttpConnPtr &con);//环境数据
void getBatGroupSumryHandler(const HttpConnPtr &con);//电池组-概要信息
void getBatGroupDetailHandler(const HttpConnPtr &con);//电池组-详细信息
void getBatGroupNumberHandler(const HttpConnPtr &con);//获取电池组号--下拉选项
void getBatTestStatusHandler(const HttpConnPtr &con);//获取自动编址和内阻测试状态列表

//历史数据
void getAllBatListHandler(const HttpConnPtr &con);//获取所有电池组和电池节列表
void getHistoryDataHandler(const HttpConnPtr &con);//获取历史数据
void exportHistoryDataHandler(const HttpConnPtr &con);//导出历史数据

//实时告警
void getLatestAlarmListHandler(const HttpConnPtr &con);//获取实时告警列表
void getHistoryAlarmListHandler(const HttpConnPtr &con);//获取历史告警列表
void exportHistoryAlarmDataHandler(const HttpConnPtr &con);//导出历史告警数据

//采集模块分组
void getBatPortListHandler(const HttpConnPtr &con);//获取端口列表
void autoBatAddrHandler(const HttpConnPtr &con);//端口 - 自动编址
void getBatModGroupListHandler(const HttpConnPtr &con);//电池组 - 获取列表
void addBatGroupHandler(const HttpConnPtr &con);//电池组 - 新增/更改
void importParamHandler(const HttpConnPtr &con);//电池组 - 导入参数
void exportParamHandler(const HttpConnPtr &con);//电池组 - 导出参数
void getBatGroupIndexListHandler(const HttpConnPtr &con);//获取端口号下当前组号列表
void delBatGroupHandler(const HttpConnPtr &con);//电池组 - 删除
void getBatGroupOneHandler(const HttpConnPtr &con);//获取单个电池组信息
void getICountByPortHandler(const HttpConnPtr &con);//根据端口获取电流编号
void getVCountByPortHandler(const HttpConnPtr &con);
void getBatRIndexListHandler(const HttpConnPtr &con);//查询内阻模块编号列表

//采集参数配置
void getBatCollectRListHandler(const HttpConnPtr &con);//内阻参数 - 获取列表
void batCollectRTestHandler(const HttpConnPtr &con);//内阻 - 手动测试
void batCollectRUpdateHandler(const HttpConnPtr &con);//内阻参数 - 更改
void batParamHighUpdateHandler(const HttpConnPtr &con);//高级参数 - 更改
void getBatParamHighListHandler(const HttpConnPtr &con);//高级参数 - 获取列表


//采集模块测试
void getRelayHandler(const HttpConnPtr &con);//继电器常开触点状态获取 GET/api/v3/bat/test/relay
void setRelayHandler(const HttpConnPtr &con);//继电器常开触点状态设置 POST/api/v3/bat/test/relay
void getModIndexByPGHandler(const HttpConnPtr &con);//根据端口、组号、模块类型获取模块地址列表 GET/api/v3/xbat/test/mod_index
void modTestHandler(const HttpConnPtr &con);//采集模块测试 POST/api/v3/xbat/test/
void clearPortAlarmHandler(const HttpConnPtr &con);//清除传感器告警状态 POST/api/v3/xbat/test/clear_alarm
void setModIndexHandler(const HttpConnPtr &con);//设置模块编址及波特率 POST/api/v3/bat/test/setModIndex

//内阻模块升级
void firmwareFileHandler(const HttpConnPtr &con);//接收升级文件
void upgradeModeHandler(const HttpConnPtr &con);//升级模块
void upgradeResultHandler(const HttpConnPtr &con);//获取升级进度、结果
void modeListHandler(const HttpConnPtr &con);//获取端口下模块模块列表
void modeVersionHandler(const HttpConnPtr &con);//获取端口下模块版本号

void setLogLevelHandler(const HttpConnPtr &con);//设置日志等级
void getLogLevelHandler(const HttpConnPtr &con);//获取日志等级

void setResponse(const HttpConnPtr &con, HTTPStatus status, const string &errString);
bool whitelistCheck(string host);


#endif
