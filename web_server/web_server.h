#ifndef XBAT_SERVER_H
#define  XBAT_SERVER_H

#include <iostream>
#include <handy/handy.h>
#include "../xbat_define.h"

using namespace std;
using namespace handy;

class XBatServer {
public:
    XBatServer(MultiBase *base);
    XBatServer(const XBatServer &) = delete;
    XBatServer &operator=(const XBatServer &) = delete;
    ~XBatServer();
    int ServerBind(CJsonObject &configObj);
private:
    void serverFile(const string &prefix, const string &root);
    void redirect(const string &src, const string &dst);
    void streamRedirect(const string &src, const string &dst);
    void onDefault();

private:
    HttpServer server;

    int m_nThreadCnt;
    // 文件路由
    map<string, string> m_mapRouter;
    // 重定向
    map<string, string> m_mapRedirect;
    // 流重定向
    map<string, string> m_mapStreamRedirect;
};

#endif
