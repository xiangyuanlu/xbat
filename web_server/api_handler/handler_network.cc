#include <algorithm>
#include <iostream>
#include <thread>
#include <stdlib.h>

#include "handler.h"
#include "../component/auth_manager.h"
#include "../component/net_manage.h"

bool whitelistCheck(string host) {
    auto auth = AuthManager::Instance();
    return auth->isIpInner(host);
}

template<typename T>
bool parseParamInfo(CJsonObject &reqCont, const HttpConnPtr &con, const string &key, T &output) {
    if (!reqCont.Get(key, output)) {
        Errorf("%s param error", key.c_str());
        setResponse(con, HTTP_BAD_REQUEST, key + " null");
        CJsonObject respObj;
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return false;
    }
    return true;
}

//登录
void loginHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    string content = con.getRequest().getBody().toString();
    string host = SplitString(con->str(), ":")[0];
    if (!whitelistCheck(host)) {
        respObj.SetFail(ERROR_AUTH_FAILED);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    CJsonObject reqCont(content);
    string account;
    if (!parseParamInfo<string>(reqCont, con, Label::ACCOUNT, account)) {
        return;
    }

    string password;
    if (!parseParamInfo<string>(reqCont, con, Label::PASSWORD, password)) {
        return;
    }

    auto auth = AuthManager::Instance();
    string session = "";
    auto err = auth->Login(host, account, password, session);
    if (err != ERROR_NONE) {
        respObj.SetFail(err);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }
    respObj.AddEmptySubObject(Label::DATA);
    respObj[Label::DATA].Set(Label::ID, 1);
    respObj[Label::DATA].Set(Label::NAME, "系统管理员");
    respObj[Label::DATA].Set(Label::ACCOUNT, account);
    respObj[Label::DATA].Set(Label::SESSION, session);

    respObj.SetSucceed();
    con.getResponse().body = Slice(respObj.ToString());
}

//注销
void logoutHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    string session;

    auto auth = AuthManager::Instance();
    auto err = auth->Logout(session);
    if (err != ERROR_NONE) {
        respObj.SetFail(err);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    respObj.SetSucceed();
    con.getResponse().body = Slice(respObj.ToString());
}

//修改密码
void changePasswordHandler(const HttpConnPtr &con) {
    HttpRequest &req = con.getRequest();
    CJsonObject reqCont(req.getBody().toString());
    CJsonObject respObj;

    string oldPassword;
    string newPassword;
    if (!parseParamInfo<string>(reqCont, con, Label::OLD_PASSW, oldPassword)) {
        return;
    }
    if (!parseParamInfo<string>(reqCont, con, Label::NEW_PASSW, newPassword)) {
        return;
    }

    auto auth = AuthManager::Instance();
    auto err = auth->ChangePassword(req.headers["cookie"], oldPassword, newPassword);
    if (err != ERROR_NONE) {
        respObj.SetFail(err);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }
    respObj.SetSucceed();
    con.getResponse().body = Slice(respObj.ToString());
}

//校验ip白名单
void checkClientIpHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    string host = SplitString(con->str(), ":")[0];

    if (whitelistCheck(host)) {
        respObj.SetSucceed();
        con.getResponse().body = Slice(respObj.ToString());
    }

    respObj.SetFail();
    con.getResponse().body = Slice(respObj.ToString());
    return;
}

//获取网络信息
void getNetworkInfoHandler(const HttpConnPtr &con) {
    CJsonObject respObj, dataObj;
    NetManager netManager;
    netManager.searchNetConfig();
    S_NetConfig netConfig = netManager.getNetConfigs();

    if (netConfig.m_sInterfaceId.size() == 0) {
        respObj.SetFail();
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    dataObj.Set(Label::NAME, netConfig.m_sInterfaceId);
    dataObj.Set(Label::NET_MAC, netConfig.m_sHwaddr);
    dataObj.Set(Label::NET_IP, netConfig.m_sIp);
    dataObj.Set(Label::NET_MASK, netConfig.m_sNetmask);
    dataObj.Set(Label::NET_GATEWAY, netConfig.m_sGateway);

    respObj.SetSucceedWithData(Label::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());
}

//修改以太网信息
void setNetworkInfoHandler(const HttpConnPtr &con) {
    string content = con.getRequest().getBody().toString();
    CJsonObject respObj;
    CJsonObject reqCont(content);

    //解析请求数据中的每个字段
    S_NetConfig netConfig;
    netConfig.m_sInterfaceId = "eth0";
    if (!parseParamInfo<string>(reqCont, con, Label::NET_IP, netConfig.m_sIp)) {
        return;
    }
    if (!parseParamInfo<string>(reqCont, con, Label::NET_MASK, netConfig.m_sNetmask)) {
        return;
    }
    if (!parseParamInfo<string>(reqCont, con, Label::NET_GATEWAY, netConfig.m_sGateway)) {
        return;
    }

    //将获取到的配置值写进系统
    NetManager netManager;
    netManager.setNetConfig(netConfig);

    respObj.SetSucceed();
    con.getResponse().body = Slice(respObj.ToString());
    return;
}

//获取白名单
void getWhitelistHandler(const HttpConnPtr &con) {
    HttpRequest &req = con.getRequest();
    CJsonObject respObj;

    string number = req.args[Label::NUMBER];
    string size = req.args[Label::SIZE];
    if (number.size() == 0 || size.size() == 0) {
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    //查询每条白名单记录，将记录填入json中
    int iTotal = 0;
    CJsonObject dataObj;
    dataObj.AddEmptySubArray(Label::LIST);
    std::vector <T_WhiteList> vctWhiteList;
    BatManager *pBatMng = BatManager::Inst();
    pBatMng->GetWhiteList(vctWhiteList, atoi(number.c_str()), atoi(size.c_str()), iTotal);
    for (T_WhiteList &whiteList : vctWhiteList) {
        CJsonObject obj;
        obj.Set(Label::WLIST_SIP, whiteList.start_ip);
        obj.Set(Label::WLIST_EIP, whiteList.end_ip);
        dataObj[Label::LIST].Add(obj);
    }

    dataObj.Add(Label::TOTAL, iTotal);
    respObj.SetSucceedWithData(Label::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());
    return;
}

//修改白名单
void setWhitelistHandler(const HttpConnPtr &con) {
    string content = con.getRequest().getBody().toString();
    CJsonObject respObj;
    CJsonObject reqContentParser(content);

    //解析请求数据中的每个字段
    auto parseIpList = [&](const string &key, string &output) {
        if (!reqContentParser.Get(key, output)) {
            return false;
        }
        return true;
    };
    T_WhiteList whiteList;
    if (parseIpList("old_startip", whiteList.old_start_ip) == true
        && parseIpList("new_startip", whiteList.start_ip) == true
        && parseIpList("old_endip", whiteList.old_end_ip) == true
        && parseIpList("new_endip", whiteList.end_ip) == true
        && whiteList.start_ip.size() > 0) {
        //执行白名单编辑
        BatManager *pBatMng = BatManager::Inst();

        //查询每条白名单记录，对比确认无重复
        std::vector <T_WhiteList> vctWhiteList;
        pBatMng->GetWhiteList(vctWhiteList);
        for (T_WhiteList &tempList : vctWhiteList) {
            if (whiteList.start_ip == tempList.start_ip && whiteList.end_ip == tempList.end_ip) {
                Errorf("modWhitelistHandler, param error");
                setResponse(con, HTTP_BAD_REQUEST, "param error");
                respObj.SetFail(ERROR_PARAM_ERROR);
                con.getResponse().body = Slice(respObj.ToString());
                return;
            }
        }

        pBatMng->SetWhiteList(whiteList);
    } else {
        Errorf("modWhitelistHandler, param error");
        setResponse(con, HTTP_BAD_REQUEST, "param error");
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }
    respObj.SetSucceed();
    con.getResponse().body = Slice(respObj.ToString());
    return;
}

//删除白名单
void delWhitelistHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    T_WhiteList whiteList;
    whiteList.start_ip = con.getRequest().getArg("start_ip");
    whiteList.end_ip = con.getRequest().getArg("end_ip");
    if (whiteList.start_ip.size() == 0) {
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }
    //执行白名单数据删除
    BatManager *pBatMng = BatManager::Inst();
    pBatMng->DelWhiteList(whiteList);
    respObj.SetSucceed();
    con.getResponse().body = Slice(respObj.ToString());
    return;
}

