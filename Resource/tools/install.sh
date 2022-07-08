#!/usr/bin/env bash
cp tools/libiconv.so.2.6.1 /usr/lib
chmod 755 /usr/lib/libiconv.so.2.6.1
ln -sf /usr/lib/libiconv.so.2.6.1 /usr/lib/libiconv.so
ln -sf /usr/lib/libiconv.so.2.6.1 /usr/lib/libiconv.so.2

find /etc/ -name "*.conf" | xargs chmod 640

cp tools/S45app /etc/init.d
chmod 755 /etc/init.d/S45app

echo "installed, please reboot!!!"