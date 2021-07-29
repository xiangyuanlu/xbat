#!/usr/bin/env bash
VERSION=$(git describe --tags HEAD | awk -F '-' '{print $1}')

PACKAGE=X86-${VERSION}_XBAT.tgz
MD5=X86-${VERSION}_XBAT.md5

DIST=dist-x86

rm -rf  ${DIST}
mkdir -p ${DIST}

rm -rf build-x86
mkdir -p build-x86
cd build-x86
cmake -DCMAKE_BUILD_TYPE=Release ../
make -j8

dump_syms ./xbat > xbat.sym
SYMBOS_PATH=$(head -n1 xbat.sym | awk -F ' ' '{print $4}')
mkdir -p ./symbols/xbat/${SYMBOS_PATH}
mv xbat.sym ./symbols/xbat/${SYMBOS_PATH}

strip xbat

cd ../
cp -rf build-x86/xbat ${DIST}
cp -rf www ${DIST}
cd ${DIST}
tar -czvf ${PACKAGE} www xbat
md5sum ${PACKAGE}  > ${MD5}
