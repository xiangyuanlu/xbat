BAT_VERSION=`git for-each-ref --sort=creatordate --format='%(refname)' | grep refs/tags | sed -e 's:refs/tags/::g' | tail -1`

# 服务信息
SERVICE = xbat
SERVICE_PLATFORM = centos embedded
SERVICE_HARDWARE = general lightning_a rainbow_b rainbow_c
SERVICE_PRODUCT_NAME = au gu ke

# 打包参数
PACKAGE_NAME := $(SERVICE)-$(BAT_VERSION)-$(PACKAGES_MODEL)-$(PLATFORM)
PACKAGE_FILES = dist \
				VERSION\
				module.yaml \
				Makefile
PACKAGE_MODEL = $(PACKAGES_MODEL)
PACKAGE_MODEL_LIST = release debug
TAG_VERSION := $(BAT_VERSION)
PACKAGE_BUILD = `date +%FT%T%z`
PACKAGE_COMMIT_SHA1 = `git rev-parse HEAD`

# 升级脚本列表
UPGRADE_SCRIPT_LIST = $(wildcard ./etc/upgrade/*)

# 相关变量
PLATFORM := $(PLATFORM)
HARDWARE := $(HARDWARE)
LANGUAGE := $(LANGUAGE)
INSTALL_PATH := /opt/xbrother/xbat
PRODUCT_NAME := $(PRODUCT_NAME)

ifeq ($(PRODUCT_NAME),au)
PRODUCT_PATH=/opt/au
else
PRODUCT_PATH=/opt/gu
endif

NULLSTRING :=
SPACE := $(NULLSTRING) #end

define env_exchange
	@sed -i -e "s|@INSTALL_PATH@|$(INSTALL_PATH)|g" $(1)
	@sed -i -e "s|@PRODUCT_DIR@|$(INSTALL_PATH)/$(SERVICE)|g" $(1)
	@sed -i -e "s|@PLATFORM@|$(PLATFORM)|g" $(1)
	@sed -i -e "s|@HARDWARE@|$(HARDWARE)|g" $(1)
endef

.PHONY: noparam build_env env build install uninstall tests backup restore upgrade build_simple

noparam:
	@echo '请输入相关执行参数: install, uninstall'
	@exit 1

build_simple:
	cd ../ && make x86

build:
	##测试构建环境参数
	$(if $(SERVICE),    @echo "'SERVICE' parameter is legal，value is '$(SERVICE)'",        @echo "'SERVICE' parameter is illegal" && exit 1)
	$(if $(TAG_VERSION),@echo "'TAG_VERSION' parameter is legal，value is '$(TAG_VERSION)'",@echo "'TAG_VERSION' parameter is illegal" && exit 1)
	$(if $(filter $(PACKAGE_MODEL_LIST),$(subst $(SPACE),,$(PACKAGE_MODEL))),@echo "'PACKAGE_MODEL' parameter is legal，value is '$(PACKAGE_MODEL)'",@echo "'PACKAGE_MODEL' parameter is illegal" && exit 1)
	##生成VERSION文件
	echo "Service:$(SERVICE)" > VERSION
	echo "Tag:$(TAG_VERSION)" >> VERSION

	if [ "$(PLATFORM)" == "centos" ]; then \
	    git checkout version.h;sed -i "s/BATVERSION/$(BAT_VERSION)/g" version.h;\
		cd build/x86_64; cmake .; make -j8; \
        mv xbat ../../; \
        strip ../../xbat; \
	else \
		git checkout version.h;sed -i "s/BATVERSION/$(BAT_VERSION)/g" version.h;\
		cd build/armv7; cmake -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=./toolchain.cmake .; make -j8; \
        mv xbat ../../; \
        arm-poky-linux-gnueabi-strip ../../xbat; \
	fi; \
	echo "$(shell pwd)"
	rm -rf dist
	mkdir -p dist/xbat
	cp -rf www dist/xbat
	cp -rf config dist/xbat
	rm -rf dist/xbat/config/config
	cp -rf script dist/xbat
	cp -rf xbat dist/xbat
	cp -rf xbatConsole dist/xbat
	if [ "$(PLATFORM)" == "centos" ]; then \
	    cd dist/xbat/config/global/;rm -rf XbusConfig.json;mv XbusConfig_x86.json XbusConfig.json;\
	else \
		cd dist/xbat/config/global/;rm -rf XbusConfig.json;mv XbusConfig_armv7l.json XbusConfig.json;\
	fi; \

	##打包模块
	rm -f $(PACKAGE_NAME).tgz $(PACKAGE_NAME).md5
	$(if $(filter release,$(PACKAGE_MODEL)), tar -zcf $(PACKAGE_NAME).tgz $(PACKAGE_FILES),)
	@echo "Output package $(PACKAGE_NAME).tgz Success"
	echo "Time:`date +%s`" > $(PACKAGE_NAME).md5
	echo "MD5:`md5sum $(PACKAGE_NAME).tgz | awk -F ' ' '{print $$1}'`" >> $(PACKAGE_NAME).md5
	@echo "Output MD5 $(PACKAGE_NAME).md5 Success"

deploy_env backup upgrade: TAG_VERSION := $(shell if [ -f 'VERSION' ]; then cat VERSION | grep 'Tag' | awk -F ':' '{print $$2}'; fi)
upgrade: DB_VERSION := $(shell if [ -f '$(BACKUP_PATH)/DBVERSION' ]; then cat $(BACKUP_PATH)/DBVERSION | grep 'DBVersion' | awk -F ':' '{print $$2}'; fi)
restore upgrade: BACKUP_MODE := $(shell if [ -f '$(BACKUP_PATH)/DBVERSION' ]; then cat $(BACKUP_PATH)/DBVERSION | grep 'BackupMode' | awk -F ':' '{print $$2}'; fi)

deploy_env:
	##测试部署环境参数
	$(if $(SERVICE),     @echo "'SERVICE' parameter is legal，value is '$(SERVICE)'",          @echo "'SERVICE' parameter is illegal" && exit 1)
	$(if $(TAG_VERSION), @echo "'TAG_VERSION' parameter is legal，value is '$(TAG_VERSION)'",  @echo "'TAG_VERSION' parameter is illegal" && exit 1)
	$(if $(INSTALL_PATH),@echo "'INSTALL_PATH' parameter is legal，value is '$(INSTALL_PATH)'",@echo "'INSTALL_PATH' parameter is illegal" && exit 1)
	$(if $(filter $(SERVICE_PRODUCT_NAME),$(subst $(SPACE),,$(PRODUCT_NAME))),@echo "'PRODUCT_NAME' parameter is legal，value is $(PRODUCT_NAME)",@echo "'PRODUCT_NAME' parameter is illegal" && exit 1)
	$(if $(filter $(SERVICE_PLATFORM),$(subst $(SPACE),,$(PLATFORM))),@echo "'PLATFORM' parameter is legal，value is $(PLATFORM)",@echo "'PLATFORM' parameter is illegal" && exit 1)
	$(if $(filter $(SERVICE_HARDWARE),$(subst $(SPACE),,$(HARDWARE))),@echo "'HARDWARE' parameter is legal，value is $(HARDWARE)",@echo "'HARDWARE' parameter is illegal" && exit 1)

dbinit:
	##数据库初始化

install: deploy_env
	##安装服务相关配置
	mkdir -p $(INSTALL_PATH)
	rm -rf $(INSTALL_PATH)/*
	mv dist $(INSTALL_PATH)/
	cd $(INSTALL_PATH); mv dist app;
	ln -sf $(INSTALL_PATH) /xbrother_xbat

	##安装服务monit配置
	cp -rf $(INSTALL_PATH)/app/script/$(SERVICE).xbrother /etc/monit.d/$(SERVICE).xbrother
	#$(call env_exchange,/etc/monit.d/$(SERVICE).xbrother)
	#@while [ `monit summary | grep xacquisition | wc -l` -eq 1 -a `monit summary | grep xacquisition | grep 'Not monitored' | wc -l` -eq 0 ]; do /usr/bin/monit stop xacquisition > /dev/null 2>&1;rm -f /etc/monit.d/xacquisition.xbrother > /dev/null 2>&1;rm -f /etc/confd/conf.d/xacquisition.toml > /dev/null 2>&1;rm -f /etc/confd/templates/xacquisition.yaml.tmpl > /dev/null 2>&1;/usr/bin/monit reload > /dev/null 2>&1; sleep 2s; done

	##启动相关服务进程
	@-/usr/bin/monit > /dev/null 2>&1
	#@while [ `monit summary | grep -w $(SERVICE) | wc -l` -eq 0 ]; do /usr/bin/monit > /dev/null 2>&1; /usr/bin/monit reload > /dev/null 2>&1; sleep 0.2; done
	-/usr/bin/monit start $(SERVICE)

uninstall: deploy_env
	##停止相关服务进程
	@-/usr/bin/monit > /dev/null 2>&1
	/usr/bin/monit stop $(SERVICE)
	##卸载服务monit配置
	rm -f /etc/monit.d/$(SERVICE).xbrother
	@-/usr/bin/monit reload > /dev/null 2>&1
	##卸载模板文件
	#rm -f /etc/confd/conf.d/$(SERVICE).toml
	##卸载服务相关配置
	rm -rf $(INSTALL_PATH)/*

tests:
	##测试服务相关状态
	if [ `monit summary | grep $(SERVICE) | grep 'OK' | wc -l` -eq 0 ]; then echo "Service Monitor Status Error"; exit 1; fi

backup_list:
	@echo "{}"

backup:
	##模块数据备份

clean:
	cd build/arm; rm -rf CMakeCache.txt CMakeFiles Makefile cmake_install.cmake xbat
	cd build/x86_64; rm -rf CMakeCache.txt CMakeFiles Makefile cmake_install.cmake xbat
	cd build/armv7; rm -rf CMakeCache.txt CMakeFiles Makefile cmake_install.cmake xbat
	rm xbat

restore:
	##模块数据还原

upgrade:
	##获取etc/upgrade升级版本列表
	##运行DB_VERSION到TAG_VERSION之间及TAG_VERSION的升级Makefile
	@for item in `ls etc/upgrade/ | grep -E '^[[:digit:]]*(\.[[:digit:]]*){2,3}' | sort -V`; do \
	if [ `echo "$$item $(DB_VERSION)" | tr " " "\n" | sort -rV | head -n 1` == "$$item" \
	-a `echo "$$item $(TAG_VERSION)" | tr " " "\n" | sort -rV | head -n 1` == "$(TAG_VERSION)" \
	-a "$$item" != "$(DB_VERSION)" ]; then \
	echo $$item; \
	$(MAKE) --file etc/upgrade/$$item/Makefile -e BACKUP_MODE=$(BACKUP_MODE); \
	fi; \
	done
