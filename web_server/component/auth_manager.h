#ifndef XBAT_AUTH_H
#define XBAT_AUTH_H
#include <uuid/uuid.h>

#include <vector>
#include <mutex>
#include <unordered_map>
#include "../../common/typedef.h"
#include "../../common/json/CJsonObject.h"

using namespace std;

class AuthManager {
public:
    AuthManager(const AuthManager &) = delete;
    AuthManager &operator=(const AuthManager &) = delete;

    static AuthManager *Instance() {
        if (m_pAuth != nullptr) {
            return m_pAuth;
        }
        m_pAuth = new AuthManager();
        return m_pAuth;
    }
    bool Init(const string &authFile);

    E_ERROR Login(const string &host, const string &account, const string &password, string &session);
    E_ERROR Logout(const string &session);
    bool CheckAuth(const string &ip, const string &cookie);
    E_ERROR ChangePassword(const string &session, const string &oldPassword, const string &newPassword);
    bool isIpInner(const string& strIp);
    bool ResetPassword();

private:
    bool cacheSession();

private:
    AuthManager();
    ~AuthManager();
    static AuthManager *m_pAuth;
    string m_sAuthFile;
    std::mutex m_mt;
    unordered_map<std::string, std::string> m_mAccountMap;
    unordered_map<std::string, std::pair<int, std::string>> m_mSessionMap;
};
#endif
