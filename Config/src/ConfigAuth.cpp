
#include <ConfigAuth.h>
#include <spdlog/spdlog.h>
#include <SslTools.h>
#include <XSplit.h>
#include <fstream>
#include <iostream>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
namespace Xbat {
namespace Config {
const std::string WEB_ACCOUNT = "WebAccount";
const std::string WEB_PASSWD = "WebPasswd";
const std::string LCD_PASSWD = "LcdPasswd";
static std::string WEB_ACC_DEFAULT = "";
static std::string WEB_PWD_DEFAULT  = "";
static std::string LCD_PWD_DEFAULT = "";
const int AUTH_SIZE = 256;

ConfigAuth::ConfigAuth() {
    for(int i=4;i>0;i--){
      LCD_PWD_DEFAULT += std::to_string(i);
    }

    char a1[18] = {'a','b','d','e','m', 'n','i','j','n','A','@','#','1','1','2','2','3','3'};
    for(int i =0; i < 10; i++){
      if(0 == i%2){
        std::string tmp_str(1, a1[i]);
        WEB_ACC_DEFAULT +=  tmp_str;
      }
    }

    WEB_PWD_DEFAULT = "A";
     for(int i =1; i < 18; i++){
      if(0 == i%2){
        std::string tmp_str(1, a1[i]);
        WEB_PWD_DEFAULT +=  tmp_str;
      }
    }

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
        infile.close();
      }
    }

    //读到加密认证数据
    if(!cipherAuth.empty()){
      unsigned char ciphertext[AUTH_SIZE];
      unsigned char plaintext[AUTH_SIZE];
      memset(ciphertext, 0, AUTH_SIZE);
      memset(plaintext, 0,AUTH_SIZE);

      int ciphertext_len = cipherAuth.size();
      memcpy(ciphertext, cipherAuth.c_str(), ciphertext_len);
      int plain_len = Util::aes_decrypt(ciphertext, ciphertext_len, plaintext);

      char buf[2];
      memset(buf, 0, 2);
      memcpy(buf, plaintext, 2);
      int len = (buf[0]) | (buf[1] << 8);
      std::string plainstr(plaintext+2, plaintext+ 2 + len);

      clearAuth = plainstr;
    }

    //没有读到密码数据，使用默认密钥，并给出错误日志
    if(clearAuth.empty()){
      clearAuth = WEB_ACCOUNT +"=" + WEB_ACC_DEFAULT+";";
      clearAuth += WEB_PASSWD +"=" + WEB_PWD_DEFAULT+";";
      clearAuth += LCD_PASSWD +"=" + LCD_PWD_DEFAULT;

      std::string fullStr = AddLen(clearAuth);
      EncryptSaveAuthors(fullStr);
    }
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

void ConfigAuth::EncryptSaveAuthors(const std::string& plain){
  unsigned char plaintext[AUTH_SIZE];
  memset(plaintext, 0, AUTH_SIZE);
  unsigned char ciphertext[AUTH_SIZE];
  memset(ciphertext, 0, AUTH_SIZE);

  int plainlen = plain.size();
  memcpy(plaintext,plain.c_str(),plainlen);
  int cipher_len = Util::aes_encrypt(plaintext,plainlen,ciphertext);
  std::string cipherstr(ciphertext, ciphertext+cipher_len);

    ofstream osf;
    osf.open(path_);
    if(osf){
      ofstream outFile(path_, ios::out);
      if(outFile.is_open()){
        outFile.clear();
        outFile << cipherstr;
        outFile.close();
      }
      chmod(path_.c_str(), 0640);
    }
}


std::string ConfigAuth::AddLen(std::string clearStr){
  char buf[2];
  memset(buf, 0, 2);
  int len = clearStr.length();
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
    EncryptSaveAuthors(fullStr);
}

int ConfigAuth::ChangePassword(string &usrName, string &oldPassword,
                                string &newPassword) {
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

  if(accStore == usrName && pwdStore == oldPassword && pwdStore != newPassword){
    authors_[WEB_PASSWD] = newPassword;
    if(newPassword.empty()){
      ret = -1;
      // return false;
    }else{
      std::string clearStr = "";
      Util::SplitMapToString(clearStr, ";", "=", authors_);
      std::string fullStr = AddLen(clearStr);
      EncryptSaveAuthors(fullStr);
      ret = 0;
    }
    // return true;
  }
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

    if(-2 == ret) {
      change_failed_too_many_ = true;
    }else{
      change_failed_too_many_ = false;
    }
  }

  return ret;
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

  if (buteFlag) {
    int tnow = std::time(0);
    if(true == change_failed_too_many_){
      tlast = tnow;
      tryTimes = 5;
      change_failed_too_many_ = false;
    }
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
