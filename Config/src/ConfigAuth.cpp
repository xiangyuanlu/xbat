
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
const std::string LCD_PWD_DEFAULT = "4321";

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
        cipherAuth = readAuth;
      }
    }

    //读到加密认证数据
    if(!cipherAuth.empty()){
      clearAuth = Util::DesEcbDecrypt( cipherAuth);
      SPDLOG_ERROR("--- read clear auth:{0}", clearAuth);

      char buf[2];
      memset(buf, 0, 2);
      memcpy(buf, clearAuth.c_str(), 2);
      int len = (buf[0]) | (buf[1] << 8);
      clearAuth = clearAuth.substr(2, len);
    }

    //没有读到密码数据，使用默认密钥，并给出错误日志
    if(clearAuth.empty()){
      clearAuth = "WebAccount=admin;WebPasswd=admin123;LcdPasswd=4321";
      std::string fullStr = AddLen(clearAuth);
      cipherAuth = Util::DesEcbEncrypt(fullStr);
      SaveAuthors(cipherAuth);
    }
    SPDLOG_DEBUG("auth info clear : {0}", clearAuth);
    Util::SplitStringToMap(clearAuth,  ";", "=", authors_);

    infile.close();

    PeelFile("global.toml");
    fullPath_ = CurrentDir() + "/Config/global.toml";
    tableToml_ = toml::parse_file(fullPath_);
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

std::string ConfigAuth::AddLen(std::string clearStr){
  char buf[2];
  memset(buf, 0, 2);
  int len = clearStr.length();
  SPDLOG_ERROR("len = {0}",len);
  buf[0] = (len >> 0) & 0xff;
  buf[1] = (len >> 8) & 0xff;
  std::string lenStr = buf;
  lenStr.resize(2);
  std::string retStr = lenStr + clearStr;

  return retStr;
}

std::string ConfigAuth::GetLcdPasswd(){
  std::string pwd = LCD_PWD_DEFAULT;
  if(authors_.count(LCD_PASSWD)){
    pwd = authors_[LCD_PASSWD];
  }
  return pwd;
}

void ConfigAuth::SetLcdPasswd(std::string newPwd){
    authors_[LCD_PASSWD] = newPwd;
    std::string clearStr = "";
    Util::SplitMapToString(clearStr, ";", "=", authors_);
    std::string fullStr = AddLen(clearStr);
    std::string cipherStr = Util::DesEcbEncrypt(fullStr);
    SaveAuthors(cipherStr);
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
    std::string fullStr = AddLen(clearStr);
    std::string cipherStr = Util::DesEcbEncrypt(fullStr);
    SaveAuthors(cipherStr);
    return true;
  }
  return false;
}

int ConfigAuth::Login(string &usrName, string &password) {
  int ret = -1;
  int buteFlag = tableToml_["web"]["bruteForce"].value_or(0);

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
