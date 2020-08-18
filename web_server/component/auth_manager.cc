#include <stdio.h>
#include <iostream>
#include <map>
#include <uuid/uuid.h>
#include <arpa/inet.h>
#include "auth_manager.h"
#include "../../xbat_define.h"
#include "../../bats/bat_manager.h"
#include "../../common/string_util.h"
#include "../../common/shell_util.h"

using namespace std;
void genUUID(string &guid){
    guid.clear();
    uuid_t uu;
    int i;
    uuid_generate(uu);

    char buf[3] = {0};
    for (i=0; i<16; i++) {
        sprintf(buf, "%02x", uu[i]);
        guid.append(buf, 2);
    }
}

unsigned long getIpInt(string& strIp) {

    char tempIp[20];
    memset(tempIp, 0, 20);
    memcpy(tempIp, strIp.c_str(), strIp.size());
    char* next_token = NULL;
    char* ch1 = strtok_r(tempIp, ".", &next_token);
    char* ch2 = strtok_r(nullptr, ".", &next_token);
    char* ch3 = strtok_r(nullptr, ".", &next_token);
    char* ch4 = strtok_r(nullptr, ".", &next_token);
    if (ch1== nullptr || ch2== nullptr || ch3== nullptr || ch4== nullptr) {
        return 0;
    }
    unsigned int a = stoi(ch1);
    unsigned int b = stoi(ch2);
    unsigned int c = stoi(ch3);
    unsigned int d = stoi(ch4);
    return a*256*256*256 + b*256*256 + c*256 + d;
}


AuthManager *AuthManager::m_pAuth = nullptr;

AuthManager::AuthManager() {
    Init("/xbrother/app/xbat/config/global/auth.json");
}

AuthManager::~AuthManager() {
}

bool AuthManager::Init(const string &authFile) {
    m_sAuthFile = authFile;
    CJsonObject authObj;
    if (!authObj.BindFile(authFile)){
        return false;
    }

    CJsonObject usersObj = authObj["users"];
    if (!usersObj.IsArray()){
        return false;
    }

    for (int i=0; i<usersObj.GetArraySize(); i++){
        string account;
        string password;
        usersObj[i].Get("account", account);
        usersObj[i].Get("password", password);
        m_mAccountMap[account] = password;
    }

    CJsonObject cacheObj;
    if (!cacheObj.BindFile("/xbrother/app/xbat/tmp/auth_cache.json")){
        return false;
    }

    if (!cacheObj["sessions"].IsArray()){
        return false;
    }


    for (int i=0; i<cacheObj["sessions"].GetArraySize(); i++){
        string session;
        int timestamp;
        string account;

        cacheObj["sessions"][i].Get("session", session);
        cacheObj["sessions"][i].Get("timestamp", timestamp);
        cacheObj["sessions"][i].Get("account", account);
        std::pair<int, string> x;
        x.first = timestamp;
        x.second = account;
        m_mSessionMap[session] = x;
    }

    return true;
}

bool AuthManager::isIpInner(const string& strIp) {
    string ip = strIp;
    //获取白名单，验证ip是否在白名单范围
    std::vector<T_WhiteList> vctWhiteList;
    BatManager *pBatMng = BatManager::Inst();
    pBatMng->GetWhiteList(vctWhiteList);
    //无白名单数据，不做限制
    if (vctWhiteList.size() == 0) {
        return true;
    }
    //有数据，校验ip
    for (T_WhiteList &whiteList : vctWhiteList) {
        if (whiteList.end_ip.size() == 0) {
            whiteList.end_ip = whiteList.start_ip;
        }

        unsigned long lDesIp = getIpInt(ip);
        unsigned long lBegin = getIpInt(whiteList.start_ip);
        unsigned long lEnd = getIpInt(whiteList.end_ip);
        if ((lDesIp>=lBegin) && (lDesIp<=lEnd)) {
            return true;
        }
        //if (inet_addr(strIp.c_str()) != INADDR_NONE && inet_addr(strBegin.c_str()) != INADDR_NONE && inet_addr(strEnd.c_str()) != INADDR_NONE) {
    }
    return false;
}
// Login 使用host，account，password 进行鉴权，返回session使用guid，并将session存入m_sSessionMap，后续前端使用session交互
E_ERROR AuthManager::Login(const string &host, const string &account, const string &password, string &session) {
    m_mt.lock();
    string passwd = m_mAccountMap[account];
    m_mt.unlock();
    if (passwd != password){
        return ERROR_AUTH_FAILED;
    }
    genUUID(session);
    m_mt.lock();
    // 每次登陆，先扫描一次，清理掉过期的session
    int now =  time(NULL);
    std::vector<string> delSessions;
    for(auto &iter:m_mSessionMap){
        if  (now-iter.second.first > 3600) {
            // 超时
            delSessions.push_back(iter.first);
        }
    }
    for (auto &s:delSessions){
        m_mSessionMap.erase(s);
    }
    std::pair<int, std::string> x;
    x.first = now;
    x.second = account;
    m_mSessionMap[session] = x;
    cacheSession();
    m_mt.unlock();

    return ERROR_NONE;
}

bool AuthManager::cacheSession() {
    CJsonObject cacheObj;
    cacheObj.AddEmptySubArray("sessions");
    for (auto &iter:m_mSessionMap){
        CJsonObject sessionObj;
        sessionObj.Set("session", iter.first);
        sessionObj.Set("timestamp", iter.second.first);
        sessionObj.Set("account", iter.second.second);

        cacheObj["sessions"].Add(sessionObj);
    }
    cacheObj.SaveFile("/tmp/auth_cache.json");
    return true;
}


E_ERROR AuthManager::Logout(const string &session) {
    m_mt.lock();
    m_mSessionMap.erase(session);
    cacheSession();
    m_mt.unlock();
    return ERROR_NONE;
}

E_ERROR AuthManager::ChangePassword(const string &cookie, const string &oldPassword, const string &newPassword) {
    map<string, string> cookieMap;
    StringToMap(cookie, cookieMap);
    m_mt.lock();
    auto &x = m_mSessionMap[cookieMap["X_GU_SID"]];
    m_mt.unlock();
    auto username = x.second;

    if (username.size() == 0) {
        username = "admin";
    }
    CJsonObject authObj;
    if (!authObj.BindFile(m_sAuthFile)){
        return ERROR_READ_FAIL;
    }

    CJsonObject &usersObj = authObj["users"];
    if (!usersObj.IsArray()){
        return ERROR_READ_FAIL;
    }

    for (int i=0; i<usersObj.GetArraySize(); i++){
        string account;
        usersObj[i].Get("account", account);
        if (username != account){
            continue;
        }
        string password;
        usersObj[i].Get("password", password);
        if (oldPassword != password){
            return ERROR_CHANGE_PASSWORD_FAILED;
        }
        m_mt.lock();
        m_mAccountMap[account] = newPassword;
        m_mt.unlock();
        usersObj[i].Set("password", newPassword);
    }
    if (!authObj.SaveFile(m_sAuthFile)){
        m_mt.lock();
        m_mAccountMap[username] = oldPassword;
        m_mt.unlock();
        return ERROR_CHANGE_PASSWORD_FAILED;
    }
    return ERROR_NONE;
}

bool AuthManager::CheckAuth(const string &ip, const string &cookie) {
    map<string, string> cookieMap;
    StringToMap(cookie, cookieMap);
    m_mt.lock();
    auto &x = m_mSessionMap[cookieMap["X_GU_SID"]];
    m_mt.unlock();
    if (x.first == 0) {
        // 未登录过
        return false;
    }

    // 更新时间戳
    m_mt.lock();
    x.first = time(NULL);
    m_mt.unlock();

    return true;
}

bool AuthManager::ResetPassword() {
    string username = "admin";
    CJsonObject authObj;
    if (!authObj.BindFile(m_sAuthFile)){
        return false;
    }

    CJsonObject &usersObj = authObj["users"];
    if (!usersObj.IsArray()){
        return false;
    }

    for (int i=0; i<usersObj.GetArraySize(); i++){
        string account;
        usersObj[i].Get("account", account);
        if (username != account){
            continue;
        }
        usersObj[i].Set("password", "admin123");
    }
    return true;
}
