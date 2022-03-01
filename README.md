

# 1)install
## 1.1 install toolchain
sudo tar zxvf xbm-sdk.tar.gz -C /usr/local/


# 2)compile
## 2.1 ARM
mkdir -p build-arm  
cd build-arm  
cmake -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=../toolchain-xbm.cmake ../   
make


cmake -DCMAKE_BUILD_TYPE=Debug -DCMAKE_TOOLCHAIN_FILE=../toolchain-xbm.cmake ../  
cmake -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_TOOLCHAIN_FILE=../toolchain-xbm.cmake ../  
cmake -DCMAKE_BUILD_TYPE=MinSizeRel -DCMAKE_TOOLCHAIN_FILE=../toolchain-xbm.cmake ../  

## 2.2 X86
mkdir -p build  
cd build 
cmake ../  
make

# 3) Libs

## 3.1 spdlog
mkdir build && cd build && cmake ../ && make && make install
## 3.2 fmt
mkdir build && cd build && cmake ../ && make && make install
## 3.3 mosquitto
mkdir build && cd build && cmake -DDOCUMENTATION=OFF ../ && make && make install  


usage in cmake :

find_package(PkgConfig REQUIRED)
pkg_search_module(PKG_MOSQUITTO REQUIRED  libmosquitto)


target_include_directories(
  ${TARGET_NAME}
  PUBLIC "include"
  ${PKG_MOSQUITTO_INCLUDE_DIRS}
  )

## 3.4 protobuf


## 3.5 google breakpad

arm cross-compile



./configure --host=arm-linux --prefix=/usr/
make  
make DESTDIR=/usr/local/sdk-xbm/arm-xbrother-linux-gnueabi/sysroot/ install    


生成可读调用栈的前提条件是由符号文件。 符号文件可以通过以下方法生产：

在编译应用的二进制代码时使用 -g 选项
用 ./configure && make 编译 dump_syms
用 dump_sys 生成符号文件，如 $ dump_syms ./xassets > xassets.sym
在使用 minidump_stackwalk 前，要将符号文件放到文件第一行指定的目录中。 可以参考 Mozilla 仓库里的 symbolstore.py 或下面的示例。

$ head -n1 xassets.sym
MODULE Linux arm 40987F604A51DD800760F2EE341102CC0 xassets
$ mkdir -p ./symbols/xassets/6EDC6ACDB282125843FD59DA9C81BD830
$ mv xassets.sym ./symbols/xassets/6EDC6ACDB282125843FD59DA9C81BD830

minidump_stackwalk ./366918c8-7b83-4e1c-76674baa-3f70cbfa.dmp ./symbols/

