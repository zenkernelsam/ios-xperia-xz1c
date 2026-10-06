# ScannerCore-Next 架构

> 蓝图来源：`../analysis/01-07*.md`（算法）+ `../analysis/ui/00-09*.md`（UI）。
> 本文件记录移植架构决策。

## 平台能力分层（核心约束）

```
┌─────────────────────────────────────────────────────┐
│  Flutter UI (分析文档 01-09 复刻)                    │
├─────────────────────────────────────────────────────┤
│  Dart 编排层 — StepOperation 契约 DAG + 数据总线      │
│  StageAccelerator 抽象: 平台可注册加速器覆盖任一阶段   │
├──────────────┬──────────────────┬────────────────────┤
│ Android 便携  │ iOS              │ HarmonyOS(满血对位) │
│ C++ NEON 核心│ C++核心 + Vision │ C++核心 + 全系统API │
│  (无厂商API) │ + CoreImage+ML   │  NNRt/AIKit/ImageKit│
└──────────────┴──────────────────┴────────────────────┘
```

**原则**

- **Android = 便携保底**：碎片化平台，不依赖任何厂商独家 API。所有阶段由
  `scanner_core_engine`（C++17/NEON，FFI）完成。相机经 CameraX（`camera` 插件）。
- **HarmonyOS = 满血对位 Apple**：OHOS 提供对标 Apple 的系统能力，逐步接管：
  - `NNRt/HiAI` ↔ CoreML（unetBest / linknetTversky / LaMa_Fourier /
    FlounderArtifactClassificator / alphadoc / border_heatmap_v2 权重
    可从 `.mlmodelc` 提取转 NNRT 模型）
  - `AI Engine`（矩形/文档检测）↔ VNDetectRectanglesRequest
  - `Image Kit/AGP` ↔ Core Image / Metal kernels
  - `Camera Kit` ↔ AVFoundation
- **iOS**：C++ 核心可原样编译；进阶可按原版路径直接调 Vision/CoreImage/CoreML
  （毕竟原版就是这些 API，等同"原生复刻"）。
- **同一源码**：`packages/scanner_core_engine/native/*.cpp` 三个平台共用，
  Android 经 CMake externalNativeBuild 编 `libscanner_core_engine.so`；
  OHOS 经 ohos C API/NDK；iOS 经 xcframework/静态链接。

## 引擎 ↔ 原版流水线对位

| 引擎函数 | 原版对位 | 文档 |
|---|---|---|
| `sc_detect_document_quad` | detectEdges + Hough + VNRectangle | 02 |
| `sc_snap_quad_to_edges` | HoughTransformDetector snapping | 02 |
| `sc_quad_warp` | ip2 quadWarp / CIPerspectiveCorrection + NEON 兜底 | 03 |
| `sc_planarize` | DocumentPlanarizer/Flounder（v1 统计分） | 03 |
| `sc_shadow_remove` | YCbCr 阴影去除 blend=0.9 | 05 |
| `sc_enhance` | 分派表: photo五档增益 / color链 / Tilex 灰度黑白 | 05 |
| `sc_noise_crop` | applyNoiseCroppAlgo (150/50/0.005/30) | 07 |
| Dart `pdf_writer` | PDF 逐页渲染循环 | 06 |
| Dart `jpeg` | JPEG 导出 | 06 |

## 目录

```
ScannerCore_Next/
  android/app/src/main/cpp/CMakeLists.txt   → 编译 packages/…/native
  packages/scanner_core_engine/
    native/*.cpp       引擎 C++ (六阶段)
    lib/               Dart FFI 绑定 + 公共 API
  lib/
    pipeline/          StepOperation 契约编排 (DAG+数据总线+回退)
    screens/           UI 屏 (按 ui/ 文档)
    models/            文档/页数据模型
    services/          存储/导出/加速注册表
```

## 阶段状态

- [x] 引擎 C++ 六阶段 v1（检测/矫正/阴影/增强/噪边/展平）
- [ ] Dart 编排层 DAG
- [ ] 相机取景 + 实时边框
- [ ] 页面编辑（亮度/对比/色彩模式）
- [ ] JPEG/PDF 导出
- [ ] StageAccelerator 注册表 + OHOS 加速器接入点
