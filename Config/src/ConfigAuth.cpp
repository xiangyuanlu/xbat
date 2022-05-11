
#include <ConfigAuth.h>
#include <spdlog/spdlog.h>
#include <SslTools.h>
#include <XSplit.h>
#include <fstream>
#include <iostream>

namespace Xbat {
namespace Config {

const std::string WEB_ACCOUNT = "WebAccount";
const std::string WEB_PASSWD = "WebPasswd";
const std::string LCD_PASSWD = "LcdPasswd";
const std::string WEB_ACC_DEFAULT = "admin";
const std::string WEB_PWD_DEFAULT = "admin123";

ConfigAuth::ConfigAuth() {
    path_ = CurrentDir() + "/Config/auth.data";
    ifstream infile;
    std::string cipherAuth = "";
    std::string clearAuth = "";

    if(access(path_.c_str(), F_OK) == 0){
      infile.open(path_);
      if(infile.is_open()){
        istreambuf_iterator<char> begin(infile);
        istreambuf_iterator<char> end;
        std::string readAuth(begin, end);
      }
    }
    //读到加密认证数据
    if(!cipherAuth.empty()){
      clearAuth = Util::DesEcbDecrypt( cipherAuth);
    }

    //没有读到密码数据，使用默认密钥，并给出错误日志
    if(clearAuth.empty()){
      clearAuth = "WebAccount=admin;WebPasswd=admin123;LcdPasswd=1234";
      cipherAuth = Util::DesEcbEncrypt(clearAuth);
      SPDLOG_ERROR("Auth.data do not exist, will use default account");
      //TODO ERROR——LOG
    }

    Util::SplitStringToMap(clearAuth,  ";", "=", authors_);
    infile.close();

    SaveAuthors(cipherAuth);
}

ConfigAuth::~ConfigAuth() {}

ConfigAuth &ConfigAuth::GetInstance() {
    static ConfigAuth cfgAuth;
    return cfgAuth;
}

void ConfigAuth::SaveAuthors(const std::string& cipherAuthor){
    ofstream osf;
    osf.open(path_);
    if(osf){
      ofstream outFile(path_, ios::out);
      if(outFile.is_open()){
        outFile.clear();
        outFile << cipherAuthor;
        outFile.close();
      }
    }  
}


bool ConfigAuth::ChangePassword(string &usrName, string &oldPassword,
                                string &newPassword) {

  std::string accStore = WEB_ACC_DEFAULT;
  std::string pwdStore = WEB_PWD_DEFAULT;

  if(authors_.count(WEB_ACCOUNT)){
    accStore = authors_[WEB_ACCOUNT];
  }
  if(authors_.count(WEB_PASSWD)){
    pwdStore = authors_[WEB_PASSWD];
  }

  if(accStore == usrName && pwdStore == oldPassword){
    authors_[WEB_PASSWD] = newPassword;
    if(newPassword.empty()){
      return false;
    }

    std::string clearStr = "";
    Util::SplitMapToString(clearStr, ";", "=", authors_);
    std::string cipherStr = Util::DesEcbEncrypt(clearStr);
    SaveAuthors(cipherStr);
    return true;
  }
  return false;
}

int ConfigAuth::Login(string &usrName, string &password) {
  int ret = -1;
  int buteFlag = tableToml_["auth"]["bruteForce"].value_or(0);

  static int tlast = std::time(0);
  static int tryTimes = 0;

  std::string accStore = WEB_ACC_DEFAULT;
  std::string pwdStore = WEB_PWD_DEFAULT;
  if(authors_.count(WEB_ACCOUNT)){
    accStore = authors_[WEB_ACCOUNT];
  }
  if(authors_.count(WEB_PASSWD)){
    pwdStore = authors_[WEB_PASSWD];
  }

    if (accStore == usrName && pwdStore == password) {
        ret = 0;
    }
    // if (tableToml_["auth"]["account"].value_or("admin") == usrName &&
    //     tableToml_["auth"]["password"].value_or("admin123") == password) {
    //     ret = 0;
    // }

  if (buteFlag) {
    int tnow = std::time(0);

    if ((tnow - tlast) < 120) {
      if (tryTimes > 4) {
        ret = -2;
      }
    } else {
      tryTimes = 0;
    }

    if (-1 == ret) {
      tryTimes++;
      tlast = tnow;
    }
    if (0 == ret) {
      tryTimes = 0;
    }
  }

  return ret;
}

bool ConfigAuth::LoginCheck(string &psmd5) {
    return true;
}
}
}
