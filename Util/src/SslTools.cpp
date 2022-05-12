#include "SslTools.h"
#include <openssl/des.h>
#include <openssl/sha.h>
#include<string.h>
#include<vector>

namespace Xbat {
namespace Util {
  static std::string DES_ECB_KEY = "07559213";

  std::string DesEcbEncrypt( std::string &clearTxt){
    std::string cipherTxt;
    DES_cblock keyEncrypt;
    memset(keyEncrypt, 0, 8);

    int keyLen = (DES_ECB_KEY.length() <= 8) ? DES_ECB_KEY.length():8;
    memcpy(keyEncrypt, DES_ECB_KEY.c_str(), keyLen);

    DES_key_schedule keySchedule;
    DES_set_key_unchecked(&keyEncrypt, &keySchedule);

    const_DES_cblock inputTxt;
    DES_cblock outputTxt;
    std::vector<unsigned char> vecCipher;
    unsigned char tmp[8];

    for(int i=0; i< clearTxt.length()/ 8; i++){
      memcpy(inputTxt, clearTxt.c_str()+i*8, 8);
      DES_ecb_encrypt(&inputTxt, &outputTxt, &keySchedule, DES_ENCRYPT);
      memcpy(tmp,outputTxt, 8);

      for(int j=0; j<8; j++){
        vecCipher.push_back(tmp[j]);
      }
    }

    if(0 != clearTxt.length() %8){
      int cur = (clearTxt.length() / 8) * 8;
      int left = clearTxt.length() - cur;
      memset(inputTxt, 0, 8);
      memcpy(inputTxt, clearTxt.c_str()+cur, left);
      DES_ecb_encrypt(&inputTxt, &outputTxt, &keySchedule, DES_ENCRYPT);
      memcpy(tmp,outputTxt, 8);
      for(int j=0; j<8; j++){
        vecCipher.push_back(tmp[j]);
      }
    }

    cipherTxt.clear();
    cipherTxt.assign(vecCipher.begin(), vecCipher.end() );

    return cipherTxt;
  }

	std::string DesEcbDecrypt( std::string &cipherTxt){
    std::string clearTxt;
    DES_cblock keyEncrypt;
    memset(keyEncrypt, 0, 8);

    int keyLen = (DES_ECB_KEY.length() <= 8) ? DES_ECB_KEY.length():8;
    memcpy(keyEncrypt, DES_ECB_KEY.c_str(), keyLen);

    DES_key_schedule keySchedule;
    DES_set_key_unchecked(&keyEncrypt, &keySchedule);

    const_DES_cblock inputTxt;
    DES_cblock outputTxt;
    std::vector<unsigned char> vecClear;
    unsigned char tmp[8];

    for(int i=0; i< cipherTxt.length()/ 8; i++){
      memcpy(inputTxt, cipherTxt.c_str()+i*8, 8);
      DES_ecb_encrypt(&inputTxt, &outputTxt, &keySchedule, DES_DECRYPT);
      memcpy(tmp,outputTxt, 8);

      for(int j=0; j<8; j++){
        vecClear.push_back(tmp[j]);
      }
    }

    if(0 != cipherTxt.length() %8){
      int cur = cipherTxt.length() / 8 * 8;
      int left = cipherTxt.length() - cur;
      memset(inputTxt, 0, 8);
      memcpy(inputTxt, cipherTxt.c_str()+cur, left);
      DES_ecb_encrypt(&inputTxt, &outputTxt, &keySchedule, DES_DECRYPT);
      memcpy(tmp,outputTxt, 8);
      for(int j=0; j<8; j++){
        vecClear.push_back(tmp[j]);
      }
    }

    clearTxt.clear();
    clearTxt.assign(vecClear.begin(), vecClear.end() );

    return clearTxt;
  }

}  // namespace util
}  // namespace xbrother
