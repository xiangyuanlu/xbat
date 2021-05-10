VERSION=`git for-each-ref --sort=creatordate --format='%(refname)' | grep refs/tags | sed -e 's:refs/tags/::g' | tail -1`

.PHONY: clean

arm: arm-build #recover

x86: x86-build

armv7l: armv7l-build
arm-build: version
	#cd build/arm; rm -rf CMakeCache.txt CMakeFiles Makefile cmake_install.cmake xbat
	cd build/arm; cmake -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=./toolchain.cmake .; make -j8
	mv build/arm/xbat ./
	arm-linux-strip xbat

x86-build: version
	cd build/x86_64; cmake .; make -j8
	mv build/x86_64/xbat ./
	strip xbat

armv7l-build: version
	cd build/armv7; cmake -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=./toolchain.cmake .; make -j8
	mv build/armv7/xbat ./

version:
	sed -i "/VERSION/d" version.h
	echo 'const string XBAT_VERSION="@VERSION@";' >> version.h
	sed -i "s/@VERSION@/$(VERSION)/g" version.h

clean:
	cd build/arm; rm -rf CMakeCache.txt CMakeFiles Makefile cmake_install.cmake xbat
	cd build/x86_64; rm -rf CMakeCache.txt CMakeFiles Makefile cmake_install.cmake xbat
	rm xbat

recover:
	git checkout version.h

gcc-arm: arm-env
	# armv5l 交叉编译环境配置
	wget http://pub.yanfa.xbrother.com/develop/arm-linux-uclibc-4.8.5-B02.tar.gz
	tar -xvf arm-linux-uclibc-4.8.5-B02.tar.gz -C /usr/local/
	rm -rf arm-linux-uclibc-4.8.5-B02.tar.gz

arm-env:
	sed -i '/arm-linux-uclibc/d' /etc/profile && echo 'export PATH=$$PATH:/usr/local/arm-linux-uclibc-4.8.5-B02/usr/bin' >> /etc/profile
	sed -i '/COLLECT_GCC/d' /etc/profile && echo 'export COLLECT_GCC=/usr/local/arm-linux-uclibc-4.8.5-B02/usr/bin/arm-linux-gcc.br_real' >> /etc/profile
	sed -i '/COLLECT_LTO_WRAPPER/d' /etc/profile && echo 'export COLLECT_LTO_WRAPPER=/usr/local/arm-linux-uclibc-4.8.5-B02/usr/libexec/gcc/arm-nuvoton-linux-uclibcgnueabi/4.8.5/lto-wrapper' >> /etc/profile

dev: gcc-arm arm-env

