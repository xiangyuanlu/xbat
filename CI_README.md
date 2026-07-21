# xbat CI 构建说明

本文说明 xbat ARM 自动构建的触发条件、工具链来源、缓存和产物。

## 1. 触发条件

CI 只在向 xbat 仓库推送 Git Tag 时触发。普通分支 push 不触发构建。

建议在 `V3.1` 最新提交上创建 Tag：

```bash
git fetch origin V3.1 --tags
git tag -a XBM_V300R002C00B060 origin/V3.1 -m "XBM_V300R002C00B060"
git push origin XBM_V300R002C00B060
```

Tag 必须指向包含当前 CI 文件的提交。Tag 名只允许字母、数字、点、下划线、
加号和减号。

## 2. 构建命令与版本

CI 执行仓库根目录下的：

```bash
./build-ARM.sh
```

CI 环境中，脚本使用 `CI_COMMIT_TAG` 作为包版本。以上示例会生成：

```text
dist/ARM-XBM_V300R002C00B060_XBAT.tgz
dist/ARM-XBM_V300R002C00B060_XBAT.md5
```

手工执行 `./build-ARM.sh` 时，脚本使用当前提交对应的 Git Tag；当前提交没有
精确 Tag 时，保持原有行为，使用最近的 Tag。

## 3. 工具链来源

CI 使用与开发环境 `/usr/local/sdk-xbm` 对应的 SDK 归档：

```text
http://pub.yanfa.xbrother.com/develop/compiler_tool/cpp/sdk-xbm.tgz
SHA256: b3cb231df17eedf1eb177b45cdfa304a7db90913aff5aa9e89a74c005d51b880
```

该归档已经确认包含：

```text
arm-linux-gcc
arm-linux-g++
arm-linux-strip
pkg-config
```

CI 在正式编译前会执行最小 ARM 程序编译、链接和 strip 测试。

旧链接器在较旧 Runner 上可能缺少 glibc 2.27，因此 CI 同时准备经过校验的
glibc 运行环境。CMake 也使用固定版本，避免 Runner 系统版本差异。

## 4. 工具链缓存

Runner 优先使用：

```text
/opt/xbat-ci-toolchains
```

目录不可写时使用 GitLab 项目缓存：

```text
.ci-cache/toolchains
```

缓存存在且校验通过时不会重复下载。缓存丢失、归档损坏或 SHA256 不一致时会
自动重新下载并解压。

## 5. arm-linux-strip

`build-ARM.sh` 在打包前必须成功执行 `arm-linux-strip`。CI 通过
`ARM_STRIP` 显式传入 SDK 中的绝对路径，并在构建前执行 `--version` 和最小
文件 strip 测试。找不到或无法执行 strip 时，Job 立即失败，不会生成未裁剪包。

SDK 中的 `dump_syms` 是 ARM 目标程序，不能在 x86 Runner 上直接运行。因此
符号文件只在 Runner 安装了可运行的宿主机 `dump_syms` 时生成；它不影响 xbat
安装包内容。

## 6. CI 产物

Job 保存一周：

```text
dist/*.tgz
dist/*.md5
ci-output/xbat/
```

主要报告：

- `toolchain.txt`：SDK、编译器、strip、链接器和 CMake 校验结果。
- `build-info.txt`：Tag、提交和实际工具路径。
- `build.log`：完整构建日志。
- `artifacts.txt`：产物大小、SHA256 和 ARM 文件类型。

CI 会执行 MD5 校验；包名、MD5 或 ARM 二进制不符合预期时 Job 失败。
