# M-Film 0.2.7 R4.4 · 简体中文包

这是基于 R4.4 源码的 M-Film 0.2.7 中文界面改动。源码基准是带垃圾桶 SVG 图标的版本（`ml-dev/filmos/fos_trash.h`）。

## 覆盖范围
- 界面文案：胶卷库、暗房、样片、成片、设置、错误提示
- 简体中文点阵：来自 Noto Sans SC
- 西文字体：Barlow，SIL Open Font License 1.1
- 中文字体许可：Noto Sans SC，SIL Open Font License 1.1，见 `ml-dev/filmos/fonts/OFL-ZH.txt`

## 支持机型与固件
- Canon EOS 5D Mark III；Canon 原厂固件 1.1.3。
- Canon EOS 6D Mark II；Canon 原厂固件 1.1.1。
- M-Film 版本 0.2.7；R4.4 源码基准。

## 构建
```bash
bash ml-dev/build_zh.sh 5D3.113
```

6D Mark II 需要先添加本分支提供的 `platform/6D2.111` 平台，再构建：
```bash
ML_SRC=/path/to/6d2-magiclantern_simplified bash ml-dev/build_zh.sh 6D2.111
```

## 使用边界
- 5D3 包只适用于 Canon EOS 5D Mark III，且 Canon 原厂固件必须为 1.1.3。
- 6D2 包只适用于 Canon EOS 6D Mark II，且 Canon 原厂固件必须为 1.1.1。
- 不要跨机型或用于其他固件版本；这是社区实验版，建议避开重要拍摄。

## 验证
- Canon EOS 5D Mark III 1.1.3 已真机启动并进入中文界面。
- Canon EOS 6D Mark II 1.1.1 使用同一 R4.4 源码基准，真机验证见独立的 6D2 真机实测 PR。
- 中文界面包含垃圾桶 SVG 图标（`ml-dev/filmos/fos_trash.h`）。
- 简体中文点阵来自 Noto Sans SC；西文字体 Barlow 使用 SIL Open Font License 1.1。
- M-Film 版本 0.2.7

## 构建
```bash
bash ml-dev/build_zh.sh 5D3.113
```

## 使用边界
- 只适用于 Canon EOS 5D Mark III，且 Canon 原厂固件必须为 1.1.3。
- 不要用于 5D3 1.2.3、6D 一代、6D Mark II 或其他机型。
- 这是社区实验版，建议避开重要拍摄。

## 验证
- 已在 Canon EOS 5D Mark III 1.1.3 真机启动并进入中文界面。
- 真机画面见 PR 附带的消音视频。
