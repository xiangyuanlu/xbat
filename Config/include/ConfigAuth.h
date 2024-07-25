
#pragma once

#include <Config.h>
#include <unordered_map>
namespace Xbat {
namespace Config {

class ConfigAuth : public Config {
public:
    static ConfigAuth &GetInstance();

public:
    //0 success -1 failed -2 track
    int ChangePassword(string &usrName, string &oldPassword,
                        string &newPassword);
    //0 success -1 failed -2 track
    int Login(string &usrName, string &password);

    bool LoginCheck(string &psmd5);

    std::string GetLcdPasswd();
    void SetLcdPasswd(std::string newPwd);

private:
    ConfigAuth();

    ~ConfigAuth();

    ConfigAuth(const ConfigAuth &) = delete;

    ConfigAuth &operator=(const ConfigAuth &) = delete;
    void SaveAuthors(const std::string& cipherAuthor);
    void EncryptSaveAuthors(const std::string& plaintext);
    std::string AddLen(std::string clearTxt);
    std::string path_;
    std::unordered_map<std::string, std::string> authors_;
    bool change_failed_too_many_ = false;
    std::string web_acc_default = "";
    std::string web_pwd_default  = "";
    std::string lcd_pwd_default = "";
};
}
}
