# 0.18.0 本地修订

基于 rime/weasel 的 4a21139c6cbd7157da36e404369e9ab596b931e6。只更新服务端及两种架构的 TSF 客户端，沿用官方 0.18.0 的 Rime 1.18.0、配置工具及协议。使用官方 1.18.0 的 rime_api.h 和原机 rime.dll 的导入库，勿用仓库旧子模块直接替换运行时。

## 构建与验证

- F:\Weasel 下运行 local\build-local.ps1。依赖为本机 VS 2022 Build Tools 14.44、同版 ATL（deps\atl）、Boost 1.84.0 的 x64 和 x86 静态库、已生成的 weasel.props、build\rc\afxres.h 以及 lib64\rime.lib。
- test\TestPipeAccept.cpp 覆盖先连、后连和提前断开。test\TestPipeTimeout.cpp 使用测试命名管道，验证无读取、无回复、重连、有正文与无正文。test\TestLocalIPC.cpp 连接当前服务，创建独立会话，测试后取消组合，不上屏。
- test\TestLocalRank.cpp 用官方 Rime C API 测试。只允许使用含 .test-only 的临时用户目录。learn 会写入合成的测试选词，不得用于真实目录。
- Windows 正在运行的进程仍可能使用原组件。系统部署用同版本自带的 WeaselSetup.exe /s，先备份。协议格式不变。

## 朙月拼音·简化字

仅对前 32 个原始候选中的完整拼音词条做稳定降序排列。使用 Rime 现有 commit_count，次数相同时保留引擎原序。系统词条、用户词条参与，日期、时间和部分匹配位置保留，最后由 uniquifier 去重。自定义脚本由 luna_pinyin.custom.yaml 继承。
词表来自 https://github.com/iDvel/rime-ice/tree/a324536f15d62f0f46315c4ee93f58d01d294342/cn_dicts 的 base.dict.yaml 和 ext.dict.yaml。原始词表和授权在 deps\lexicon 中。部署时仅将 name 改为 local_ice_base / local_ice_ext，分别保存为对应的 .dict.yaml；另加载本目录内的配置、补充技术词和 Lua 过滤器。个人词库不在仓库内。
