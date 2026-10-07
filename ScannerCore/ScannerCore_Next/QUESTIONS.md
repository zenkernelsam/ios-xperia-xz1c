# QUESTIONS.md — 原版行为存疑/不可移植记录

## Q1: FlounderArtifactClassificator 无法转换为 TFLite（已定论）

**发现** (2026-10-07, audit 修复期间):

`FlounderArtifactClassificator.mlmodelc` 的 metadata.json 声明模型类型为
`MLModelType_imageClassifier` = `visionFeaturePrint + glmClassifier`。

- 特征提取器是 Apple 系统内置的 **VisionFeaturePrint (ScenePrint)**，
  权重随 iOS 系统分发，**不随 App 打包**。
- mlmodelc 内只有 `model1/coremldata.bin` (16KB) — 仅是 GLM 逻辑回归头，
  没有任何卷积网络权重可供 espresso2tflite.py 转换。

**结论**: 该模型架构上不可移植到 TFLite/Android。

**替代实现** (`native/planarize.cpp` 质检门):

位移场水平斜率门 `|d(dW)/dx| > 0.35 → reject`。
相邻条带位移差过大 ⇒ remap 时相邻列采样重叠源行 ⇒ 输出必含
重影/折叠伪影 — 正是原分类器要拦的结果类型。

**若要进一步逼近原版**: 可训练一个小型伪影分类 TFLite
(输入展平结果 299², 标签=有无重影), 或用 LaMa 同款链路评估。
需要真机采集正负样本集，暂记为 backlog。
