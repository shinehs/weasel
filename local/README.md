# 0.18.0 本地修订

基于 rime/weasel 的 4a21139c6cbd7157da36e404369e9ab596b931e6。更新服务端、两种架构的 TSF 客户端和配置工具，沿用官方 0.18.0 的 Rime 1.18.0 及协议。使用官方 1.18.0 的 rime_api.h、rime_levers_api.h 和原机 rime.dll 的导入库，勿用仓库旧子模块直接替换运行时。

## 构建与验证

- F:\Weasel 下运行 local\build-local.ps1。依赖为本机 VS 2022 Build Tools 14.44、同版 ATL（deps\atl）、Boost 1.84.0 的 x64 和 x86 静态库、已生成的 weasel.props、build\rc\afxres.h 以及 lib64\rime.lib。
- test\TestPipeAccept.cpp 覆盖先连、后连和提前断开。test\TestPipeTimeout.cpp 使用测试命名管道，验证无读取、无回复、重连、有正文与无正文。test\TestLocalIPC.cpp 连接当前服务，创建独立会话，测试后取消组合，不上屏。
- test\TestLocalRank.cpp 用官方 Rime C API 测试。只允许使用含 .test-only 的临时用户目录。learn 会写入合成的测试选词，不得用于真实目录。
- Windows 正在运行的进程仍可能使用原组件。系统部署用同版本自带的 WeaselSetup.exe /s，先备份。协议格式不变。

## 朙月拼音·简化字

仅对前 32 个原始候选中的完整拼音词条做稳定降序排列。使用 Rime 现有 commit_count，次数相同时保留引擎原序。系统词条、用户词条参与，日期、时间和部分匹配位置保留，最后由 uniquifier 去重。自定义脚本由 luna_pinyin.custom.yaml 继承。
词表来自 https://github.com/iDvel/rime-ice/tree/a324536f15d62f0f46315c4ee93f58d01d294342/cn_dicts 的 base.dict.yaml 和 ext.dict.yaml。原始词表和授权在 deps\lexicon 中。部署时仅将 name 改为 local_ice_base / local_ice_ext，分别保存为对应的 .dict.yaml；另加载本目录内的配置、补充技术词和 Lua 过滤器。个人词库不在仓库内。

## 拾色 · 16 款候选框配色

[查看 16 款候选框截图对照](shine_preview.png) ｜ [横排配色示意图](shine_themes.png) ｜ [下载主题配置](shine_themes.yaml)

这组原创配色参考了[搜狗皮肤商店](https://pinyin.sogou.com/skins/)的简约、风景和酷炫分类。在小狼毫 0.18.0 的原生配色列表中按编号排列，适用于横排和竖排。对照图截自配置工具的实时预览，候选框实际宽度随字体、字号和候选内容变化。

| 系列 | 配色 |
| --- | --- |
| 简约 | 01 霜白、02 铅墨、03 燕麦拿铁、04 雾港 |
| 自然 | 05 竹影、06 雨过天青、07 墨荷、08 落日沙丘 |
| 柔彩 | 09 樱花汽水、10 紫藤信笺、11 柠檬海盐、12 白桃乌龙 |
| 深色 | 13 深海鲸落、14 极光夜航、15 星轨、16 黑金余烬 |

**切换**　打开「【小狼毫】输入法设定」，确认当前方案，再到「界面风格设定」左上角的配色下拉框选择「拾色」。窗口顶部的「候选框预览」会立即更新。选择右侧「暗色主题」可单独预览夜间配色。竖排或超出预览区的候选框会按比例缩小，全屏布局仅展示候选框。点「确定」保存，点「取消」放弃本页修改。

**在新机器安装**　备份用户目录里的 `weasel.custom.yaml`，将 `shine_themes.yaml` 复制到同一目录。把下面两行合入现有的 `patch:` 下，保留其他键。已有 `preset_color_schemes/+` 时需合并映射，避免重复键。

```yaml
  "preset_color_schemes/+":
    __include: shine_themes:/schemes
```

执行「【小狼毫】重新部署」。若要移除，先把浅色和深色方案都切回原有配色，再移除上述引用和主题文件，重新部署。

**验证**　`test/TestThemes.cpp` 使用 Rime 的 levers 接口枚举配色，并用界面预览所用的 `LoadWeaselUIStyle` 检查每款的 14 个色值。参数依次为共享数据目录、带 `.test-only` 标记及上述配置的临时目录、可选的要保存的配色 ID。请勿在真实用户目录运行测试。
