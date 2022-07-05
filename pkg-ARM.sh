#!/usr/bin/env bash
VERSION=$(git describe --tags HEAD | awk -F '-' '{print $1}')

PACKAGE=ARM-${VERSION}_XBAT.tgz
MD5=ARM-${VERSION}_XBAT.md5

DIST=dist

rm -rf  ${DIST}
mkdir -p ${DIST}

arm-linux-strip build/xbat

cp -rf build/xbat ${DIST}
cp -rf www ${DIST}
cp -rf Resource/tools ${DIST}
cd ${DIST}
mv tools/install.sh ./
tar -czvf ${PACKAGE} www xbat tools install.sh
md5sum ${PACKAGE}  > ${MD5}
