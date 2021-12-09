#!/usr/bin/env bash
VERSION=$(git describe --tags HEAD | awk -F '-' '{print $1}')

PACKAGE=ARM-${VERSION}_XBAT.tgz
MD5=ARM-${VERSION}_XBAT.md5

DIST=dist

rm -rf  ${DIST}
mkdir -p ${DIST}

rm -rf build-arm
mkdir -p build-arm
cd build-arm
cmake -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=../toolchain-xbm.cmake ../
make -j12


dump_syms ./xbat > xbat.sym
SYMBOS_PATH=$(head -n1 xbat.sym | awk -F ' ' '{print $4}')
mkdir -p ./symbols/xbat/${SYMBOS_PATH}
mv xbat.sym ./symbols/xbat/${SYMBOS_PATH}

arm-linux-strip xbat

cd ../
cp -rf build-arm/xbat ${DIST}
cp -rf www ${DIST}
cd ${DIST}
tar -czvf ${PACKAGE} www xbat
md5sum ${PACKAGE}  > ${MD5}
