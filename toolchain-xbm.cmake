

#目标机target所在的操作系统名称，比如ARM或者Linux你就需要写"Linux",如果Windows平台你就写"Windows",如果你的嵌入式平台没有相关OS你即需要写成"Generic",只有当CMAKE_SYSTEM_NAME这个变量被设置了，CMake才认为此时正在交叉编译，它会额外设置一个变量
#CMAKE_CROSSCOMPILING为TRUE
#this is required
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_VERSION 1)
set(CMAKE_SYSTEM_PROCESSOR armv5l)

if(DEFINED ENV{SDK_XBM_ROOT} AND NOT "$ENV{SDK_XBM_ROOT}" STREQUAL "")
  file(TO_CMAKE_PATH "$ENV{SDK_XBM_ROOT}" SDK_XBM_ROOT)
else()
  set(SDK_XBM_ROOT "/usr/local/sdk-xbm")
endif()

set(SDK_ROOT "${SDK_XBM_ROOT}/arm-xbrother-linux-gnueabi/sysroot")
# set(SDK_ROOT "/opt/arm-buildroot-linux-gnueabi_sdk-buildroot/arm-buildroot-linux-gnueabi/sysroot")

#代表了一系列的相关文件夹路径的根路径的变更，编译器到指定的根目录下寻找对应的系统库
#set(CMAKE_SYSROOT ${SDK_ROOT})
set(CMAKE_FIND_ROOT_PATH ${SDK_ROOT})

set(ENV{PKG_CONFIG_PATH} "${SDK_ROOT}/usr/lib/pkgconfig")
set(PKG_CONFIG_EXECUTABLE "${SDK_XBM_ROOT}/bin/pkg-config" CACHE PATH "" FORCE)
# set(PKG_CONFIG_EXECUTABLE "/opt/arm-buildroot-linux-gnueabi_sdk-buildroot/bin/pkg-config" CACHE PATH "" FORCE)

#指明C和C++编译器
set(COMPILE_DIR "${SDK_XBM_ROOT}/bin")
# set(COMPILE_DIR "/opt/arm-buildroot-linux-gnueabi_sdk-buildroot/bin")

set(CMAKE_C_COMPILER ${COMPILE_DIR}/arm-linux-gcc)
set(CMAKE_CXX_COMPILER ${COMPILE_DIR}/arm-linux-g++)

#对FIND_PROGRAM()起作用，有三种取值，NEVER,ONLY,BOTH,第一个表示不在你CMAKE_FIND_ROOT_PATH下进行查找，第二个表示只在这个路径下查找，第三个表示先查找这个路径，再查找全局路径，对于这个变量来说，一般都是调用宿主机的程序，所以一般都设置成NEVER
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)

#下面的三个选项表示只在交叉环境中查找库和头文件
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)


#指明头文件，生成的库，可执行程序的安装路径

SET(CMAKE_INSTALL_PREFIX "${SDK_ROOT}/usr" CACHE PATH "" FORCE)
SET(CMAKE_INSTALL_LIBDIR "${SDK_ROOT}/usr/lib" CACHE PATH "" FORCE)
SET(CMAKE_INSTALL_BINDIR "${SDK_ROOT}/usr/bin" CACHE PATH "" FORCE)
SET(CMAKE_INSTALL_SBINDIR "${SDK_ROOT}/usr/sbin" CACHE PATH "" FORCE)
SET(CMAKE_INSTALL_INCLUDEDIR "${SDK_ROOT}/usr/include" CACHE PATH "" FORCE)
SET(CMAKE_INSTALL_MANDIR "${SDK_ROOT}/usr/share/man" CACHE PATH "" FORCE)

