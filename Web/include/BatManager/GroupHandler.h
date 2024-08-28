//采集模块分组
#pragma once

#include <cinatra.hpp>

using namespace cinatra;

void handleExportThreshold(request& req, response& res, const std::string&lg= "zh-CN");
void HandleExportHistory(request& req, response& res, const std::string&lg = "zh-CN");
void handleExportParam(request& req, response& res);//组放电参数文件导出
void handleCaliFile(request& req, response& res, const std::string&lg = "zh-CN");
void InitGroupManager(std::shared_ptr<cinatra::http_server> server);
void InitGroupManagerSsl(std::shared_ptr<cinatra::http_ssl_server> server);
void HandleExportCapCheckRecord(request& req, response& res, const std::string&lg = "zh-CN");

