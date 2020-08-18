
#VERSION=`git for-each-ref --sort=creatordate --format='%(refname)' | grep refs/tags | sed -e 's:refs/tags/::g' | tail -1`

.PHONY: clean

arm: arm-build #recover

x86: x86-build

arm-build: #version
	#cd build/arm; rm -rf CMakeCache.txt CMakeFiles Makefile cmake_install.cmake xbat
	cd build/arm; cmake -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=./toolchain.cmake .; make -j8
	mv build/arm/xbat ./
	arm-linux-strip xbat

x86-build: #version
	cd build/x86_64; cmake .; make -j8
	mv build/x86_64/xbat ./
	#strip xbat

#version:
#	sed -i "/VERSION/d" version.h
#	echo 'const string VERSION="@VERSION@";' >> version.h
#	sed -i "s/@VERSION@/$(VERSION)/g" version.h

clean:
	cd build/arm; rm -rf CMakeCache.txt CMakeFiles Makefile cmake_install.cmake xbat
	cd build/x86_64; rm -rf CMakeCache.txt CMakeFiles Makefile cmake_install.cmake xbat
	rm xbat

recover:
	git checkout version.h

npm:
	yum install nodejs -y
	yum install npm -y
	npm config set registry https://registry.npm.taobao.org
	npm install -g uglify-js

webpack:
	rm -rf www
	cp -rf web_frontend www
	cd www; find ./ -name "*.js" | grep -v min | grep -v My97DatePicker| xargs -P 8 -i uglifyjs {} -m -o {}
	tar -czf www.tar.gz www
	rm -rf www

pack: arm webpack
	rm -rf xweb-$(VERSION)
	mkdir xweb-$(VERSION)
	mv xweb xweb-$(VERSION)
	chmod a+x xwebConsole
	cp -rf xwebConsole xweb-$(VERSION)
	cp -rf build/install.sh xweb-$(VERSION)
	tar -zxf www.tar.gz -C xweb-$(VERSION)
	mv xweb-$(VERSION)/www xweb-$(VERSION)/web_frontend
	#cp -rf web_frontend xweb-$(VERSION)
	cp -rf config xweb-$(VERSION)
	mv xweb-$(VERSION)/config/global/config.arm.json xweb-$(VERSION)/config/global/config.json
	tar -czf xweb-$(VERSION).tar.gz xweb-$(VERSION)
	rm -rf xweb-$(VERSION) www.tar.gz

sync:
	cp -rf ../xtemplate/protocol/* config/protocol/
	cp -rf ../xtemplate/com_io_select.json config/templates/
	cp -rf ../xtemplate/config_sys_com.json config/templates/
	cp -rf ../xtemplate/config_ui* config/templates/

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

