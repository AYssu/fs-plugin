# 在线插件源

默认入口：`https://raw.githubusercontent.com/AYssu/fs-plugin/main/catalog/index.json`。

采用“公开目录仓库 + 版本 Release 附件”：目录与安装包分开维护，每条插件具有唯一 id、展示名、作者、版本、版本码、最低宿主版本和读写接口版本。variants 描述普通/Safe/Fast 等选项；每个架构产物都列出 HTTPS 地址、字节数和 SHA-256。目前提供 FastScan 内核读写插件、RT Hook 读写库（hookioctl 最新版）及 RT Hook 1.2 驱动包，均面向 ARM64。

安装只从清单声明的 GitHub HTTPS 地址获取 SO；saveOnly 驱动包仅通过系统文件选择器保存原始文件，不执行或解压，不执行仓库脚本，不支持任意 ZIP 解压。目录最多1MiB/100插件，SO最多4MiB，仅保存的驱动包最多32MiB，下载有超时和跳转上限；安装失败保留原读写方式。TLS/摘要校验提供传输与内容一致性，不替代对插件作者和源仓库的信任。

贡献流程：Fork → 新增独立插件源码、使用说明与可重复构建入口 → 创建自己的 Release → 提交清单 PR → 维护者核对。不要修改其他插件 id、覆盖历史 Release 产物、提交设备日志或凭据。更新使用递增 versionCode 和新版本附件，不复用旧地址替换字节。ABI v1 不接收 Java、Lua、Dex 或 shell 命令。

生成本内核插件清单：先 `bash scripts/build.sh`，再将 dist 下三个 SO 作为 kernel-v1.0.0 Release 附件上传。清单由 scripts/make_catalog.py 从实际产物生成。
