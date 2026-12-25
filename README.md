# FS Plugin

FastScan / SGG 的读写插件成品分发。这里提供可使用的成品，不提供插件源码、SDK 或开发示例。

## 插件

| 插件 | 读写方式 | 配套驱动 | 说明 |
| --- | --- | --- | --- |
| fastscan 内核模块 | 普通 / Safe / Fast | FastScan KPM 模块 | 最低支持 KernelPatch 0.13.3，按设备内核安装兼容模块 |
| RT Hook | 内核 | RT-hook_hook1.2优化兼容.zip | 最新版，采用 hookioctl，推荐使用 |
| dit | 内核 | dit驱动(138).zip | ditPro KPM / dits KO |
| TwT | 内核 | TwT-Driver.zip | 配套 1.57 加载器 |
| Paradise | 内核 | Paradise-Driver.zip | Paradise 配套加载器 |
| kma 内核模块 | 内核 | KMA-Driver.zip（KPM） | 仅适配 6.12.619、ARM64、4 KiB 页；不提供 Safe、Fast |

每套成品包都包含自己的读写 SO、配套驱动和使用说明，文件不会混用。除 FastScan KPM 外，配套驱动均只保存到本地，按设备内核说明手动安装。加载器保留原始文件，放在对应的驱动 ZIP 内；软件不会自动运行它们。

在线目录已下架旧版 RT Hook Pro 和 Kairos（时光驱动）。历史成品包保留归档，已安装的插件不会自动卸载。

## 安装使用

1. 打开软件的 **插件 → 在线下载**，选择插件并安装，软件会获取完整成品包，读写 SO 和配套驱动一起保存在插件内。
2. 安装成功后返回已安装列表，进入插件的 **设置**。点击 **保存驱动 ZIP**，使用系统文件选择器导出插件内的原文件，无需再次下载；FastScan KPM 使用对应的模块安装入口。
3. 安装适合设备的配套驱动后，点击 **应用插件**，按提示重启生效。

需 ARM64、Root 和兼容驱动。安装插件不会自动切换当前读写方式；不兼容时不会静默使用其他后端。

## 成品下载

完整成品包见 [最新发布](https://github.com/AYssu/fs-plugin/releases/latest)，也可在 [packages](packages) 下载留存：

- **FastScan-KPM**：三种读写 SO + KPM 模块。
- **RT-Hook**：最新版读写 SO + 1.2 配套 ZIP。
- **dit / TwT / Paradise**：各自的读写 SO + 配套驱动 ZIP。
- **KMA**：内核读写 SO + KMA 6.12.619 KPM。

上述插件提供 ARM64 读写接口，不提供触摸、陀螺仪或其他驱动扩展能力。驱动是否可加载、能否读写，以设备内核和实际测试为准。

软件内直接在线安装；这些 ZIP 是完整成品归档，不是 Android APK。

[在线目录](catalog/index.json) 用于软件获取插件版本、文件及配套关系；[成品清单](plugins) 列明每套包内的文件。
