// scanner_core.h — ScannerCore-Next 统一图像处理 C ABI
// 镜像原版 SPIP2Object / IP2Image 40B 结构: data*, w/h, rowBytes, format
#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifdef _WIN32
#define SC_API __declspec(dllexport)
#else
#define SC_API __attribute__((visibility("default")))
#endif

// 像素格式: 0=RGBA32 1=BGRA32 2=灰度8 3=RGB24
// 坐标/结构体布局与反编译 IP2Image (+0 data*, +8 w/h, +24 rowBytes, +32 fmt) 对应
typedef struct {
  uint8_t* data;
  int32_t width;
  int32_t height;
  int32_t rowBytes;   // 字节/行
  int32_t format;
} SCImage;

// 归一化四角点 (与 VNRectangleObservation/DocumentAreaQuad 一致, 0~1)
// order: topLeft, topRight, bottomRight, bottomLeft (顺时针)
typedef struct {
  float x, y;
} SCPoint;

typedef struct {
  SCPoint corners[4];
  float confidence;
} SCQuad;

// ── 生命周期 ────────────────────────────────────────────
SC_API SCImage* sc_image_create(int32_t w, int32_t h, int32_t format);
SC_API void     sc_image_free(SCImage* img);
SC_API uint8_t* sc_image_data(SCImage* img);

// ── ① 边界检测 (detectEdges 传统路径 + Hough 吸附) ───────
// 输入彩图/灰度; 内部降至 ~1024px 工作分辨率
// 返回 quad(归一化); 未检出时 corners=全图, confidence=0
SC_API SCQuad sc_detect_document_quad(const SCImage* src);
// regionOfInterest 跟踪窗: hint 包围盒外扩裁窗检测, 失败回退整帧
SC_API SCQuad sc_detect_document_quad_roi(const SCImage* src,
                                          const SCQuad* hint);

// 用户拖拽后 Hough 吸附 (snappingToEdges:)
// 逐角点局部窗找最近强边交点; |new-hint|>0.075 时保留 hint (原版门限)
SC_API SCQuad sc_snap_quad_to_edges(const SCImage* src, const SCQuad* hint);

// ── ② 透视矫正 (quadWarpForImage:) ──────────────────────
// 按四角单应变换; outW/outH 由包围盒推定(可为0→自动), 输出 RGBA
// interp: 0=最近邻(原版CPU兜底同款) 1=双线性
// pageMode: 0=自由 1=A4/Letter 宽高比吸附 (07-页面尺寸规范化)
SC_API SCImage* sc_quad_warp(const SCImage* src, const SCQuad* quad,
                             int32_t outW, int32_t outH, int32_t interp,
                             int32_t pageMode);

// ── ③ 阴影去除 (ShadowRemovalFilter: flood+effuse 背景重建,
//    photometric out=255·px/(0.9·bg); 原版 gate: 仅 colorMode∈{1,2}) ──
SC_API SCImage* sc_shadow_remove(const SCImage* src, int32_t colorMode);

// ── ④ 增强 ─────────────────────────────────────────────
// algo: 1=photo 2=document (原版分派表)
// colorMode: 0=color 1=grayscale 2=BW (Tilex)
// brightness/contrast: [-0.5,0.5] 量化0.1
SC_API SCImage* sc_enhance(const SCImage* src, int32_t algo, int32_t colorMode,
                           float brightness, float contrast);

// ── ⑤ 噪边裁剪 (150px边带/50px侧缩/0.005差分/30px上限) ──
// 返回裁剪后的新图; min<200 时返回原图副本
SC_API SCImage* sc_noise_crop(const SCImage* src);

// ── ⑦ FillImageInSize (aspectImageForSize: 白边 letterbox) ──
// 保分辨率把 src 居中放入 arW:arH 画布 (短边方向补白)
// arW/arH<=0 → 克隆原图; pad=[255,255,255]
SC_API SCImage* sc_fill_canvas(const SCImage* src, int32_t arW, int32_t arH);
SC_API SCImage* sc_fit_canvas(const SCImage* src, int32_t cw, int32_t ch);

// ── ⑥ Flounder 展平 (位移网格 dewarp) ───────────────────
// strength 0~1; 质量分<0.5时(v1规则)返回NULL→上层回退quadwarp图
// 返回: 0=成功,1=质量不足,2=尺寸过小,3=其他
SC_API int sc_planarize(const SCImage* src, SCImage** out);

// ── ⑦ 页面朝向检测 (rotation_detector_v1 便携近似) ────────
// 返回建议逆时针角 {0,90,180,270}; 空白/低置信返回 0
SC_API int32_t sc_detect_rotation(const SCImage* src);

// 90° 步进旋转 (degCcw ∈ {0,90,180,270})
SC_API SCImage* sc_rotate(const SCImage* src, int32_t degCcw);

// ── ⑧ 擦除修复 (LaMa_Fourier 便携近似 — 分层扩散填充) ──────
// mask: maskW×maskH 8bit 单通道 (非0=待修复), 内部最近邻缩放到图尺寸
SC_API SCImage* sc_inpaint(const SCImage* src, const uint8_t* mask,
                           int32_t maskW, int32_t maskH);

// ── 工具 ───────────────────────────────────────────────
SC_API SCImage* sc_resize(const SCImage* src, int32_t w, int32_t h);
SC_API SCImage* sc_image_clone(const SCImage* src);
SC_API void     sc_version(char* buf, int32_t len);

// CameraX YUV_420_888 三平面 → RGBA (预览帧边界检测/低清处理用)
// yRowStride/yPixStride 处理行对齐; uv 半分辨率上采样
SC_API SCImage* sc_yuv420_to_rgba(
    const uint8_t* y, int32_t yRowStride,
    const uint8_t* u, const uint8_t* v, int32_t uvRowStride, int32_t uvPixStride,
    int32_t w, int32_t h);

#ifdef __cplusplus
}
#endif
