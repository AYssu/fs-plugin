# FS Plugin

Sea GameGuardian 的读写插件接口、内核插件 Demo 和在线目录。SGG 设置中的“插件”读取方式与内置 FS 共用同一实例接口；下载不会自动启用或加载 KPM。

## 使用

1. 在 SGG 的“插件”页刷新在线目录，安装 FastScan 内核插件。
2. 设备需为 ARM64，已具备 Root 并加载兼容的 FastScan KPM；KPM 请从 [FastScan 发布页](https://github.com/AYssu/fast-scan/releases) 获取。
3. 停止悬浮服务，在“设置 → 读写方式”或插件卡片选择普通、Safe、Fast 后启用。
4. SGG 检查库并按原流程重启，成功后生效；失败保留原配置，不自动回退其他读写方式。

本仓库提供用户空间读写插件及仅供手动安装的配套驱动包。在线目录不会执行驱动包中的脚本，下载不代表兼容全部机型。

## 在线插件

| 插件 | 操作 | 条件 |
| --- | --- | --- |
| FastScan 内核 | 安装后选择普通 / Safe / Fast 并应用 | 需兼容 FastScan KPM |
| RT Hook hookioctl | 安装 `libnb9.so` 后应用，读取方式为“内核” | 需兼容 RT Hook 驱动 |
| RT Hook 1.2 | 保存原始 ZIP 文件 | 根据设备内核手动选择安装，不调用 KPM 安装 |

`libnb9.so` 和 RT Hook 1.2 为维护者提供的原始产物，未改写二进制；目录记录实际文件大小和 SHA-256。兼容性以设备测试为准。

## 目录

- `include/memory_reader.h`：插件 ABI v1，保持 SGG / FS 现有 C++ 虚表顺序。
- `kernel/src/kernel_reader.cpp`：内核 Demo，普通/Safe/Fast 编译为三个 SO。
- `kernel/vendor/`：FastScan 公开客户端接口头，保留原 SPDX。
- `catalog/index.json`：在线目录，只包含元数据、下载地址、文件大小和 SHA-256。
- `docs/PLUGIN.md`：接口、生命周期与接入说明。
- `docs/CATALOG.md`：在线源与贡献方式。

设置 `ANDROID_NDK_HOME` 后运行 `bash scripts/build.sh`，生成 ARM64 SO 和清单。最低 Android API 23，16 KiB ELF 页对齐，不依赖外部 libc++_shared.so。发布包位于 GitHub Release `kernel-v1.0.0`。

后续插件先提交 Pull Request，经人工核对源码、ABI、架构、依赖、产物摘要及文档后进入清单。目录维护和 SGG 应用源码独立。
