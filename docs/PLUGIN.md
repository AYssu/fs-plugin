# 读写插件 ABI v1

导出 C 符号 `memtool::MemoryReader *create_memory_reader()`，返回插件管理的静态实例。必须按 `include/memory_reader.h` 原顺序实现所有虚方法，禁止调整签名或新增虚方法；新能力应另设 API 版本。

实例由调用方串行使用：factory → init(PID) → read/write/check_pages → close。调用方不 delete 实例，卸载 SO 前必须停止请求。init 失败、部分读取、读写失败均返回 false，errno 说明原因，不能把未初始化或部分数据标记为成功。close 必须可重复执行，重置 PID 和资源。

`check_pages` 不支持时返回 nullptr 并设 ENOTSUP，不能伪造“已驻留”。支持时返回 `new size_t[]`，由调用方 delete[]；返回位数和页步长须与对应宿主约定一致。默认 Demo 不提供独立页驻留查询。读写地址使用 uintptr_t，不经 double；地址标签和缺页策略仍由 SGG / FS 桥按现有配置处理。

Demo 使用 FastScan 公开 prctl 客户端，init 先握手确认 KPM 可用，再设置 PID；三种读取路径明确选择，任意失败不切换后端。公开 SDK 来源：FastScan KPM 5.0.211650，`kernel/vendor/` 保留原协议常量、结构体和 SPDX。

SO 使用 NDK 编译为 64 位 Android ELF，`-fno-rtti -fno-exceptions -static-libstdc++`；导出的 factory 必须可通过 dlsym 找到。不要在构造函数中发起网络、加载其他代码或创建长期后台线程。插件拥有 Root 进程权限，只安装可信来源。

SGG 下载后校验大小、SHA-256 与 ELF 架构，保存在应用私有版本目录；启用时在独立 Root 子进程检查 factory，不在 UI 进程 dlopen；修改读写方式复用现有配置、重启确认和失败回滚。已有外部 SO 绝对路径配置继续兼容，原配置文件中的 kernel 为内部兼容标识，页面显示“插件”。

## 仅保存文件的插件

目录可将插件标记为 `saveOnly: true`，用于 RT Hook 这类需要用户按设备内核说明手动安装的驱动包。此类插件只允许 SGG 下载、校验并通过系统文件选择器保存，不进入读写插件目录，不参与“应用插件”、KPM 一键安装或自动卸载。
