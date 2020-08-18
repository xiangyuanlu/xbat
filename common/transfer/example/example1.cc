/*
 * @Description: In User Settings Edit
 * @Author: your name
 * @Date: 2019-06-10 19:09:36
 * @LastEditTime: 2019-06-12 16:33:40
 * @LastEditors: Please set LastEditors
 */

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "transfer/transfer.h"

using namespace  XBroad::Transfer;

int main(int argc, char* argv[]) {
  if (argc != 2) {
    printf("params error\n");
    return -1;
  }

  printf("%s\n", argv[1]);
  // ITransfer *transfer = CreateTransfer("transfer=TcpTransfer;ip=192.168.50.154;port=8080;timeout=10000;addr=01");
  ITransfer *transfer = CreateTransfer(argv[1]);
  if (transfer != nullptr) {
    printf("start to connect \n");
    int rc = transfer->Connect();
    if (rc == 0) {
      printf("connect success \n");
      int n = transfer->Send("test\n", strlen("test\n"));
      printf("send success %d\n", n);
      char buf[1024] = {0};
      n = transfer->Recv(buf, 256);
      printf("recv %d : %s \n", n, buf);
    }
    Destroy(transfer);
  }
}


