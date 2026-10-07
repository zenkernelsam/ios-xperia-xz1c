# ScannerCore-Next 离线验证记录

无真机期间的验证基线。全部结果由 WSL `Ubuntu-22.04` + GCC 11.4 桌面编译产出。

## 测试台构建

```bash
# WSL
cd packages/scanner_core_engine/native
g++ -O2 -std=c++17 scanner_core.cpp detect.cpp warp.cpp shadow.cpp \
    enhance.cpp noisecrop.cpp planarize.cpp testbench.cpp -o /tmp/scn_test/testbench
SC_DEBUG=1 /tmp/scn_test/testbench        # 产 PPM 到 /tmp/scn_test/
bash <(tr -d '\r' < conv.sh)              # PPM → PNG (零依赖编码器 ppm2png.c)
```

产物：`test_out/*.png`（已目检）。

## 合成测试集

| 输入 | 构造 |
|---|---|
| `00_photo` | 1280² 文档照片：梯形畸变 + 光照梯度阴影 + 噪边 + 纸纹理 |
| `10_curved` | 1240×1754 书页：文本行中央下弯 ~46px（sin 位移场） |

## 阶段结果（当前）

| 阶段 | 结果 |
|---|---|
| 边界检测 | conf=0.91，四角误差 <0.02 归一化（GT: .180/.141 → 检出 .181/.140） |
| 透视矫正 | 888×864，双线性，8px 对齐，支持 A4/Letter 页比吸附 |
| Flounder 展平 | 弯页 ✅ 接受并拉直（位移场二次拟合残差 4.4px < 阈值）；平页 ✅ 拒绝（尖刺残差 52 > 0.55·maxD） |
| 阴影去除 | 亮度网格背景场 ÷ + 0.9 混合，梯度消除 |
| Tilex 黑白 | 局部自适应阈值，文字干净、纸纹抑制良好 |
| 噪边裁剪 | 左缘裁 7px（噪边命中投影差分判定） |

## 门禁逻辑（planarize）

1. `maxD < 3px` → 位移过小，无需展平，回退 quad warp
2. `maxRes > max(5, maxD·0.55)` → 位移场对二次曲线拟合残差过大 = 尖刺伪场，拒绝
3. 其余接受 → 16 条位移场中值平滑² → 全分辨率双线性重采样

调试：`SC_DEBUG=1` 打印每条条带位移与打分（仅 testbench/开发，Release 无输出依赖）。

## 已知差距（vs Original）

- 检测仅 Otsu+Sobel/Hough 双通道，未移植 VNDetectRectangles 语义（原版置信阈值 0.28/0.5、hint 合并 ±0.075 已移植）
- 展平为启发式边线/质心场，非原版 Eigen 位移网格 + CoreML 质检
- 手指分割/LaMa 修补未实现（需 NN 运行时，留给鸿蒙 NNRt/Apple CoreML 层）
- 阴影去除在 RGB 亮度上做，原版为 YCbCr 亮度平面 + 2000px 半采样

## 真机清单（拿回手机后）

取景框跟踪 → 拍照 → 拖角吸附 → 彩色/灰度/黑白对比原版 → 弯书页展平 → 保存 → 导 PDF/JPEG → 分享。

## 2026-10-05 迭代轮次② (自动拍摄硬化 + 卡顿/横屏修复)

### 修复矩阵

| 症状 | 根因 | 修复 |
|---|---|---|
| 自动拍摄过早 (文档未全入画就拍) | 占位/贴边四边形置信度虚高 → suggestion==ok | 检测器: ≥2 角贴画框边→conf×0.5; 分析器: 角点距边<3.5%→frameDoc "将文档完全放入画面"; 凸性校验拒蝴蝶结; fresh 门控 (800ms 保持框仅供显示不武装倒计时) |
| App 卡顿/阻塞 | 12MP 解码+检测+流水线+编码全跑 UI isolate 同步 FFI | lib/pipeline/process_job.dart: Isolate.run 下沉全部重活 (orient/detect/snap/pipeline/reprocess), 主线程零 native 指针; 取景检测喂 480px 降采样 Y 平面 |
| 扫描结果横屏 | ①`_rotateForDisplay` 旋转逐角但未重排角序 → warp 把文档右上角映射到输出 TL ②EXIF 缺失时未转正 | 旋转后按 display 空间重排角序 (min x+y→element0); runOrientJob 兜底: EXIF 缺且图横置→按 sensorOrientation 转 90° |
| 内存泄漏 ~150MB/次 | 流水线中间图 (shadowFree/quadWrapped/processed) 从不释放 | ScanContext.releaseIntermediates: 跑完释放全部非返回 ScImage |
| 彩色过曝 | 背景场 ÷7 太粗 + 全局均值目标被文字拉低 | 按原版 ÷{1,2,3} 背景纹理级 (sub_100CE09DC v60 表) + p75 纸白目标 (peakColor 语义) + 增益钳 [0.5,2.2] |
| 白平衡偏差 | 全图灰世界被深色文字拉偏 | 亮部灰度世界 (luma>中位像素) + 增益钳 [0.8,1.25] ≈ adjustWB(mean,dominant) |
| 低对比检测盲区 | 强档 |Δ|>110 单阈值 | 第二档弱梯度扫描 thr=45 (同 5×5 极性一致性抗噪) + Otsu 前 3×3 中值预滤波 |
| 开镜即拍风险 | start() 立即武装 | initialDelay 武装延迟 (原版表 [0.5,2.5,0], 默认 0.5s) |

### 原版证据链 (本轮新挖)

- `enchanceImage:…withAlgorithm:colorMode:` @100118E88: algo==1→photo, ==2→document, 其它仅 b/c≠0 时 photo 处理
- `enchanceWithDocumentProcessing` @100119200: **colorMode==0 → ColorDocumentFilter.processCIImage (CIKernel 链); colorMode≠0 → Tilex 灰度 (statCache) + brightness/5, contrast/5**
- `ColorDocumentFilter.processCIImage:` → `sub_100CDE8BC`: **WhiteBalance → Enchance → UnsharpMask → Denoise** 链序
- EnchanceFilter @100CE09DC: MPSImageGaussianBlur σ=9 + Grayscale/Binarization/GrayPixel/AnalyzeImage/EstimateBackground/IlluminationCorrection kernel; 背景纹理 ÷{1,2,3}、分析纹理 ÷{2,5,7}
- metallib kernel 签名: `illumination_correction(in, bgSampled, infoBuffer, minColor, maxColor)`、`unsharpMask(in, contentTex, contentThr, whiteThr, peakColor)`、`adjustWB(float4,float4)`、`analyze_image → hist→otsu+white+peak`
- photo 模式增益表 xmmword_1031F7230 = [1.1,1.2,1.3,1.4] (与我实现一致)
- SPAutoCaptureManagerConfig: initialDelay 表 `dbl_1031F6E00` = [0.5, 2.5, 0] per captureMode

### 单元测试 (test/auto_capture_test.dart — 11 项全过)

- analyzer: 无框/正常/四向贴边/蝴蝶结/过小/过斜 → suggestion 全对
- manager: armed 前不启动 / 0.7s 连续 ok→fire / 中途丢框→复位 / <0.7s 抖动→不 fire

### 原生回归 (testbench)

- 正常合成文档: detect conf=0.70, 四角误差 <0.002
- **部分文档 (裁半): conf=0.20 <0.28 门限拒绝 — 不再误拍**
- 极端噪声 (逐像素±37, 对比~12): 正确拒绝 (conf=0.10) — 已知质量差距, 待真机标定弱档阈值

## 无人值守迭代 Round 2 — ColorDocumentFilter 内核参数 + 页尺寸吸附

### 原生移植 (本轮)

| 组件 | 原版证据 | 移植动作 |
|---|---|---|
| UnsharpMaskFilter | sub_100CE2240: MPSImageGaussianBlur σ=2, buffer=0x40000000(2.0), 降采样表 {max<1000:1, <2000:2, ≥2000:3}; kernel=`unsharpMask(in,contentTex,contentThr,whiteThr,peakColor)` | enhance.cpp unsharp(): luma ÷{1,2,3} → 5×5 bilateral (contentTex 语义: 保边基底) → bilinear 回升 → d=luma−bg → 内容门 (235 纸白梯度 + \|d\|≥6 噪阈) + halo 钳 ±20, amount 0.45 |
| DenoiseFilter | sub_100CDF7BC: OtsuThresholdKernel + MPSImageBox 15×15 + MPSImageAreaMin 5×5 + BilateralBackgroundFilterKernel, 同 ÷{1,2,3} 表 | denoise(): 逐通道降采样小图 → 5×5 双边 (σs=2 σr=28) → bilinear 回升 → 50% 混合 |
| convertImageToContrastGrayscale | sub_1000DF480: `vImageEndsInContrastStretch_Planar8(src,dst,10,10,0)` — 低/高各 10 像素计数裁剪 | 灰度链 Tilex 前: 256 直方图两端各跳 10 像素 → 线性拉伸 [0,255] |
| collectImageStat (Tilex) | sub_100DAAA14→DAA7B4: `vImageHistogramCalculation_Planar8` 256bin → stride-2 vadd 折叠 128bin → ×128/(w·h) 归一; DAAB6C: 19-tap `exp(i²/−18)`=σ3 高斯平滑 | 验证: 与现有移植一致 (sum=128 归一 + σ3) ✓ |
| pageSizeForDocumentSize | sub_100117838: PageSizes.plist 表逐一枚举 |pageAR/docAR−1\|<0.06 或倒数匹配, 无匹配→locale 回退 (US 612×792 / 非 US 598×843), (docW>docH)^(pageH>pageW) 交换保朝向, 极端 AR>2 长边钳 284pt | warp.cpp pageMode: 8 页表 (A4/Letter/Legal/A3/A5/Ledger/Tabloid/BizCard) ±6% 正反匹配 → 朝向保 AR 吸附; 无匹配→598×843; AR>2 钳 2× |
| QuadEdgesFeatureFunnel | Swift 类方法被 strip; capturedQuadEdges→SPCaptureEdges.build | capture_screen _mergeHint: 逐角 EMA, chebyshev 自适应 α (dist>0.15→1.0 即跟 / <0.02→0.30 阻尼 / 中→0.55) |

### 原版证据链 (新挖)

- WhiteBalanceFilter (sub_100CE2CF4): WhiteBalanceKernel + **TextureMean** (÷{1,5,7} 降采样图求均值) + TextureResize — adjustWB(a=mean, b=peak/dominant)
- Flounder.process (sub_100CC8804): prepareBuffers → `sub_100CC72CC`(灰度分析→双场 warp map + success prob, v1 要求 prob>0.5) → `sub_100CC76A0`(色图按 x/y-map 逐像素 remap); 分析器是大型数值求解器 (Assign.h 矩阵) — 保留 planarize 几何近似
- InpaintingFilter/FingersRemoval: UNet CoreML 手动擦除工具 — **非自动扫描链**, 延后
- SPDetectImageSize/FillImageInSize: 输出 letterbox 版式 (RDGetFittedSize+居中) — 当前按页 AR 吸附已覆盖核心效果

### 冒烟结果

- testbench 全绿: detect conf=0.70 (<0.002 角误差), planarize, 硬例拒绝 0.10
- 页吸附验证: 合成文档 888×864 → **888×624** (AR 1.423 ≈ A4 横向 1.410 ✓)
- 彩色链: 无过曝; unsharp 门控+钳制后文字锐化适中, 纸面无浮雕
- BW/灰度: EndsInContrast 10px 裁剪接入, 输出干净

## 无人值守迭代 Round 3 — 跟踪窗/OneEuro/朝向/输出尺寸/NN 清单

### 新移植 (本轮)

|| 组件 | 原版证据 | 移植 |
|---|---|---|
| ROI 跟踪窗 | `SPCaptureController.setVisibleEdges:` → `setRegionOfInterest:` (SPIP2Edges) → processImageBuffer 传入检测 | `sc_detect_document_quad_roi`: hint 包围盒外扩 40% 裁窗检测 + conf<0.28 整帧自救; capture 逐帧用上帧 sensor 空间框喂回. testbench: roi conf=0.999 角点与整帧一致 |
| One Euro Filter | `DocumentBordersDetectorCore.OneEuroFilter(Config)` + `LowPassFilter` + `KalmanFilterConfig` (Swift strip) | `lib/pipeline/one_euro.dart`: fc=mincutoff+β·|dx/dt| 标准式, 8 通道逐角, mincutoff=1.0 β=0.15; 跟丢 800ms reset |
| 设备朝向跟踪 | `SPCameraDeviceOrientationTracker`: accel → deviceOrientation + pixelBufferOrientation | capture_screen: accelerometerEventStream → surfaceDeg=round(atan2(-x,y)/90)*90; 拍照取向 = (sensorOrientation − surfaceDeg) % 360 — 修横握拍摄横置 bug |
| FillImageInSize 真身 | `aspectImageForSize:` aspect-fit 缩到 detectedSize(pt) ×screenScale 再 fill | `sc_fit_canvas`: 页 pt×3 固定画布 + 双线性缩放 + 白边居中; A4→1794×2529 输出 (原版同量级) |
| Warp AR 语义修正 | `ip2quadWarpForImage`: CIPerspectiveCorrection + min(extent,bbox) Lanczos 缩放 — **warp 不吸附页 AR**, 输出文档自然 AR | pipeline QuadWarpStep pageSize=-1 (不吸附), AR 适配全归 FillInSize letterbox — 消除内容变形 |
| SPReprocessingInfo | edges/colorMode/algo/brightness/contrast/rotation/selectedPageSize/shouldApplyShadow/NoiseCrop/doFlounder 全量持久化 | ScanPage +edges[8]/pageSize/planarize/noiseCrop/shadowRemoval; 重处理恢复全部参数+免重检 |
| 页管理 | `deletePagesAtIndexPathes:` / `imageInteractionPresentationDidProcessPage` / `handlePageMetadataUpdate` | document_screen: 长按删页(确认) + 查看器"重新处理"→ PageEditScreen replacePage 覆盖保存 (页序不变) |
| 页旋转 | `rotateImageClockwise:` → originalImageRotation±1 mod4 全链重跑 | page_edit: 旋转按钮 → 角点右移一位 [p3,p0,p1,p2] (warp 输出 CW90) → 全流水线重跑 + rotation 持久化 |

### NN 模型清单 (移植路线基石 — unpacked bundle 实体)

| 模型 | 输入 | 输出 | 架构 | 用途 |
|---|---|---|---|---|
| `alphadoc` | MultiArray [6,128,128] | mask [1,128,128] | U-Net 23conv+4pool+4up (sigmoid) | 旧版文档分割→轮廓→quad; 6ch≈RGB+梯度特征 |
| `border_heatmap_detector_v2_fp16` | Image 192×192 RGB | CornerNet PredictionHead sigmoid→heatmap | 67conv+residual (TF2.9) | **现行边界检测** — 角点热图 |
| `book_detector_v11_fp16` | Image 192×192 | 同上架构 | 67conv | 书模双页检测 (SPIP2BookEdges) |
| `one_two_page_classifier_v1_fp16` | Image 224×224 | scalar sigmoid | 52conv+FC | 单页/摊开双页自动判别 |
| `FlounderArtifactClassificator` | Image 299×299 BGR | classLabel+probs | Inception 系分类器 | **展平结果质检门** (v1>0.5 接受) |

- `model.espresso.net` = JSON 层图 (conv 参数/权重 blob 索引齐全), `.weights` = fp16 blob — **TFLite 移植可行**: 解析层表→重建图→转权重. 已导出架构到 `analysis/nn_models/*_arch.json`
- DocumentBordersDetector metallib 内核: `scharr_2x3x3_flat` `coherent_gradient` `hough_maxima` `hough_filter_maxima` `radial_peak_3x3` `gid_spiral_shift` — NN 热图与经典 Hough/相干梯度/径向峰值**混合检测**, 我的 Scharr+相干+Hough 经典路径覆盖 3/4
- `SPCaptureSession.configure`: preset=Photo, `alwaysDiscardsLateVideoFrames=YES` (≡_detecting 跳帧), 专用 video 队列, zoomForCameraMode {default,scaled}, rampToVideoZoomFactor rate=10

### 冒烟/静态

- testbench ROI: `roi conf=0.999 corners (0.181,0.145)(0.783,0.092)(0.872,0.817)(0.094,0.762)` ≈ 整帧 (0.178,0.141)… ✓
- dart analyze: 0 错误; 11/11 单测
- 待真机: OneEuro 手感/beta 标定, 横握拍摄取向, ROI 跟踪跟丢率

## Round 4 — 取景/编辑交互补齐 (边界编辑 8 手柄 + 书模引导 + 稳像门控 + 页重排)

### 新增移植
- **边中点拖拽** (`SPIP2EdgesTransformer.updatedForMoveMiddlePoint`):
  borderPoint 枚举 {1,2,4,8}=角 {3,6,9,12}=中点; 拖中点=整边垂直平移 —
  δ 只沿允许轴向 (`allowedMoveDirection`: 中点 y 在全局极值内部→x 移=竖直边,
  否则 y 移=水平边), 端点取平移边线与两邻边的交点重算
- **凸性回退** (`isConvexInBoundSize`): 拖出蝴蝶结/越界 → 整步放弃保持原样
- **selectAll** (`selectAllButtonAction`): 3% 内缩全选重置
- **retake** (`retakeButtonAction` → doneWithResult:2)
- **放大镜定位** (`SPMagnifierViewDisplayHelper`): 172pt 圆形视口;
  上/下固定位避让手指 (preferred/alternative position);
  仅角点显示 (位掩码 0x116)
- **触区** (`SPIP2EdgesTouchPointFinder`): tapZoneSize=44pt 屏幕空间
- **对焦指示** (`SPCameraFocusPointAnimator`): 点按处聚焦框 900ms
- **书模引导层** (`bookModeAnimationOverlay`/`hasDetectedBordersInBookMode`):
  未检出前常显提示
- **稳像门控统一** (`takePhotoButtonDidPress→takePhotoWithStabilization`):
  手动快门同样等持稳
- **torch 恢复** (`restoreTorchModeIfNeeded`): 拍照/变焦后手电重开
- **批量连扫**: 存页后 pop 回取景屏 (原版 batchMode 默认)
- **页重排** (`inboxViewDidMoveItemFromIndexPath`): 长按拖拽 + 持久化
- **查看器删页** (`handleDeleteButtonTap`): 移至查看器 (网格长按被重排占用)
- **页内重裁** (`handleCropButtonTap`): 带存档角点回边界编辑, 覆盖保存
- **帧节流证实** (`processImageBuffer` → dispatch_semaphore wait .now):
  检测中丢帧 — `_detecting` 门语义完全一致
- **快门 hint 门控** (`startCapturingProcess`): ≈全帧框不传 (coef 0.02) →
  边界编辑全分辨率重检; 手动快门无框仍拍 (selectAll 兜底)
- **提示文案**: "Hold straight"/"Move closer" 原文一致; suggestion<2 隐藏
- **相机预设**: `AVCaptureSessionPresetPhoto` → ResolutionPreset.max

### 验证
- `flutter analyze lib/`: **0 issues**
- `flutter test`: 11/11 通过
- `app-debug.apk`: 已打包

### 剩余缺口 (按优先级)
1. NN 检测器 (border_heatmap_detector_v2 / book_detector_v11 / alphadoc)
   — espresso.net 层表已导出至 analysis/nn_models/, 待 TFLite 移植
2. FlounderArtifactClassificator (展平质检 NN)
3. QR 模式 (mode=2, 需条码解码器)
4. 标注 (DrawAnnotationStepOperation) / 橡皮擦 (InpaintingFilter NN)
5. OCR (MLKVisionKitTextRecognizer 已内嵌原版)

## Round 4 — 旋正/擦除/亮度域/模型全库存

- **自动旋正** (`SPImageRotationDetector` + `rotation_detector_v1_fp16`
  454²→4类): 便携版=投影剖面文本行结构分 {0,90,180,270°} + 上下密度
  不对称判180°; AutoRotateStep 接在 Flounder 后 (原版 prepareUnwrappedShot
  同级位置)。testbench: 侧放→回正→0° 全对
- **擦除工具** (`SPEraserViewController` → LaMa_Fourier8/FP16 512²
  image+mask→512² RGB): 便携版=BFS 波前分层扩散填充 + 3×3 去台阶;
  新增 eraser_screen.dart 笔刷 UI (Undo 式笔画撤销可后续加)
- **亮度/对比度域放宽**: 原版 photoBasedAdjust 增益 1+|b| → b∈[-1,1]
  (sub_1000DB944 NEON 证实); 滑杆/native clamp 同步 ±0.5→±1.0
- **Photo 路径亮度公式对齐**: 增益 1+|b| − (b<0?|b|·255) 与文档链一致
- **NN 模型全库存** (unpacked 共 10 个 mlmodelc):
  alphadoc(6×128²→mask) / border_heatmap_v2(192²→heatmap) /
  book_detector_v11(192²→heatmap) / one_two_page(224²→label) /
  rotation_detector_v1(454²→4类) / doc_classifier_v5(512²→文档分类→
  setCategory 自动归档) / FlounderArtifactClassificator(299²→展平质检) /
  linknetTversky(224²→手指分割v2) / unetBest(256²→手指分割v1) /
  LaMa_Fourier8+FP16(512²+mask→修复)。arch 全量导出 analysis/nn_models/
- **文档列表**: 长按弹层 重命名(renameDocument)/删除
- **帧处理再证**: semaphore.try + Task 派发; 书模/普模分派
  `sub_1001F3470`/`sub_1001F3248`, regionOfInterest 贯通

### 验证
- `flutter analyze lib/`: **0 issues**
- testbench: 13 项输出全绿 + rotation(0/270/0) + inpaint 视觉通过

## Round 5 — NN 模型实体移植 (espresso → TFLite)

- **model.espresso.weights 格式破解**: 8B 数量头 + N×(id:u64,size:u64) 表
  + 顺序拼接 blob 数据 (weights fp16 / biases f32 / innerProduct fp16)。
  blob_weights_f16/blob_biases 字段 = blob 索引; 逐层字节数校验 67/67 通过
- **espresso2tflite.py** (analysis/): JSON 图 + blob 提取 → Keras 重建 →
  TFLite。支持 conv/depthwise(n_groups=C)/relu6 融合链/relu/sigmoid/
  elementwise+const/Add/upsample(nearest×s + fractional bilinear)/
  concat/pool/reduce(globalAvg)/squeeze/inner_product/softmax/batchnorm
  (γβμσ² 交错 f32)/transpose 直通
- **修复**: relu6 链须在图构建期生效 (Add 消费前置张量, 后置补丁无效);
  无链路的 fused_relu 卷积补 ReLU
- **5 模型已转换并打包** assets/models/:
  border_detector.tflite(3.4MB, 192²→192²×4 角热图, 验证:
    合成四边形 argmax 命中四角 ±2px),
  book_detector.tflite(3.4MB, 192²→192²×6 = 外框4+书脊上下,
    验证: 合成双页命中 6 角点),
  rotation_detector.tflite(2.8MB, 454²→4类,
    类序=图CCW旋转/90; 纠偏角=(4-class)*90; 合成密文 90/270 置信>0.9),
  one_two_page.tflite(5.2MB, 224²→1 logit),
  doc_classifier.tflite(8.6MB, 512²→内嵌 learnable resizer)
- **NnBorderDetector** (lib/services/nn_detector.dart): 持久 isolate +
  Interpreter.fromBuffer + 4 线程; YUV420→192²RGB 直采; argmax+3×3抛物线
  亚像素; 文档/书模双路; 置信=min(peak)。接入 _detectAsync 并行链路,
  结果与经典检测共用 OneEuro 平滑/ROI 跟踪/弱帧保持
- **NnRotationDetector** (lib/services/nn_rotation.dart): AutoRotateStep
  内 NN 优先 (conf≥0.5 原版阈值), 失败退启发式
- **tflite_flutter 0.12.1** 集成; android/build.gradle.kts 插件 JVM17 对齐
  + gradle.properties validation.mode=warning
- alphadoc.tflite(32MB, 6ch) 转换成功但未打包 — 需先破解
  6 通道输入语义 (RGB+?); finger_unet/linknet 已转 (手指分割, 擦除辅助待用)
- LaMa_Fourier8/FP16 未转 — FFT 频谱层 TFLite 表达成本高, 保留 inpaint 近似


---

## Round 4 — 深度 NN 集成 + alphadoc/SPCaptureProcessor 破解

- **alphadoc 6ch 输入破解**: shape=[6,128,128] FP16 CHW (sub_1008236FC
  实证 strides=[16384,128,1]); 管线 = ROI裁剪→MetalImageResizer 128²
  →PreprocessStep 梯度核(RGB+scharr/相干梯度3ch)→NN 分割掩膜
  →radial_peak+Hough+maxima+segment_refine→Delaunay 装配四边形。
  属旧版路径, 已被 QuadrilateralKeypointDetector(border_heatmap_v2) 取代;
  本工程选择热图路线, alphadoc 语义存档于 analysis/02-边界检测.md §5
- **SPCaptureProcessor 帧节流破解**: dispatch_semaphore.wait(now) 非阻塞
  — 忙则丢帧; 朝向快照入检测任务 (deviceOrientation/pixelBufferOrientation);
  ROI=上帧 visibleEdges。本工程 _detecting 门+加速度姿态+ROI窗同构 ✓
- **doc_classifier_v5 接入**: NnDocClassifier (持久 isolate, 512²→8类
  News/Music/Receipt/Invoice/HandWritten/Form/Unknown/ID);
  文档列表对未分类文档后台分类 → meta.category 持久化 + 列表徽章
- **finger_unet 接入**: unetBest(256²→256² 掩膜) 转换 (5.0MB);
  NnFingerSegmenter + fingerMaskFromProbs (阈值0.5→触边连通域→3px膨胀);
  FingerRemovalStep 注册流水线尾部 (cfg.fingerRemoval, 默认关—原版开关项)
- flutter analyze: 0 issues; tests 11/11

- **one_two_page 接入书模**: NnBorderDetector 第三模型 (cmd=2, 224²→
  P(双页), 图尾自带 Sigmoid); _nnDetect 书模分支 P<0.5 抑制双框劈分,
  EMA α=0.3 平滑 (原版 oneEuroFilter 等效)

## Round 6 — 全量完整性审计矩阵 (原版 ↔ Next)

逐符号枚举原版二进制 `ScannerCore` 的全部扫描能力, 对照移植状态。
图例: ✅ 忠实移植 | 🟡 近似/降级实现 | ⛔ 缺口 | 📋 语义存档(有意不移植)

### A. 取景/相机链 (SPCaptureSession/Controller/Processor)

| 原版符号/行为 | 证据 | 状态 | Next 对应 |
|---|---|---|---|
| Preset=Photo + alwaysDiscardsLateVideoFrames | configure_ @raw | ✅ | ResolutionPreset.max + `_detecting` 非阻塞门 |
| 帧节流 semaphore.try→忙丢帧 | sub_1001F3248 dispatch_semaphore.wait(now) | ✅ | `_detecting` bool 门 + 朝向快照入任务 |
| ROI 跟踪窗 =上帧 visibleEdges | setRegionOfInterest: | ✅ | `sc_detect_document_quad_roi` 包围盒+40% |
| zoomMode {0,1} | zoomForCameraMode: defaultZoomFactor(有UW→2.0否则1.0) / scaledZoomFactor(switchOver末档≈长焦) + ramp rate=10 | ✅ | `_toggleZoom`: mode0=2x(有UW)/1x, mode1=min(maxZoom,3) |
| 点按对焦+曝光 | setFocusPointAnimator / focus tap | ✅ | tap→setFocusPoint/setExposurePoint + 900ms 聚焦框 |
| 闪光循环 off/auto/always/torch | flashModeButton / torchMode | ✅ | `_cycleFlash` 4 态 + torch 拍照后恢复 |
| 快门白闪 | showFlashEffect | ✅ | `_flashOverlay` |
| 稳像拍摄 | takePhotoWithStabilization→photoStabilizationManager.start (accel+gyro) | ✅ | `PhotoStabilizer` (sensors_plus) 手动/自动快门统一门控 |
| 设备朝向跟踪 | SPCameraDeviceOrientationTracker | ✅ | accel→surfaceDeg→拍照取向修正 |
| gridMode 三分网格 | GridModeButton/gridModeToolbar | ✅ | `_GridPainter` + 底栏开关 (本轮补) |
| 书模延迟 2.5s | initialDelay 表 [0.5,2.5,0] | ✅ | `_modeArmDelay` |
| 取景器左右滑切模式 | mode 滑动手势 | ✅ | HorizontalDrag → _captureMode∈{0,1,2} |
| 自动拍摄倒计时环 100px/6px | setupUIForAutoCaptureManager | ✅ | `_AutoProgressPainter` |
| 弱帧保持 ~800ms | QuadEdgesFeatureFunnel reset | ✅ | `_lastGoodQuad` 过期 reset |
| 提示文案 | setSuggestion: "Hold straight"/"Move closer"… | ✅ | suggestion<2 隐藏, 原文 |
| albumsButton 相册导入 | albumsButtonDidPress | ✅ | ImagePicker→同边界编辑链 |
| 批量连扫+Done徽章 | batchMode / shotPreviewControllers | ✅ | 存页pop回相机 + Done计数徽章进文档 |
| pinch 变焦 | — 原版无此手势 | — | 有意不加 |
| shotPreview 展开动画 | shotPreviewControllers 渐现 | 🟡 | 白闪等效, 无展开动画 |
| autoZoom (检测框自适应变焦) | ScannerAutoZoom* | ⛔ | 未移植 — 原版仅 zoomMode 两档, AutoZoom 疑为企业版 |

### B. 边界检测 (DocumentBordersDetector)

| 原版 | 状态 | Next |
|---|---|---|
| border_heatmap_detector_v2 (192²→4热图) | ✅ | border_detector.tflite + NnBorderDetector 持久isolate, 3×3抛物线亚像素 |
| book_detector_v11 (192²→6热图) | ✅ | book_detector.tflite 书模双框 |
| 经典混合后处理 (Scharr/相干梯度/Hough/径向峰值 metallib) | ✅ | native detect.cpp 同族算法 + ROI 窗 |
| alphadoc 6ch U-Net 分割路径 | 📋 | 语义存档 analysis/02 §5 — 已被热图取代, 有意不移植 |
| 置信门 0.28/0.5 + hint±0.075 | ✅ | analyzer/manager 参数一致 |
| snapQuad 全分辨率吸附 | ✅ | sc_snap_quad + border_edit 重检 |
| flattenEdges 书页劈分 (outer+left+right) | ✅ | SPIP2BookEdges 等价 {outer,left,right} + 中脊劈分兜底 |
| one_two_page_classifier (224²→P双页) | ✅ | 书模 P<0.5 抑制双框 + EMA 平滑; 双sigmoid bug已修 |
| isConvexInBoundSize 凸性校验 | ✅ | 拖拽蝴蝶结回退 |
| 边中点拖=整边平移 | ✅ | updatedForMoveMiddlePoint 语义 |
| 放大镜 172pt + 避让 | ✅ | _MagnifierPainter 固定位避让 |
| selectAll 3%内缩 / retake | ✅ | 两按钮已接 |
| 44pt 触区 | ✅ | tapZoneSize 屏幕空间 |

### C. 处理流水线 (SPImageProcessing* DAG, 13步)

| 原版 StepOperation | 状态 | Next |
|---|---|---|
| EdgeDetectionStep | ✅ | DetectEdgesStep |
| ShadowRemovalStep (仅algo==2∧cm∈{1,2}) | ✅ | shadow.cpp 亮度网格场+0.9混合 + 同门控 |
| QuadWrapStep (不吸附AR, bbox Lanczos, 8px对齐) | ✅ | warp.cpp 包围盒输出尺寸已对齐 |
| PlanarizeStep (Flounder: prob>0.5 接受) | 🟡 | planarize.cpp 位移场二次拟合残差门 — 启发式非原版Eigen网格; Flounder质检NN未转 |
| RotationDetection (rotation_detector 454²→4类, conf≥0.5) | ✅ | rotation_detector.tflite + NN优先启发式兜底 |
| ColorProcessingStep (Tilex: Otsu/中值/双边/unsharp) | ✅ | enhance.cpp 全链对齐 (EndsInContrast 10px+19-tap σ3 平滑+UnsharpMask门控钳制) |
| ConvertToGray (Rec.601) | ✅ | BT.601 系数一致 |
| NoiseCropAnalyse/Apply (投影差分内容包围盒) | ✅ | noisecrop.cpp 1:1 |
| DetectImageSize (PageSizes ±6%+locale回退+AR>2钳) | ✅ | warp.cpp 8页表 + 极端AR钳2× |
| FillImageInSize (页pt×3画布 letterbox) | ✅ | sc_fit_canvas |
| FingersRemoval (unetBest→触边连通域→inpaint) | 🟡 | finger_unet.tflite 已转+接入; inpaint 为BFS扩散近似非LaMa |
| DrawAnnotationStep | ✅ | draw_screen 笔画绘制 |
| BlockStep (BW 转换) | ✅ | convertToBW Tilex 后转换 |

### D. 编辑/管理 (SPEditing/DocumentEditing)

| 原版 | 状态 |
|---|---|
| 5 色彩模式 (ColorDoc/BW/GrayDoc/Photo/GrayPhoto) + brightness/contrast ±1.0 | ✅ |
| planarize 开关 + pageSize 选择器 (auto/orig/8页) | ✅ |
| 页旋转 (CCW 角序移位→全链重跑) | ✅ |
| 页重处理 (SPReprocessingInfo 全量持久化) | ✅ edges/pageSize/3开关全存 |
| 页重排 (inboxViewDidMoveItem) / 删页 / 重裁 (带存档角点回边界编辑) | ✅ |
| 文档重命名 / 合并 / 删除 | ✅ |
| doc_classifier 自动分类 (8类→meta.category+徽章) | ✅ |
| OCR (MLKVisionKitTextRecognizer) | ✅ MLKit 中文识别接入 |
| QR 模式 (mode=2 条码) | ✅ MLKit barcode 接入 |
| 橡皮擦 (LaMa 512²) | 🟡 BFS扩散近似 — LaMa FFT层未转 |
| PDF/JPEG 导出 + 压缩档 | ✅ SPShareCompressLevel{0,1,2}→JPEG q0.5/0.8/原图 已接 (分享底弹层选档); level0/1 降采样cap 1280/1920+cubic; 有效分辨率上限=页pt×3画布 |
| PDF 密码 / 水印 | ⛔ 付费版分享附加项 — 未移植 |

### E. 剩余缺口清单 (按价值排序)

1. **LaMa_Fourier8/FP16 转换** — 频谱层需 FFT TFLite 算子, 成本高; 或接受近似
2. **FlounderArtifactClassificator** — 299² 展平质检 NN, 现为残差启发式门
3. **PDF 压缩档细节** — SPImageCGCompress/ImageIO/Lanczos 三算法质量档未逐一对齐
4. **AutoZoom** — 证据弱, 疑非 Scanner 主线功能
5. **linknetTversky** — 手指分割 v2 备选模型未转 (unetBest 已够)
6. **真机标定** — OneEuro β/弱档检测阈值/稳像阈值需实机微调


### Round 6 增量移植
- **zoomMode 两档修正** (defaultZoomFactor: hasUltrawide→2.0 else 1.0;
  scaledZoomFactor=virtualDeviceSwitchOver 末档≈长焦; ramp rate=10):
  mode0=_baseZoom(有UW默认2x), mode1=min(maxZoom,3) +
  zoomAvailable=hasTelephoto→maxZoom>1.5 才显按钮 + humanReadable 标签
- **gridMode** (GridModeButton/gridModeToolbar): 三分网格 overlay + 底栏开关
- **SPShareCompressLevel** (shareCompressionLevel, 默认2): level0→缩放cap1280+JPEG50,
  level1→cap1920+JPEG80, level2→原图; exportDocument(compression:) + 分享底弹层
- **pinch 变焦**: 原版无二指手势, 仅变焦档按钮 — 有意不加 ✓
- APK 构建 ✓ / analyze 0 / tests 11/11

## Round 7 — 自审修复 + 冒烟测试体系

### 修复的真 bug (自审发现)

| 缺陷 | 后果 | 修复 |
|---|---|---|
| CameraPreview 是 AspectRatio contain-fit, overlay/对焦按 cover-fit (math.max) 映射 | **实时边框与对焦点多半屏错位** — 取景屏核心功能 | `_QuadPainter`/`_onPreviewTap` 改 math.min contain-fit |
| NN 检测结果不喂 `_analyzer`/`_auto` (仅经典检测武装) | NN 路径检到时自动拍摄永不触发 | 抽 `_applyVerdict` 双链共用 (NN fresh=true 同权武装) |
| NN 回调 `p2==null` 分支缺 mounted 检查 | setState on disposed → 崩溃 | 统一 mounted/gen 守卫 + `_applyVerdict` 内部防御 |
| `reprocessFrom` 漏 FingerRemovalStep+cleanImage | 开手指去除后改色彩模式 → 效果丢失 | 补步骤+返回链 |
| `replacePage` 重处理丢 noiseCrop/shadowRemoval/autoRotate/fingerRemoval 开关 | SPReprocessingInfo 语义不全 — 重处理参数漂移 | initState 恢复全开关 + `_cfg` 全量 + _save 写回 |
| `_reprocess` 全路径 `..shadowRemoval = true` 硬编码 | 用户关阴影去除无效 | 移除覆盖, 走 `_cfg` |
| `_save` 用构造时 `imageSize` (重跑/旋转后过期) | PDF MediaBox 页比错 | `jpegSize` SOF 快读真实尺寸 (image_codec 公用) |
| `_nnDetect` 采样按 `w*bpp` 寻址 `copyPixels` (含 rowBytes 填充) | padded 图寻址错位 (当前引擎图紧凑未爆) | 改 `rowBytes/bpp` 正确寻址 (防御) |
| 生命周期: inactive dispose 不清 `_cam` → resumed 永不重建 | 切后台回前台相机黑屏死 | `_cam=null`+`_streaming=false` → resumed 全量重建 |
| 相机初始化失败无限转圈 | 权限拒绝用户无感知卡死 | `_camError` 态 + 重试按钮 |

### 新增冒烟测试 (test/pipeline_smoke_test.dart, 17 项)

- `nnHeatmapPeak`: argmax 归一化 / 3×3 抛物线亚像素方向 / 低峰拒绝 / 边界峰安全
- `OneEuroQuadFilter`: 首帧直通 / 抖动阻尼 / 大位移自适应收敛 (>纯LP轨迹) / reset
- `PhotoStabilizer`: 新增 `feedAccel/feedGyro` 可注入 API → 稳 2 样本触发 / 旋转抖动拒发 / 重力主轴映射 0/90/180/270
- `jpegSize`: 真实 JPEG 解析 137×91 / 非 JPEG→null
- `PdfWriter`: PDF-1.4 头/Catalog/Pages/XObject/DCTDecode/xref 结构 + 多页 Count
- `ScanPage`: SPReprocessingInfo 全字段 JSON 往返 + 旧档默认兼容

### 验证
- `flutter analyze lib/`: **0 issues**
- `flutter test`: **28/28 通过** (11 旧 + 17 新)
- WSL testbench: detect conf=0.70 角误差<0.003, planarize 平/弯分档, 旋转 0/270/0, inpaint ✓

## Round 8 — ScannerPro 设计系统移植 (UI 美化)

### 色值真值提取 (IDA)
- 反编译 `ScannerPalette.init`(sub_10041C998) → 76 令牌 lightTheme 结构体
- 76 个 `sub_10041Bxxx` 构造器逐个提取 `initWithRed:green:blue:alpha:` RGBA 实参
- 结构体 store 序解析 → 令牌↔色值映射 (75/76)
- `SPBorderViewTheme` 反编译: camera borderWidth=**3.0**/crop=**2.0**, fill=color@0.32, stroke=points=arrow 单强调色
- `SPBorderPointView.fillColor = sp_BlueColor` → #288DFA

### 落地 (lib/ui/sp_theme.dart)
- `SP` 令牌类: accent #288DFA / ink #2B3451 墨蓝文本 / paper #F8F8F8 / dark0-3 深色阶 / positive #30D158 / 品牌深蓝 #1D1877
- `spLightTheme()` (文档管理侧白底) + `spDarkTheme()` (取景编辑链深色)
- `SPSegmented` iOS 深色药丸分段控件 (ModeSegmentedControl)
- `SPToolButton` 圆形玻璃质感工具钮

### 屏级改造
- **取景屏**: 原版三段式 — controlsStrip(torch左/colorMode中/zoom+grid右) → 快门行(cancel左/72px白圈快门中/gallery右) → manualMode AUTO 药丸; 段控件浮于容器上方; 四边形=蓝描边+蓝填充@0.32+白圈蓝芯角点; 进度环 accent
- **边界编辑**: 底栏改 r12 深色工具条 (SPCropToolbarView) — retake/全选/检测 + 蓝底圆角"继续"主按钮; 框=accent 描边 2pt + 角点蓝芯白圈
- **页编辑**: dark0 底 + iOS 深色分段色彩条 + 蓝底胶囊"保存"
- **文档列表**: 白卡 r13+发丝边框、墨蓝标题、蓝徽章、蓝色圆 FAB、空态插画
- **文档页网格**: r13 白底缩略图 + 页码角标

## Round 8 — UI 收尾 + 持久化/导出链验证 (2025 续)

### 修复
- `CapturePrefs.load` 静态方法误以实例调用 → 改为静态调用 + 字段拷贝 (analyzer error)
- `catchError` 返回 bool 与 Future<Null> 不符 → `onError` void 兼容
- prefs 加载竞态：若 prefs 晚于相机初始化完成，补应用持久化闪光灯
- 残余通用色值清理：QR 弹层 `Colors.grey` → `SP.inkSub`；页尺寸下拉 `grey[850]` → `SP.dark2`

### 新增测试 (test/storage_pdf_test.dart — 8 用例全过)
- **ScanDocument 磁盘往返**：meta.json save→load 全字段（edges/pageSize/planarize/noiseCrop/shadowRemoval/brightness/contrast/rotation/category）
- **旧档兼容**：无 reprocessing 字段 → 默认值不崩
- **损坏容错**：缺 meta.json / 损坏 JSON → null 不崩
- **PDF 压缩档**（`SPShareCompressLevel`）：level0 ≤1280 / level1 ≤1920 / level2 原尺寸（MediaBox 实测）
- **内嵌 JPEG 有效性**：SOF 解析还原 640×480
- **CapturePrefs**：空存储工厂默认（algo=2/colorMode=2 B&W/auto=on 同原版 sessionDefaults）、已存值恢复、save→load 往返

### 模型语义验证 (TFLite 实跑)
- `finger_unet`：输出 [1,256,256,1] sigmoid 0..1，手指=高值(1.0)/背景=0 — 极性确认，与 `fingerMaskFromProbs` >0.5 阈值 + 触边连通域消费方一致
- 全 6 模型输入输出张量形状复核一致 (border 192²→4ch / book 192²→6ch / o2p 224²→1 / doc 512²→8 / rot 454²→4 / finger 256²→1)

### 结果
- `flutter analyze lib/ test/`：**0 issues**
- `flutter test`：**36/36 全过** (28 旧 + 8 新)

## Round 9 — 实时边框 (SPCaptureQuadBorderView) 逐项对齐 + 手柄真值

### 边框层 (updateWithCapturedResult / setBorderViewVisible:edges:animated: 反编译)
- **可见性门**：`captureMetrics&1` (hasDetectedBorders) → `_quadVisible`，检出丢失即隐（原瞬时隐藏 → 现 0.3s 淡出）
- **0.3s alpha 淡入淡出**：`AnimatedOpacity(300ms)` 包边框层，消失时沿用 `_dispQuads` 渐隐（原版 alpha 动画同等语义）
- **almostEqualToEdges 死区** 0.001 归一化 L∞：角点实质未变则沿用显示值，且新框先于淡入落位（原版 setCorners 先于 unhide）
- **触摸穿透修复**：边框层/进度环/书模引导/提示条全部 `IgnorePointer` — 此前 quad CustomPaint 会吃掉 tap-to-focus（**真 bug**，影响点对焦）
- 模式切换时 `_quadVisible=false` → 旧框渐隐而非瞬消
- `updateEdgeHighlightLayerBoundingEdges` 实为 iPad 圆角屏幕内缩 — Android 不适用，跳过

### 手柄真值 (SPBorderPointView 反编译)
- `cornerPointSize` = **20×20**，`middlePointSize` = **38×10**
- type0 角点 = **实心圆**（sp_BlueColor 填充，CAShapeLayer lineWidth=0 无描边无白圈）
- type1 边中点 = **38×10 胶囊**（cornerRadius=h/2，沿边向旋转）
- 编辑屏重绘：角点 r10 实心蓝 / 中点 38×10 旋转胶囊；拖拽选中态 = 白底光晕
- camera `bulletsMode=2`：隐藏胶囊/箭头层仅留圆点 — 与现状一致

### 验证
- analyze lib/ **0 issues** / test **36/36** / APK 重建

## Round 10 — 真机验证 + 性能修复 (LG G7 实测)

### 真机发现并修复的阻断级 bug
- **`sc_detect_rotation`/`sc_inpaint` 符号缺失**: CMake `file(GLOB)` 缓存源文件清单, 后加的 rotation.cpp/inpaint.cpp 未编入 .so → FFI lookup 每帧抛异常 → **全检测链静默死亡** (症状: 无追踪框无日志). 修复: `CONFIGURE_DEPENDS` 重 glob + `testbench.cpp` 排除出库.
- 装后验证: 帧流 `1440x1080 yuv420 → detect 480x360` 正常跑, 追踪框绘制, 快门→边界编辑链通.

### 性能修复 — "每一步都很慢" 根因
链路审计发现全程 **16MP (4656×3492)** 处理 + isolate 内纯 Dart `image` 包解码:
- `runOrientJob`: 全解 16MP + bakeOrientation + 重编码 ≈ 10s+
- `runPipelineJob`: 又全解 16MP + 各原生步骤 16MP ≈ 30s+

#### 修复 (保持原版输出质量: 输出画布 ~1800×2530 ≪ 2560 帽)
1. **新原生导出 `sc_resize`**: 降采样面积盒均值 / 放大双线性, `parallel_rows` 并行
2. **`decodeToScImage` → async + kMaxWorkDim=2560 帽**: ui.instantiateImageCodec 硬解码+解码期缩放为快路径, isolate 内 ui 不可用时回退 img.decodeImage + sc_resize
3. **`runOrientJob` 重写**: jpegExifOrientation 免解码解析 APP1/0x0112; EXIF∈{3,6,8} 走原生 sc_rotate; 输出统一 ≤2560 → 下游每次解码省 ~80%
4. **书模两页流水线并行** `Future.wait` — 等待减半
5. **trace 计时上屏**: `decode/steps/encode` 分段毫秒数, debugPrint 到 logcat
6. 放大镜源图解码 cap 2048

### 待真机复验
- 进入边界编辑耗时 (原 ~20-30s → 预期 ~3-6s)
- "继续"流水线耗时 (原 ~30-60s → 预期 ~4-8s)
- trace 分段数据定后续优化点 (若 planarize/enhance 仍重, 可在 warp 后再降一档)

## Round 11 — 画质修复 (放大后文字模糊)

### 根因 (对照原版 ip2quadWarpForImage:edges: 反编译)
- 原版 warp 输出尺寸 = `sizeEnclosingEdges` = 文档在**源图全分辨率**下的包围盒 (~3500px),
  之后 enhance 在文档原生分辨率跑, 最终 fitCanvas 降到 detectedSize×3 (1794×2529) —
  **全程只降不升**.
- 旧实现 2560 帽贯穿链路: warp 源 ≤2560 → 包围盒 ~2000px → fitCanvas **上采样 26%** → 文字糊.
- 插值: 原版 CIPerspectiveCorrection + Lanczos; 旧实现 bilinear — 边缘对比度再折损.
- runOrientJob 还把 16MP 重编码成 ≤2560 — 分辨率在流水线入口就被永久丢弃.

### 修复
- **解码架构重写**: 全部作业改为 主 isolate `ui.instantiateImageCodec` 硬解码
  (解码期缩放, ~0.5s@16MP) → `TransferableTypedData` 零拷贝移交 worker →
  `createImage` 包 ScImage. 避开 image pkg 纯 Dart 16MP 解码.
- **EXIF 直通**: `jpegExifOrientation` 读到合法取向 → 原始 JPEG 字节直通
  (下游解码端统一按 EXIF 转正, 归一化坐标系一致) — 零解码零重编码, 无损保留全分辨率.
  EXIF 缺失兜底路径 decode→bakeOrientation→sc_rotate→q95 重编码.
- **`kMaxProcDim=3400`** 流水线帽: > 输出画布 2530 → warp 包围盒仍是降采样;
  enhance 等重量级步骤像素量 ~50%.
- **warp 新增 interp=2 双三次** Catmull-Rom 4×4 (近似 CI Lanczos), 流水线默认启用;
  桌面实测 324ms@16MP (bilinear 61ms).
- 检测/吸附保持 ≤2048/2560 帽 (归一化坐标与分辨率无关).
- 成品 JPEG 质量 92→94; corrected 中间图 q95 全分辨率.
- CMake: bench.cpp/crop_ppm.cpp 含 main 被 glob 进 .so → duplicate symbol,
  已加入排除名单并注释警示.

## Round 12 — 审核报告 P0/P1 修复批 (AUDIT_REPORT + COMPREHENSIVE_AUDIT)

### P0: BUG-3 角点重排 (warp 入口规范化)
- 根因: `min(x+y)` 直接定 TL, 上游任何角序异常 (梯形误分/用户编辑绕序) 都会把
  warp 输出转 90° — 与早前 rotation/页尺寸修复叠加后本层补齐最后一环.
- 修复: `sc_quad_warp` 入口 `normalize_quad_order` — 质心 atan2 角序统一环序 +
  min(x+y) 定起点; 检测/吸附/预览hint/用户拖拽/书页劈分全部来源免疫.
- `_rotateForDisplay` 循环移位逻辑复查: 输入序已规范后无需改动.

### P0: ColorDocumentFilter 精度补齐
- 审核报告称彩色链"缺失"实为已实现 (WB→illum→unsharp→denoise→b/c); 补齐两处精度差:
  - `denoise` σr: 固定 28 → **Otsu 阈值/4 自适应** (原版 DenoiseFilter 纸/墨分割强度);
    Otsu 提取至 sc_internal.h 共享, detect.cpp 去重.
  - 彩链 b/c: 补 `round(x*10)/10` 0.1 档量化 (原版量化后再走 NEON 算式).

### P1: BUG-1 相册导入加固
- `preferredCameraDevice: CameraDevice.rear` 防御个别机型 source 误解析;
  失败/取消 → SnackBar 用户可见提示 + AUTO 重新武装.
- 新增运行时 `Permission.photos.request()` (permission_handler 按 API 映射:
  ≤12 → READ_EXTERNAL_STORAGE, 13+ → READ_MEDIA_IMAGES).
- AndroidManifest: READ_EXTERNAL_STORAGE(maxSdk32) / WRITE_EXTERNAL_STORAGE(maxSdk28)
  / READ_MEDIA_IMAGES 补齐.

### P1: YCbCr 阴影去除
- `sc_shadow_remove` 除法校正从逐通道 RGB 除法 → **仅 Y 通道**:
  RGB→YCbCr(BT.601) → Y'=255·Y/(0.9·bg) → Cb/Cr 原样保留 → YCbCr→RGB.
- 桌面验证: 非裁剪像素色度漂移 ≤0.5 (纯量化往返); 255 饱和边界漂移为固有
  色域裁剪, 与原版行为一致. BGRA 格式兼容.

### P1: Flounder 质检门 (替代方案)
- **发现**: `FlounderArtifactClassificator.mlmodelc` = VisionFeaturePrint + GLM 头,
  特征网络为 Apple 系统内置, mlmodelc 内仅 16KB GLM 权重 — **架构上不可转 TFLite**
  (详见 QUESTIONS.md Q1).
- 等价实现: planarize 位移场**水平斜率折叠门** |d(dW)/dx|>0.35 → reject;
  相邻条带位移差过大 ⇒ 相邻列采样重叠源行 ⇒ 输出必含重影/折叠伪影.

### P1: 错误处理/坐标/资源
- `_onPreviewTap`: previewSize null/零值早退 (原静默回退 box 尺寸会错位映射);
  交换逻辑提取为 `_displayPreviewSize` — MediaQuery 方向感知 (竖屏换/横屏不换),
  `_QuadPainter` 共用同一计算.
- `_detectAsync`: `ScImage? img` + `img?.free()` — createImage 抛错也保证
  恰好释放一次. (Dart 单 isolate 模型下 `_detecting` 标志本身原子, 无需 Lock)
- `_capture` 失败 → SnackBar + 恢复流/AUTO; 文档删除 → AlertDialog 二次确认.
- 审计对应项经核实已过时: `_camError` 错误屏+重试、border/page_edit 进度条、
  文档列表 CircularProgressIndicator — 先前轮次已实现.

### 验证
- native: g++ 全模块编译通过; shadow 色度保持桌面测试通过.
- `flutter analyze`: 0 error/warning (25 项 info 均为生成代码/工具脚本既有 lint).
- `flutter test`: 36/36 通过.
- `flutter build apk --debug`: 成功.

### 待真机复验
- 横/竖文档各取向输出比例 (BUG-3 终验)
- 彩色扫描质量 (Otsu-σr denoise)
- 相册导入权限弹窗一次 + 导入链
- 阴影文档无色偏

## Round 12b — 深度算法审核补齐 (ALGORITHM_DEEP_AUDIT)

### P0: UnsharpMaskFilter 双重硬门 (1.1)
- 原实现为软化门 (ad<6→0, ad<18 ramp, luma<235 线性衰减, ±20 clamp).
- 按审核精确语义改为**硬门**: `mask = (|d|≥6) && (luma<235 || |d|≥20)`
  — 平坦区零噪点; 高光区仅强边缘可锐化 → 无晕圈.
- σs=2/σr=30 bilateral 基底 + 三档降采样 {1000/2000/≥3} 先前已对齐.

### P1: DenoiseFilter 形态学掩码链 (1.2)
- 补齐缺失环节: Otsu 二值化 → **15×15 box blur → 5×5 area-min** 生成
  "纸面掩码" (255=干净纸面 / 0=墨迹边缘).
- 分离式两遍前缀和 O(n) 实现 box blur; 分离式 min 滤波.
- 50% 混合由掩码空间调制: 纸面→0.5 全降噪, 墨迹边缘→0 保细节.
- σr 已前轮改为 Otsu/4 自适应.

### Tilex 余项核实 — 审核项已全部实现 (3.1/3.2)
- 19-tap σ3 高斯平滑直方图 ✅ (tile_hist_stats, exp(-i²/18) 归一化核)
- DAD908 松弛迭代 ✅ (≤20 轮, wmean8+wmix2 加权 + 参考场吸附)
- 脚点/亮暗分类/边框复制 ✅ — 深度审计对应节为旧版快照, 无需改动.

### BUG-3 Dart 侧补强 (2.1)
- `_rotateForDisplay` TL 判定 min(x+y) → min(x²+y²) (审核方案1),
  梯形强透视下更稳; 与 warp 入口 normalize_quad_order 双重保险.

### 验证
- native g++ 编译通过; `flutter analyze` 无新 issue; 测试 36/36;
  `flutter build apk --debug` 成功.
