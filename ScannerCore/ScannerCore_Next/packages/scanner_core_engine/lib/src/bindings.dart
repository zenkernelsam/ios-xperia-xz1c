// bindings.dart — libscanner_core_engine dart:ffi 绑定
// 结构体布局对应 native/scanner_core.h (IP2Image 40B 精神的便携版)
import 'dart:ffi';
import 'dart:io';

// ── 结构体 ──────────────────────────────────────────────
final class SCImage extends Struct {
  external Pointer<Uint8> data;
  @Int32()
  external int width;
  @Int32()
  external int height;
  @Int32()
  external int rowBytes;
  @Int32()
  external int format; // 0=RGBA 1=BGRA 2=GRAY8 3=RGB24
}

final class SCPoint extends Struct {
  @Float()
  external double x;
  @Float()
  external double y;
}

final class SCQuad extends Struct {
  @Array(4)
  external Array<SCPoint> corners;
  @Float()
  external double confidence;
}

// ── 函数签名 ────────────────────────────────────────────
typedef _CreateNative = Pointer<SCImage> Function(Int32, Int32, Int32);
typedef _CreateDart = Pointer<SCImage> Function(int, int, int);
typedef _FreeNative = Void Function(Pointer<SCImage>);
typedef _FreeDart = void Function(Pointer<SCImage>);
typedef _DataNative = Pointer<Uint8> Function(Pointer<SCImage>);
typedef _DataDart = Pointer<Uint8> Function(Pointer<SCImage>);
typedef _DetectNative = SCQuad Function(Pointer<SCImage>);
typedef _DetectDart = SCQuad Function(Pointer<SCImage>);
typedef _SnapNative = SCQuad Function(Pointer<SCImage>, Pointer<SCQuad>);
typedef _SnapDart = SCQuad Function(Pointer<SCImage>, Pointer<SCQuad>);
typedef _WarpNative = Pointer<SCImage> Function(
    Pointer<SCImage>, Pointer<SCQuad>, Int32, Int32, Int32, Int32);
typedef _WarpDart = Pointer<SCImage> Function(
    Pointer<SCImage>, Pointer<SCQuad>, int, int, int, int);
typedef _UnaryNative = Pointer<SCImage> Function(Pointer<SCImage>);
typedef _UnaryDart = Pointer<SCImage> Function(Pointer<SCImage>);
typedef _ShadowNative = Pointer<SCImage> Function(Pointer<SCImage>, Int32);
typedef _ShadowDart = Pointer<SCImage> Function(Pointer<SCImage>, int);
typedef _FillNative = Pointer<SCImage> Function(Pointer<SCImage>, Int32, Int32);
typedef _FillDart = Pointer<SCImage> Function(Pointer<SCImage>, int, int);
typedef _EnhanceNative = Pointer<SCImage> Function(
    Pointer<SCImage>, Int32, Int32, Float, Float);
typedef _EnhanceDart = Pointer<SCImage> Function(
    Pointer<SCImage>, int, int, double, double);
typedef _PlanarizeNative = Int32 Function(Pointer<SCImage>, Pointer<Pointer<SCImage>>);
typedef _PlanarizeDart = int Function(Pointer<SCImage>, Pointer<Pointer<SCImage>>);
typedef _RotDetectNative = Int32 Function(Pointer<SCImage>);
typedef _RotDetectDart = int Function(Pointer<SCImage>);
typedef _InpaintNative = Pointer<SCImage> Function(
    Pointer<SCImage>, Pointer<Uint8>, Int32, Int32);
typedef _InpaintDart = Pointer<SCImage> Function(
    Pointer<SCImage>, Pointer<Uint8>, int, int);
typedef _ResizeNative = Pointer<SCImage> Function(
    Pointer<SCImage>, Int32, Int32);
typedef _ResizeDart = Pointer<SCImage> Function(
    Pointer<SCImage>, int, int);
typedef _VersionNative = Void Function(Pointer<Char>, Int32);
typedef _VersionDart = void Function(Pointer<Char>, int);
typedef _YuvNative = Pointer<SCImage> Function(
    Pointer<Uint8>, Int32, Pointer<Uint8>, Pointer<Uint8>, Int32, Int32, Int32, Int32);
typedef _YuvDart = Pointer<SCImage> Function(
    Pointer<Uint8>, int, Pointer<Uint8>, Pointer<Uint8>, int, int, int, int);

// ── 加载 ────────────────────────────────────────────────
DynamicLibrary openEngine() {
  if (Platform.isAndroid || Platform.isLinux) {
    return DynamicLibrary.open('libscanner_core_engine.so');
  }
  if (Platform.isIOS || Platform.isMacOS) {
    return DynamicLibrary.process(); // iOS 静态链接
  }
  if (Platform.isWindows) {
    return DynamicLibrary.open('scanner_core_engine.dll');
  }
  throw UnsupportedError('unsupported platform');
}

final class ScBindings {
  ScBindings(DynamicLibrary lib)
      : imageCreate = lib.lookupFunction<_CreateNative, _CreateDart>(
            'sc_image_create'),
        imageFree =
            lib.lookupFunction<_FreeNative, _FreeDart>('sc_image_free'),
        imageData =
            lib.lookupFunction<_DataNative, _DataDart>('sc_image_data'),
        imageClone =
            lib.lookupFunction<_UnaryNative, _UnaryDart>('sc_image_clone'),
        detectQuad = lib.lookupFunction<_DetectNative, _DetectDart>(
            'sc_detect_document_quad'),
        snapQuad = lib.lookupFunction<_SnapNative, _SnapDart>(
            'sc_snap_quad_to_edges'),
        detectQuadRoi = lib.lookupFunction<_SnapNative, _SnapDart>(
            'sc_detect_document_quad_roi'),
        quadWarp =
            lib.lookupFunction<_WarpNative, _WarpDart>('sc_quad_warp'),
        shadowRemove = lib.lookupFunction<_ShadowNative, _ShadowDart>(
            'sc_shadow_remove'),
        enhance = lib.lookupFunction<_EnhanceNative, _EnhanceDart>(
            'sc_enhance'),
        noiseCrop = lib.lookupFunction<_UnaryNative, _UnaryDart>(
            'sc_noise_crop'),
        planarize = lib.lookupFunction<_PlanarizeNative, _PlanarizeDart>(
            'sc_planarize'),
        fillCanvas = lib.lookupFunction<_FillNative, _FillDart>(
            'sc_fill_canvas'),
        fitCanvas = lib.lookupFunction<_FillNative, _FillDart>(
            'sc_fit_canvas'),
        detectRotation = lib.lookupFunction<_RotDetectNative, _RotDetectDart>(
            'sc_detect_rotation'),
        rotate = lib.lookupFunction<_ShadowNative, _ShadowDart>(
            'sc_rotate'),
        inpaint = lib.lookupFunction<_InpaintNative, _InpaintDart>(
            'sc_inpaint'),
        resize = lib.lookupFunction<_ResizeNative, _ResizeDart>(
            'sc_resize'),
        version = lib.lookupFunction<_VersionNative, _VersionDart>(
            'sc_version'),
        yuv420ToRgba = lib.lookupFunction<_YuvNative, _YuvDart>(
            'sc_yuv420_to_rgba');

  final _CreateDart imageCreate;
  final _FreeDart imageFree;
  final _DataDart imageData;
  final _UnaryDart imageClone;
  final _DetectDart detectQuad;
  final _SnapDart snapQuad;
  final _SnapDart detectQuadRoi;
  final _WarpDart quadWarp;
  final _ShadowDart shadowRemove;
  final _EnhanceDart enhance;
  final _UnaryDart noiseCrop;
  final _PlanarizeDart planarize;
  final _FillDart fillCanvas;
  final _FillDart fitCanvas;
  final _RotDetectDart detectRotation;
  final _ShadowDart rotate;
  final _InpaintDart inpaint;
  final _ResizeDart resize;
  final _VersionDart version;
  final _YuvDart yuv420ToRgba;
}
