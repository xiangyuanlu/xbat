#include "SslTools.h"
// #include <openssl/sha.h>
#include <openssl/conf.h>
#include <openssl/aes.h>
// #include <openssl/err.h>
#include<string.h>
#include<vector>

namespace Xbat {
namespace Util {
  //aes
  static unsigned char *key = (unsigned char *)"0755xbrotherxbatchenmingzhongdashuaibi";
  static unsigned char *iv = (unsigned char *)"0755xbrotherxbatchen";

  int aes_encrypt(unsigned char *plaintext, int plaintext_len, unsigned char *ciphertext){
    EVP_CIPHER_CTX *ctx;
    int len;
    int ciphertext_len;

    // if(!(ctx = EVP_CIPHER_CTX_new())){
    //   return -1;
    // }
    // if(1 != EVP_EncryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key, iv)){
    //   return -2;
    // }
    // if(1 != EVP_EncryptUpdate(ctx, ciphertext, &len, plaintext, plaintext_len)){
    //   return -3;
    // }
    // ciphertext_len = len;
    // if(1 != EVP_EncryptFinal_ex(ctx, ciphertext + len, &len)){
    //   return -4;
    // }
    // ciphertext_len += len;
    // EVP_CIPHER_CTX_free(ctx);
    return ciphertext_len;
  }

int aes_decrypt(unsigned char *ciphertext, int ciphertext_len, unsigned char *plaintext){
    EVP_CIPHER_CTX *ctx;
    int len;
    int plaintext_len;

    // if(!(ctx = EVP_CIPHER_CTX_new())){
    //   return -1;
    // }
    // if(1 != EVP_DecryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key, iv)){
    //   return -2;
    // }
    // if(1 != EVP_DecryptUpdate(ctx, plaintext, &len, ciphertext, ciphertext_len)){
    //   return -3;
    // }
    // plaintext_len = len;
    // if(1 != EVP_DecryptFinal_ex(ctx, plaintext + len, &len)){
    //   return -4;
    // }
    // plaintext_len += len;

    // EVP_CIPHER_CTX_free(ctx);
    return plaintext_len;
}

}  // namespace util
}  // namespace xbrother
