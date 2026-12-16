# M-Film 0.2.7 中文实验版 R4.4 · Canon EOS 6D Mark II 1.1.1

这是针对 Canon EOS 6D Mark II、Canon 原厂固件 1.1.1 的 M-Film 0.2.7 中文实验版 R4.4，用于在现有 6D2 魔灯实验卡上复测。源码基准是带垃圾桶 SVG 图标的版本（`ml-dev/filmos/fos_trash.h`）。

## 本轮目标
- 解决样片和成片之间的黑闪。
- 保持中文触控界面和换卷滑动。
- 减少胶卷分类切换的横向断层和变暗幅度。
- 在真机复测界面切换、回放、写卡和关机。

## 源码范围
- `ml-dev/fork/src/filmroll.c`
- `ml-dev/filmos/fos_ui.c`
- `ml-dev/filmos/fos_pages.c`
- `ml-dev/filmos/fos_shelf.c`
- `ml-dev/filmos/fos_dark.c`
- `ml-dev/filmos/fos_hud.c`
- `ml-dev/filmos/fos_gfx.c`
- `ml-dev/filmos/fos_zh.h`
- `ml-dev/filmos/fos_trash.h`
- `platform/6D2.111`
- `ml-dev/cameras.txt`

## 验证边界
- ARM 模块对原卡 1,301 个导出符号完成重定位，98 个依赖，缺失与冲突均为 0。
- 14 组回放合计 1,593 帧；6 组场景抽取 809 帧验证锁前旧画面不变、取得锁时暂存画面完整、合成时新画面完整。
- 34 个界面场景和 100 项卡测试通过 ASan / UBSan。
- 100 次拨轮、22 组触摸事件和 13 组导航通过模拟验证。
- 真机视频由本分支内的消音片段提供：
  - `verification/6D2-R4.4-real-device-muted.mp4`：中文胶卷库真机画面；原始音轨已移除。
  - `verification/6D2-R4.4-settings-muted.mp4`：设置 / 暗房真机画面；原始音轨已移除。
  - `verification/验证记录.md` 记录 R4.4 的离线和模拟验证；真机画面以上方两段消音视频为准。

## 使用边界
- 只适用于 Canon EOS 6D Mark II，且 Canon 原厂固件必须为 1.1.1。
- 只用于已经在跑 M-Film 的 6D2 实验卡。
- 不要用于空卡、5D3、6D 一代或不同版本的魔灯。
- 建议避开重要拍摄。

## 复测步骤
1. 备份重要照片。
2. 关机并等写卡灯熄灭，再把原卡插入 Mac。
3. 双击「双击更新6D2原卡.command」，等待读回一致并安全弹出。
4. 关机插卡后正常开机。
5. 打开胶卷页，按 PLAY 看样片，连续转动拨轮，按 PLAY 返回。
6. 上下切换分类，左右换卷，观察是否还有黑闪、横向断层或佳能参数栏短暂露出。
