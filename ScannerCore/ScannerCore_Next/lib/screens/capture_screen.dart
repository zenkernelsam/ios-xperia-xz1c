// capture_screen.dart — 拍摄取景屏 (对照 analysis/ui/02_拍摄取景UI.md)
// 相机预览 + 实时四边形检测 overlay + 自动拍摄(SPAutoCaptureManager 移植) + 手动快门
// 自动模式: 边框+possible → 0.7s 转圈 → 自动拍照; "Move closer"/"Hold straight" 提示
// 拍摄模式 (SPCaptureMode / ModeSegmentedControl):
//   0=DOCUMENT 单页, 1=BOOK 双页摊开(SPCaptureEdges.flattenEdges → leftQuad+rightQuad)
//   2=QR CODE (原版第三位, 需条码解码器 — 未移植)
// 书模: 外四边形 + 书脊检测(Y面垂直梯度峰) → 劈分左右两框, 一拍产出两页
import 'dart:async';
import 'dart:math' as math;

import 'package:camera/camera.dart';
import 'package:flutter/foundation.dart';
import 'package:flutter/material.dart';
import 'package:flutter/services.dart';
import 'package:google_mlkit_barcode_scanning/google_mlkit_barcode_scanning.dart';
import 'package:image_picker/image_picker.dart';
import 'package:permission_handler/permission_handler.dart';
import 'package:scanner_core_engine/scanner_core_engine.dart';
import 'package:sensors_plus/sensors_plus.dart';

import '../models/scan_document.dart';
import '../pipeline/auto_capture.dart';
import '../pipeline/one_euro.dart';
import '../pipeline/photo_stabilizer.dart';
import '../services/capture_prefs.dart';
import '../services/nn_detector.dart';
import '../ui/sp_theme.dart';
import 'border_edit_screen.dart';

class CaptureScreen extends StatefulWidget {
  const CaptureScreen({super.key, this.document});
  final ScanDocument? document; // 非空 → 追加页模式

  @override
  State<CaptureScreen> createState() => _CaptureScreenState();
}

class _CaptureScreenState extends State<CaptureScreen>
    with WidgetsBindingObserver {
  CameraController? _cam;
  ScQuadNorm? _quad;
  List<ScQuadNorm>? _bookQuads; // 书模: [leftQuad, rightQuad]
  int _captureMode = 0;         // SPCaptureMode: 0=DOCUMENT 1=BOOK
  // 原版色彩条 (allColorModes 4 项): (algo,colorMode) — 会话级默认处理模式
  // sessionDefaults: processingAlgo=2 colorMode=1(orig B&W) → 本工程序 B&W=2
  int _algoMode = 2, _colorModel = 2;
  static const _colorModes = [
    (algo: 2, cm: 0, label: '彩色文档', short: 'Color'),
    (algo: 2, cm: 2, label: '黑白文档', short: 'B&W'),
    (algo: 1, cm: 0, label: '照片', short: 'Photo'),
    (algo: 1, cm: 1, label: '灰度照片', short: 'Grayscale'),
  ];
  bool _detecting = false;
  bool _streaming = false;
  // SPCaptureSession zoomMode {0=defaultZoomFactor, 1=scaledZoomFactor(镜头切换档)}:
  // mode0 = hasUltrawide ? 2.0 : 1.0; mode1 = switchOver 末档 (≈长焦)
  int _zoomMode = 0;
  double _minZoom = 1.0;
  double _maxZoom = 1.0;
  double _baseZoom = 1.0; // defaultZoomFactor (捏合变焦基准)
  FlashMode _flashMode = FlashMode.off;
  bool _flashOverlay = false; // showFlashEffect 快门白闪
  bool _gridOn = false; // gridMode 网格 (GridModeButton)
  DateTime _lastDetect = DateTime.fromMillisecondsSinceEpoch(0);

  // 自动拍摄 (SPAutoCaptureManager)
  final _analyzer = CaptureFrameAnalyzer();
  late final AutoCaptureManager _auto = AutoCaptureManager(
    onFire: _autoFire,
    onProgress: (p) => setState(() => _autoProgress = p),
  );
  bool _autoMode = true;              // manual/auto 快门切换 (原版 manualModeButton)
  double _autoProgress = 0;
  CaptureSuggestion _suggestion = CaptureSuggestion.none;
  DateTime _lastGoodQuad = DateTime.fromMillisecondsSinceEpoch(0);
  // 边框层显示态 (SPCaptureQuadBorderView): _dispQuads = 淡化中保留的上次框;
  // _quadVisible = captureMetrics&1 等价 — 检出才可见, 0.3s alpha 过渡
  List<ScQuadNorm>? _dispQuads;
  bool _quadVisible = false;
  int _dbgTick = 0;
  // 设备诊断角标 (kDebugMode): 帧计数/最近置信度/引擎状态 — 无 logcat 也能定位
  int _dbgFrames = 0;
  double _dbgConf = -1;
  String? _dbgErr;
  // 稳像拍摄 (SPPhotoStabilizationManager — 自动触发后等手稳再拍)
  late final PhotoStabilizer _stab = PhotoStabilizer(onStable: () {
    if (_pendingShot) {
      _pendingShot = false;
      _capture();
    }
  });
  bool _pendingShot = false;
  // 批量会话文档 — 本次取景已存页归属 (batchMode Done 徽章)
  ScanDocument? _sessionDoc;

  // SPCameraDeviceOrientationTracker — 加速度计推导物理朝向.
  // 应用锁竖屏时 CameraX 仍写 display EXIF, 横握拍摄会歪 —
  // 用重力象限算 surfaceRotation 修正拍照取向.
  StreamSubscription<AccelerometerEvent>? _accelSub;
  int _surfaceDeg = 0; // 0/90/180/270 (Android Surface.ROTATION_*)

  // sessionDefaults — 跨启动保留取景选项 (色彩/闪光/网格/AUTO)
  final _prefs = CapturePrefs();

  @override
  void initState() {
    super.initState();
    WidgetsBinding.instance.addObserver(this);
    CapturePrefs.load().then((p) {
      _prefs
        ..algo = p.algo
        ..colorMode = p.colorMode
        ..flash = p.flash
        ..grid = p.grid
        ..auto = p.auto;
      if (!mounted) return;
      setState(() {
        _algoMode = _prefs.algo;
        _colorModel = _prefs.colorMode;
        _flashMode = _prefs.flash;
        _gridOn = _prefs.grid;
        _autoMode = _prefs.auto;
      });
      _auto.setEnabled(_autoMode);
      // prefs 加载晚于相机初始化时补应用闪光灯
      if (_flashMode != FlashMode.off) {
        _cam?.setFlashMode(_flashMode).catchError((_) {});
      }
    });
    _initCamera();
    _accelSub = accelerometerEventStream().listen((e) {
      // surface = round(atan2(-x, y)/90)*90 (portrait→0 左旋→90 倒→180 右旋→270)
      _surfaceDeg =
          ((math.atan2(-e.x, e.y) * 180 / math.pi / 90).round() * 90 + 360) % 360;
    });
  }

  @override
  void dispose() {
    WidgetsBinding.instance.removeObserver(this);
    _accelSub?.cancel();
    _auto.stop();
    _stab.stop();
    _focusTimer?.cancel();
    _barcodeScanner.close();
    _cam?.dispose();
    super.dispose();
  }

  bool _camError = false;

  @override
  void didChangeAppLifecycleState(AppLifecycleState s) {
    if (s == AppLifecycleState.inactive) {
      _auto.stop();
      _stab.stop(); // applicationWillResignActive → 停采样
      _streaming = false;
      final c = _cam;
      _cam = null; // 置空 → resumed 走完整重建
      c?.dispose();
    } else if (s == AppLifecycleState.resumed) {
      if (_cam == null) _initCamera(); // 内部 _stab.start()
    }
  }

  Future<void> _initCamera() async {
    try {
      final cams = await availableCameras();
      if (cams.isEmpty) { setState(() => _camError = true); return; }
      final cam = cams.firstWhere((c) => c.lensDirection == CameraLensDirection.back,
          orElse: () => cams.first);
      // AVCaptureSessionPresetPhoto 等效 — 预览/拍照同分辨率上限
      final ctrl = CameraController(cam, ResolutionPreset.max,
          enableAudio: false, imageFormatGroup: ImageFormatGroup.yuv420);
      await ctrl.initialize();
      if (!mounted) { await ctrl.dispose(); return; }
      _cam = ctrl;
      _camError = false;
      try {
        _minZoom = await ctrl.getMinZoomLevel();
        _maxZoom = await ctrl.getMaxZoomLevel();
      } catch (_) {/* 取不到保持 1.0 */}
      // 原版 defaultZoomFactor: 有超广角(=minZoom<1) 时默认 2x 取景
      if (_minZoom < 0.95 && _maxZoom >= 2.0) {
        try {
          await ctrl.setZoomLevel(2.0);
          _baseZoom = 2.0;
        } catch (_) {}
      }
      _stab.start(); // CMMotionManager accel+gyro 起采样
      _startAuto(); // startWithConfig: → armed
      // sessionDefaults 恢复: 持久化的闪光模式应用回新会话
      if (_flashMode != FlashMode.off) {
        ctrl.setFlashMode(_flashMode).catchError((_) {});
      }
      await _startStream();
      setState(() {});
    } catch (e) {
      debugPrint('camera init failed: $e');
      if (mounted) setState(() => _camError = true); // 权限拒绝/初始化失败
    }
  }

  // 原版 initialDelay 表 [0.5, 2.5, 0] per captureMode — 书模 2.5s (摊书需要时间)
  static const _modeArmDelay = [0.5, 2.5, 0.0];

  void _startAuto() =>
      _auto.start(initialDelay: _modeArmDelay[_captureMode]);

  Future<void> _startStream() async {
    final c = _cam;
    if (c == null || _streaming) return;
    _streaming = true;
    try {
      await c.startImageStream(_onFrame);
    } catch (e) {
      debugPrint('[SCN] startImageStream failed: $e');
      _streaming = false;
    }
  }

  // 预览帧 → 实时边框 (节流 ~5fps); QR 模式 → 条码流
  void _onFrame(CameraImage frame) {
    if (_detecting) return;
    if (DateTime.now().difference(_lastDetect).inMilliseconds < 200) return;
    _detecting = true;
    _lastDetect = DateTime.now();
    _dbgFrames++;
    if (_captureMode == 2) {
      _scanBarcode(frame).whenComplete(() => _detecting = false);
    } else {
      _detectAsync(frame).whenComplete(() => _detecting = false);
    }
  }

  // ── QR 模式 (captureMode==2: didOutputMetadataObjects → 条码解码) ──
  final _barcodeScanner = BarcodeScanner();
  bool _qrBusy = false; // isQRCodeContentProcessing — 弹层期暂停解码

  Future<void> _scanBarcode(CameraImage frame) async {
    try {
      if (frame.planes.length < 3) return;
      // yuv420_888 → NV21 (Y + VU 交错; pixelStride 可为 1 或 2)
      final w = frame.width, h = frame.height;
      final y = frame.planes[0], u = frame.planes[1], v = frame.planes[2];
      final nv21 = Uint8List(w * h + w * h ~/ 2);
      // Y 面按行拷 (去 stride 填充)
      for (int row = 0; row < h; ++row) {
        nv21.setRange(row * w, (row + 1) * w, y.bytes, row * y.bytesPerRow);
      }
      final uw = w ~/ 2, uh = h ~/ 2;
      var o = w * h;
      for (int row = 0; row < uh; ++row) {
        for (int col = 0; col < uw; ++col) {
          nv21[o++] = v.bytes[row * v.bytesPerRow + col * v.bytesPerPixel!];
          nv21[o++] = u.bytes[row * u.bytesPerRow + col * u.bytesPerPixel!];
        }
      }
      final meta = InputImageMetadata(
        size: Size(w.toDouble(), h.toDouble()),
        rotation: InputImageRotationValue.fromRawValue(
                _cam?.description.sensorOrientation ?? 0) ??
            InputImageRotation.rotation0deg,
        format: InputImageFormat.nv21,
        bytesPerRow: w,
      );
      final codes = await _barcodeScanner.processImage(
          InputImage.fromBytes(bytes: nv21, metadata: meta));
      if (codes.isNotEmpty && mounted && !_qrBusy) {
        _qrBusy = true;
        setState(() => _suggestion = CaptureSuggestion.none);
        await _showQrResult(codes.first);
        _qrBusy = false;
      }
    } catch (_) {/* 单帧失败忽略 */}
  }

  Future<void> _showQrResult(Barcode code) async {
    final text = code.displayValue ?? code.rawValue ?? '';
    await showModalBottomSheet(
      context: context,
      builder: (ctx) => SafeArea(
        child: Padding(
          padding: const EdgeInsets.all(20),
          child: Column(mainAxisSize: MainAxisSize.min, children: [
            Text(code.format.name,
                style: const TextStyle(color: SP.inkSub, fontSize: 12)),
            const SizedBox(height: 8),
            SelectableText(text, style: const TextStyle(fontSize: 16)),
            const SizedBox(height: 16),
            Row(mainAxisAlignment: MainAxisAlignment.spaceEvenly, children: [
              TextButton(
                onPressed: () {
                  Clipboard.setData(ClipboardData(text: text));
                  Navigator.pop(ctx);
                },
                child: const Text('复制'),
              ),
              TextButton(
                onPressed: () => Navigator.pop(ctx),
                child: const Text('继续扫描'),
              ),
            ]),
          ]),
        ),
      ),
    );
  }

  Future<void> _detectAsync(CameraImage frame) async {
    try {
      if (frame.planes.isEmpty) return;
      final engine = ScannerCoreEngine.instance;
      final y = frame.planes[0];
      final stride = (y.bytes.length >=
                  y.bytesPerRow * (frame.height - 1) + frame.width &&
              y.bytesPerRow >= frame.width)
          ? y.bytesPerRow
          : frame.width;
      // 降采样到 ~480 宽再检测: UI isolate 上 FFI 同步检测的耗时与像素成正比,
      // 全分辨率 ~80ms/帧会造成卡顿; 检测器内部本来就低分辨率工作
      const maxDetectW = 480;
      final step = frame.width > maxDetectW ? (frame.width / maxDetectW).ceil() : 1;
      final sw = frame.width ~/ step, sh = frame.height ~/ step;
      // img 可变释放路径: createImage 抛错时 img 仍 null, finally 空安全跳过;
      // 任何检测/转换异常都保证恰好释放一次, 不泄漏原生堆
      ScImage? img;
      try {
        if (step == 1) {
          img = engine.createImage(y.bytes, frame.width, frame.height,
              ScFormat.gray, rowBytes: stride);
        } else {
          final small = Uint8List(sw * sh);
          for (var yy = 0; yy < sh; ++yy) {
            final srow = yy * step * stride;
            for (var xx = 0; xx < sw; ++xx) {
              small[yy * sw + xx] = y.bytes[srow + xx * step];
            }
          }
          img = engine.createImage(small, sw, sh, ScFormat.gray);
        }
        // NN 输入独立 try — planes 异常/格式差异绝不能拖死经典检测链
        Float32List? rgb192;
        try {
          rgb192 = _yuvToRgb192(frame);
        } catch (e) {
          if (kDebugMode && (_dbgTick % 25) == 0) {
            debugPrint('[SCN] rgb192 failed: $e');
          }
        }
        _detectOn(img,
            so: _cam?.description.sensorOrientation ?? 0,
            dbgTag: 'frame ${frame.width}x${frame.height} '
                'fmt=${frame.format.group} planes=${frame.planes.length} '
                'yStride=${y.bytesPerRow} yLen=${y.bytes.length} '
                'detect=${sw}x$sh',
            rgb192: rgb192);
      } finally {
        img?.free();
      }
    } catch (e) {
      // 诊断必须可见 — 静默吞错=检测链全灭且无迹可查
      _dbgErr = '$e';
      if (kDebugMode && (_dbgTick++ % 25) == 0) {
        debugPrint('[SCN] detectAsync failed: $e');
      }
    }
  }

  // 检测+分析+武装 — img 由调用方释放 (传感器空间坐标)
  // regionOfInterest: 上帧传感器空间四边形喂回 → 跟踪窗检测 (原版语义)
  ScQuadNorm? _sensorQuad;
  void _detectOn(ScImage img,
      {required int so, required String dbgTag, Float32List? rgb192}) {
    final engine = ScannerCoreEngine.instance;
    final prev = _sensorQuad;
    final q = prev != null
        ? engine.detectQuadRoi(img, prev)
        : engine.detectQuad(img);
    if (!mounted) return;
    _dbgConf = q.confidence;
    // 诊断 (~1/s): adb logcat | grep flutter 可见
    if (kDebugMode && (_dbgTick++ % 5) == 0) {
      debugPrint('[SCN] $dbgTag sensor=$so '
          'conf=${q.confidence.toStringAsFixed(2)} '
          'pts=${q.points.map((p) => '(${p.x.toStringAsFixed(2)},${p.y.toStringAsFixed(2)})').join(' ')}');
    }
    ScQuadNorm? merged;
    List<ScQuadNorm>? book;
    var fresh = false; // 本帧检出 — 区别于弱帧保持的过期框
    // 原版门槛: hint.confidence ≤ 0.28 → DetectorError (不采纳)
    if (q.confidence > 0.28) {
      merged = _mergeHint(_quad, _rotateForDisplay(q, so));
      _sensorQuad = q; // ROI 跟踪窗输入 (传感器空间)
      fresh = true;
      _lastGoodQuad = DateTime.now();
    }
    if (_captureMode == 1) {
      // 原版 SPIP2BookEdges: 检测器直接出 leftQuad/rightQuad —
      // 显示空间内左右半帧各自独立检测 (书页可独立存在/大小不同),
      // 半帧检出失败时退回外框书脊劈分
      book = _detectBookQuads(img, q, so);
      if (book != null) {
        fresh = true;
        // 外框未检出但左右页都检到 → 合成外框供判定/提示
        // (outer = [L.TL, R.TR, R.BR, L.BL])
        merged ??= ScQuadNorm(
            [book[0].points[0], book[1].points[1],
             book[1].points[2], book[0].points[3]],
            confidence:
                (book[0].confidence + book[1].confidence) / 2);
        _lastGoodQuad = DateTime.now();
      }
    } else if (fresh) {
      book = null;
    }
    if (!fresh) {
      if (_quad != null &&
          DateTime.now().difference(_lastGoodQuad).inMilliseconds < 800) {
        // QuadEdgesFeatureFunnel 平滑: 弱帧期保留上次有效框 ~0.8s
        merged = _quad;
        book = _bookQuads;
      } else {
        _sensorQuad = null; // 跟丢超时 → 下帧整帧重检
        _resetQuadFilters(); // 滤波链断 → 新检出不与旧框混
      }
    }
    _applyVerdict(merged, book: book, fresh: fresh);
    if (rgb192 != null && _captureMode != 2) _nnDetect(rgb192, so);
  }

  // 检出 → 判定 → 武装 (经典/NN 两链共用)
  void _applyVerdict(ScQuadNorm? merged,
      {List<ScQuadNorm>? book, required bool fresh}) {
    if (!mounted) return;
    final verdict = _analyzer.analyze(merged);
    // SPCaptureQuadBorderView.updateWithCapturedResult:
    // 可见性 = captureMetrics&1 (hasDetectedBorders) → _quadVisible;
    // 显示框经 almostEqualToEdges(0.001) 死区门控 — 实质未变沿用旧值,
    // 且新框在淡入前先落位 (原版 setCorners 先于 unhide)
    final vis = _captureMode == 1
        ? book
        : (merged == null ? null : [merged]);
    if (vis != null &&
        (_dispQuads == null || !_quadsAlmostEqual(vis, _dispQuads!))) {
      _dispQuads = vis;
    }
    setState(() {
      _quad = merged;
      _bookQuads = _captureMode == 1 ? book : null;
      _suggestion = verdict.suggestion;
      _quadVisible = vis != null;
    });
    // 自动模式: 边框有效 + suggestion==ok + 本帧新鲜检出 → possibility
    // (过期保持框只供显示, 不足以武装倒计时 — 防误拍)
    _auto.updatePossibility(_autoMode &&
        fresh &&
        verdict.edgesValid &&
        verdict.suggestion == CaptureSuggestion.ok);
  }

  // NN 边界检测 (原版 border_heatmap_detector_v2/book_detector_v11 移植):
  // 异步 isolate 推理, 结果与经典检测共用 OneEuro 平滑与判定链。
  // 传感器空间归一化坐标 — 与经典检测同一空间, 直接走 _rotateForDisplay。
  bool _nnBusy = false;
  int _nnGen = 0;
  double _pageProb = 1.0; // one_two_page EMA 平滑概率 (原版 oneEuroFilter)

  // 192² RGB → 224² (one_two_page 输入) 最近邻重采样
  static Float32List _rgb224(Float32List s) {
    const n = 224, m = 192;
    final out = Float32List(n * n * 3);
    for (var y = 0; y < n; y++) {
      final sy = y * m ~/ n;
      for (var x = 0; x < n; x++) {
        final sx = x * m ~/ n;
        final si = (sy * m + sx) * 3, di = (y * n + x) * 3;
        out[di] = s[si];
        out[di + 1] = s[si + 1];
        out[di + 2] = s[si + 2];
      }
    }
    return out;
  }

  void _nnDetect(Float32List rgb, int so) {
    if (_nnBusy) return;
    _nnBusy = true;
    final gen = ++_nnGen;
    final nn = NnBorderDetector.instance;
    final book = _captureMode == 1;
    final fut = book ? nn.detectBook(rgb) : nn.detectDocument(rgb);
    fut.then((res) async {
      _nnBusy = false;
      if (!mounted || gen != _nnGen || res == null) return;
      if (book) {
        final r = res as ({QuadPts outer, QuadPts left, QuadPts right, double conf});
        if (r.conf < 0.28) return; // hint.confidence ≤0.28 → DetectorError (同经典链)
        // 原版 OneVsTwoPageClassifier: 书模下单页内容不劈分
        // (概率经 OneEuroFilter 平滑 — 此处 EMA α=0.3 等效)
        final p2 = await nn.classifyOneVsTwo(_rgb224(rgb));
        if (p2 != null) _pageProb = _pageProb * 0.7 + p2 * 0.3;
        if (!mounted || gen != _nnGen) return;
        final outer = _rotateForDisplay(
            ScQuadNorm(_off(r.outer), confidence: r.conf), so);
        final lq = _rotateForDisplay(
            ScQuadNorm(_off(r.left), confidence: r.conf), so);
        final rq = _rotateForDisplay(
            ScQuadNorm(_off(r.right), confidence: r.conf), so);
        final merged = _mergeHint(_quad, outer);
        final lb = _mergeHint(_bookQuads?.elementAtOrNull(0), lq, _bookFiltL);
        final rb = _mergeHint(_bookQuads?.elementAtOrNull(1), rq, _bookFiltR);
        _applyVerdict(merged,
            book: _pageProb >= 0.5 ? [lb, rb] : null, fresh: true);
        _sensorQuad = ScQuadNorm(_off(r.outer), confidence: r.conf);
        _lastGoodQuad = DateTime.now();
      } else {
        final r = res as ({QuadPts quad, double conf});
        if (r.conf < 0.28) return; // hint.confidence ≤0.28 → DetectorError (同经典链)
        final qd = ScQuadNorm(_off(r.quad), confidence: r.conf);
        final merged = _mergeHint(_quad, _rotateForDisplay(qd, so));
        _applyVerdict(merged, fresh: true);
        _sensorQuad = qd;
        _lastGoodQuad = DateTime.now();
      }
    });
  }

  static List<({double x, double y})> _off(QuadPts p) =>
      p.map((e) => (x: e.dx, y: e.dy)).toList();

  // YUV420 → 192×192 RGB float (NN 输入, 最近邻采样, 传感器空间)
  Float32List _yuvToRgb192(CameraImage f) {
    const n = 192;
    final out = Float32List(n * n * 3);
    final y = f.planes[0];
    if (f.planes.length < 3) {
      // 灰度退化: Y 复制到三通道
      for (var yy = 0; yy < n; yy++) {
        final sy = yy * f.height ~/ n;
        for (var xx = 0; xx < n; xx++) {
          final sx = xx * f.width ~/ n;
          final v = y.bytes[sy * y.bytesPerRow + sx] / 255.0;
          final o = (yy * n + xx) * 3;
          out[o] = out[o + 1] = out[o + 2] = v;
        }
      }
      return out;
    }
    final u = f.planes[1], v = f.planes[2];
    for (var yy = 0; yy < n; yy++) {
      final sy = yy * f.height ~/ n;
      final cy = sy >> 1;
      for (var xx = 0; xx < n; xx++) {
        final sx = xx * f.width ~/ n;
        final cx = sx >> 1;
        final yv = y.bytes[sy * y.bytesPerRow + sx];
        final uv = u.bytes[cy * u.bytesPerRow + cx * (u.bytesPerPixel ?? 1)] - 128;
        final vv = v.bytes[cy * v.bytesPerRow + cx * (v.bytesPerPixel ?? 1)] - 128;
        final o = (yy * n + xx) * 3;
        out[o] = (yv + 1.402 * vv).clamp(0, 255) / 255.0;
        out[o + 1] = (yv - 0.344136 * uv - 0.714136 * vv).clamp(0, 255) / 255.0;
        out[o + 2] = (yv + 1.772 * uv).clamp(0, 255) / 255.0;
      }
    }
    return out;
  }

  // QuadEdgesFeatureFunnel 真身: OneEuroFilter 逐角平滑 —
  // 静止强滤波消抖, 快动自适应升截止即时跟随.
  // 单页外框 / 书模左右页各一滤波器 (同滤波器串行喂不同四边形会互相污染)
  final _quadFilt = OneEuroQuadFilter(mincutoff: 1.0, beta: 0.15);
  final _bookFiltL = OneEuroQuadFilter(mincutoff: 1.0, beta: 0.15);
  final _bookFiltR = OneEuroQuadFilter(mincutoff: 1.0, beta: 0.15);

  void _resetQuadFilters() {
    _quadFilt.reset();
    _bookFiltL.reset();
    _bookFiltR.reset();
  }

  ScQuadNorm _mergeHint(ScQuadNorm? old, ScQuadNorm nw,
      [OneEuroQuadFilter? f]) {
    final pts = (f ?? _quadFilt).filter(nw.points);
    return ScQuadNorm(pts, confidence: nw.confidence);
  }

  void _autoFire() {
    _autoProgress = 0;
    _shutterPress(); // 自动触发同走稳像门控
  }

  // takePhotoButtonDidPress → takePhotoWithStabilization:
  // 手动/自动快门统一路径 — 稳像已稳即拍,否则等 onStable
  void _shutterPress() {
    if (_stab.isStable) {
      _capture();
    } else {
      _pendingShot = true; // onStable 回调内真正触发
    }
  }

  // SPIP2Edges.almostEqualToEdges — coef 0.001, 全四角 L∞ 距离
  static bool _quadsAlmostEqual(
      List<ScQuadNorm> a, List<ScQuadNorm> b) {
    if (a.length != b.length) return false;
    for (var i = 0; i < a.length; i++) {
      for (var j = 0; j < 4; j++) {
        if ((a[i].points[j].x - b[i].points[j].x).abs() >= 0.001 ||
            (a[i].points[j].y - b[i].points[j].y).abs() >= 0.001) {
          return false;
        }
      }
    }
    return true;
  }

  // SPIP2Edges.approximatelyEqualToEdges(selectAll) — coef 0.02
  static bool _approxFullFrame(ScQuadNorm q) {
    const ref = [
      (x: 0.0, y: 0.0), (x: 1.0, y: 0.0), (x: 1.0, y: 1.0), (x: 0.0, y: 1.0)
    ];
    for (var i = 0; i < 4; i++) {
      if ((q.points[i].x - ref[i].x).abs() > 0.02 ||
          (q.points[i].y - ref[i].y).abs() > 0.02) {
        return false;
      }
    }
    return true;
  }

  // 书模主路径 (全程显示空间):
  // 1) 灰度小图先旋到显示朝向 (竖屏持机时 sensor 横置, 书页左右在显示 x 轴)
  // 2) 左右半帧(±14% 重叠带)各自 detectQuad (原版 SPIP2BookEdges 语义)
  // 3) 失败侧退回外框书脊劈分; 双侧失败 → null
  List<ScQuadNorm>? _detectBookQuads(ScImage img, ScQuadNorm outer, int so) {
    final engine = ScannerCoreEngine.instance;
    final rot = _rotateGray(engine, img, so); // 显示空间灰度图
    final d = rot ?? img; // so=0 直接用原图 (不持有所有权)
    try {
      final w = d.width;
      final ov = (w * 0.14).round(), hw = w ~/ 2;
      ScQuadNorm? mapBack(ScQuadNorm q, int x0, int cw) {
        if (q.confidence <= 0.28) return null;
        return ScQuadNorm(
            [for (final p in q.points)
              (x: (p.x * cw + x0) / w, y: p.y)],
            confidence: q.confidence);
      }
      final lImg = _cropGray(engine, d, 0, hw + ov);
      final rImg = _cropGray(engine, d, hw - ov, w - hw + ov);
      ScQuadNorm? lq, rq;
      try {
        lq = mapBack(engine.detectQuad(lImg), 0, hw + ov);
        rq = mapBack(engine.detectQuad(rImg), hw - ov, w - hw + ov);
      } finally {
        lImg.free();
        rImg.free();
      }
      // 半区质心合理性 — 防同一页被两侧重复检出
      bool sane(ScQuadNorm q, bool left) {
        final cx = q.points.fold(0.0, (s, p) => s + p.x) / 4;
        return left ? cx < 0.62 : cx > 0.38;
      }
      if (lq != null && !sane(lq, true)) lq = null;
      if (rq != null && !sane(rq, false)) rq = null;
      if (lq == null || rq == null) {
        final outerD = _rotateForDisplay(outer, so);
        if (outer.confidence <= 0.28) return null;
        final sp = _splitBookQuad(outerD, d); // 显示空间兜底劈分
        lq ??= sp[0];
        rq ??= sp[1];
      }
      return [
        _mergeHint(_bookQuads?.elementAtOrNull(0), lq, _bookFiltL),
        _mergeHint(_bookQuads?.elementAtOrNull(1), rq, _bookFiltR),
      ];
    } finally {
      rot?.free(); // img 不归此处释放
    }
  }

  // 灰度图旋转到显示朝向 (与 _rotateForDisplay 点映射一致的逆像)
  // 返回新 ScImage (调用方负责 free); so=0 → null 表调用方直接用原图
  static ScImage? _rotateGray(
      ScannerCoreEngine engine, ScImage img, int so) {
    final sw = img.width, sh = img.height, rb = img.rowBytes;
    final src = img.copyPixels();
    Uint8List dst;
    int ow, oh;
    switch (so) {
      case 90: // 点映射 u=1−y v=x → out[v·sh+u] = in[(sh−1−u)·sw+v]
        ow = sh; oh = sw;
        dst = Uint8List(ow * oh);
        for (var v = 0; v < oh; ++v) {
          for (var u = 0; u < ow; ++u) {
            dst[v * ow + u] = src[(sh - 1 - u) * rb + v];
          }
        }
      case 270: // u=y v=1−x → out[v·sh+u] = in[u·sw+(sw−1−v)]
        ow = sh; oh = sw;
        dst = Uint8List(ow * oh);
        for (var v = 0; v < oh; ++v) {
          for (var u = 0; u < ow; ++u) {
            dst[v * ow + u] = src[u * rb + (sw - 1 - v)];
          }
        }
      case 180:
        ow = sw; oh = sh;
        dst = Uint8List(ow * oh);
        for (var v = 0; v < oh; ++v) {
          for (var u = 0; u < ow; ++u) {
            dst[v * ow + u] = src[(sh - 1 - v) * rb + (sw - 1 - u)];
          }
        }
      default:
        return null;
    }
    return engine.createImage(dst, ow, oh, ScFormat.gray);
  }

  // Y 面列裁剪 → 新灰度图 (半帧检测输入)
  static ScImage _cropGray(
      ScannerCoreEngine engine, ScImage img, int x0, int cw) {
    final px = img.copyPixels();
    final rb = img.rowBytes, h = img.height;
    final out = Uint8List(cw * h);
    for (var y = 0; y < h; ++y) {
      out.setRange(y * cw, y * cw + cw, px, y * rb + x0);
    }
    return engine.createImage(out, cw, h, ScFormat.gray);
  }

  // SPCaptureEdges.flattenEdges (captureMode==1 → leftQuad+rightQuad) 等效:
  // 检测器给外框, 书脊 = 书页间竖直折痕 — 在框内中横带找 |dI/dx| 峰值列
  // (原版 NN 直接输出左右两框; CPU 近似 = 外框 + 能量最大书脊线劈分)
  List<ScQuadNorm> _splitBookQuad(ScQuadNorm outer, ScImage img) {
    final p = outer.points; // TL,TR,BR,BL (传感器空间)
    ({double x, double y}) lerp(
            ({double x, double y}) a, ({double x, double y}) b, double t) =>
        (x: a.x + (b.x - a.x) * t, y: a.y + (b.y - a.y) * t);

    // 书脊参数 s ∈ [0.32, 0.68] 沿左右边插值; 候选线 T(s)→B(s)
    // 评分: 沿线采样点水平梯度能量 (书脊阴影 ≈ 最强竖直梯度)
    double sBest = 0.5, eBest = -1;
    try {
      final px = img.copyPixels();
      final w = img.width, h = img.height, rb = img.rowBytes;
      int lum(double nx, double ny) {
        final xx = (nx * w).round().clamp(0, w - 1);
        final yy = (ny * h).round().clamp(0, h - 1);
        return px[yy * rb + xx];
      }
      for (var s = 0.32; s <= 0.68; s += 0.02) {
        final top = lerp(p[0], p[1], s), bot = lerp(p[3], p[2], s);
        // 候选线方向应近竖直 (书模摊开书: 脊线上下走向)
        if ((top.x - bot.x).abs() > (top.y - bot.y).abs() * 0.6) continue;
        var e = 0.0;
        const n = 20;
        for (var i = 0; i < n; ++i) {
          final t = (i + 0.5) / n;
          final cx = top.x + (bot.x - top.x) * t;
          final cy = top.y + (bot.y - top.y) * t;
          e += (lum(cx + 1.5 / w, cy) - lum(cx - 1.5 / w, cy)).abs();
        }
        if (e > eBest) { eBest = e; sBest = s; }
      }
    } catch (_) {/* 能量检测失败 → 中点劈分兜底 */}
    final tm = lerp(p[0], p[1], sBest), bm = lerp(p[3], p[2], sBest);
    return [
      ScQuadNorm([p[0], tm, bm, p[3]], confidence: outer.confidence),
      ScQuadNorm([tm, p[1], p[2], bm], confidence: outer.confidence),
    ];
  }

  // previewSize 报告的是传感器方向(横); CameraPreview 按显示方向旋转.
  // 竖屏显示 → w/h 交换, 横屏显示 → 不交换. null/零值 → null (禁止静默回退
  // 到 box 尺寸 — 那会把对焦/框选映射到错误坐标系).
  Size? _displayPreviewSize(CameraController? c) {
    final ps = c?.value.previewSize;
    if (ps == null || ps.width <= 0 || ps.height <= 0) return null;
    final portrait = MediaQuery.of(context).orientation == Orientation.portrait;
    return portrait ? Size(ps.height, ps.width) : Size(ps.width, ps.height);
  }

  // SPCaptureSession.focusAtPoint: focus+exposure 点 + auto 模式
  void _onPreviewTap(TapUpDetails d, Size box) {
    final c = _cam;
    if (c == null || !c.value.isInitialized) return;
    // CameraPreview = AspectRatio → contain-fit 居中 (上下黑边):
    // 屏幕坐标先映射回预览纹理区再归一化
    final disp = _displayPreviewSize(c);
    if (disp == null) return;
    final pw = disp.width, ph = disp.height;
    final scale = math.min(box.width / pw, box.height / ph);
    final ox = (box.width - pw * scale) / 2;
    final oy = (box.height - ph * scale) / 2;
    final p = Offset(
        ((d.localPosition.dx - ox) / (pw * scale)).clamp(0.0, 1.0),
        ((d.localPosition.dy - oy) / (ph * scale)).clamp(0.0, 1.0));
    try {
      c.setExposureMode(ExposureMode.auto);
      c.setFocusMode(FocusMode.auto);
      c.setFocusPoint(p);
      c.setExposurePoint(p);
      // SPCameraFocusPointAnimator — 点按处聚焦框动画
      setState(() => _focusMark = d.localPosition);
      _focusTimer?.cancel();
      _focusTimer = Timer(const Duration(milliseconds: 900),
          () => setState(() => _focusMark = null));
    } catch (_) {/* 设备不支持则忽略 */}
  }

  Offset? _focusMark;
  Timer? _focusTimer;

  // applyCurrentZoomModeAnimated: rate=10 ramp; mode0=_baseZoom, mode1=scaledZoomFactor(≈长焦档)
  void _toggleZoom() {
    final c = _cam;
    if (c == null) return;
    setState(() => _zoomMode = _zoomMode == 0 ? 1 : 0);
    final target = _zoomMode == 1
        ? _maxZoom.clamp(_baseZoom, 3.0) // virtualDeviceSwitchOverVideoZoomFactors 末档近似
        : _baseZoom;
    c.setZoomLevel(target).catchError((_) => 0.0);
    // cameraZoomedModeButtonDidPress → restoreTorchModeIfNeeded
    if (_flashMode == FlashMode.torch) {
      c.setFlashMode(FlashMode.torch).catchError((_) {});
    }
  }

  // albumsButton: 相册导入 → 走同一边界编辑/处理链
  Future<void> _importFromGallery() async {
    // 离开取景流程前先解除 AUTO 武装 — 否则倒计时在相册页跑完触发误拍
    _auto.stop();
    _pendingShot = false;
    // Android≤12 需 READ_EXTERNAL_STORAGE 运行时权限 (13+ Photo Picker 豁免,
    // permission_handler 按 API 自动映射 Permission.photos; 已授权则瞬时返回)
    await Permission.photos.request();
    if (!mounted) { _startAuto(); return; }
    try {
      // preferredCameraDevice: 个别机型 source:gallery 误解析为 camera 时
      // 至少兜底后摄, 而非前置弹窗吓用户 (BUG-1 防御)
      final x = await ImagePicker().pickImage(
          source: ImageSource.gallery,
          imageQuality: 100,
          preferredCameraDevice: CameraDevice.rear);
      if (kDebugMode && x == null) {
        debugPrint('[SCN] gallery picker returned null (cancel/denied)');
      }
      if (x == null || !mounted) {
        _startAuto();
        return;
      }
      final res = await Navigator.of(context).push(MaterialPageRoute(
        builder: (_) => BorderEditScreen(
            imagePath: x.path,
            algoMode: _algoMode,
            colorMode: _colorModel,
            document: widget.document ?? _sessionDoc),
      ));
      if (res is ScanDocument) setState(() => _sessionDoc = res);
      _startAuto();
    } catch (e) {
      debugPrint('[SCN] import failed: $e');
      if (mounted) {
        ScaffoldMessenger.of(context).showSnackBar(
            const SnackBar(content: Text('无法打开相册，请检查存储权限')));
      }
      _startAuto();
    }
  }

  // flashMode 循环: off → auto → always → torch(常亮补光)
  void _cycleFlash() {
    const order = [
      FlashMode.off, FlashMode.auto, FlashMode.always, FlashMode.torch,
    ];
    final next = order[(order.indexOf(_flashMode) + 1) % order.length];
    setState(() => _flashMode = next);
    _prefs.flash = next; _prefs.save();
    _cam?.setFlashMode(next).catchError((_) {});
  }

  bool _capturing = false; // 重入锁 — 双击/自动+手动竞态防双拍双导航

  Future<void> _capture() async {
    final c = _cam;
    if (c == null || !c.value.isInitialized || _capturing) return;
    _capturing = true;
    try {
      _pendingShot = false; // 手动/自动快门一旦执行即取消除稳待拍
      if (_streaming) { await c.stopImageStream(); _streaming = false; }
      _auto.stop();
      final file = await c.takePicture();
      if (!mounted) return;
      // showFlashEffect — 快门闪白反馈
      setState(() => _flashOverlay = true);
      Future.delayed(const Duration(milliseconds: 120), () {
        if (mounted) setState(() => _flashOverlay = false);
      });
      final res = await Navigator.of(context).push(MaterialPageRoute(
        builder: (_) => BorderEditScreen(
            imagePath: file.path,
            // finalDetectedEdges: ≈全帧框不传 (areaTakesFullScreen → nil → 全分辨率重检)
            hintQuad: _captureMode == 1 || _quad == null ||
                    _approxFullFrame(_quad!)
                ? null
                : _quad,
            bookQuads: _captureMode == 1 ? _bookQuads : null,
            bookMode: _captureMode == 1,
            algoMode: _algoMode,
            colorMode: _colorModel,
            // pixelBufferOrientation: 拍照所需转正角 = sensor - surface
            sensorOrientation:
                (c.description.sensorOrientation - _surfaceDeg + 360) % 360,
            document: widget.document ?? _sessionDoc),
      ));
      if (res is ScanDocument) setState(() => _sessionDoc = res);
      _startAuto();
      await _startStream();
      // restoreTorchModeIfNeeded — takePicture 复位 torch, 需重开
      if (_flashMode == FlashMode.torch) {
        _cam?.setFlashMode(FlashMode.torch).catchError((_) {});
      }
    } catch (e) {
      debugPrint('capture failed: $e');
      if (mounted) {
        ScaffoldMessenger.of(context).showSnackBar(
            const SnackBar(content: Text('拍照失败，请重试'),
                duration: Duration(seconds: 2)));
      }
      _startAuto();
      unawaited(_startStream());
    } finally {
      _capturing = false;
    }
  }

  @override
  Widget build(BuildContext context) {
    final c = _cam;
    return Scaffold(
      backgroundColor: Colors.black,
      body: c == null || !c.value.isInitialized
          ? _camError
              ? Center(
                  child: Column(mainAxisSize: MainAxisSize.min, children: [
                    const Icon(Icons.videocam_off,
                        color: Colors.white54, size: 48),
                    const SizedBox(height: 12),
                    const Text('相机不可用 (检查权限/设备)',
                        style: TextStyle(color: Colors.white70)),
                    TextButton(
                        onPressed: () {
                          setState(() => _camError = false);
                          _initCamera();
                        },
                        child: const Text('重试')),
                  ]),
                )
              : const Center(child: CircularProgressIndicator())
          : Stack(
              fit: StackFit.expand,
              children: [
                // 点对焦/点测光 (didTapViewFinderAreaAtPoint → focusAtPoint)
                LayoutBuilder(builder: (ctx, cons) {
                  final box = Size(cons.maxWidth, cons.maxHeight);
                  return GestureDetector(
                    behavior: HitTestBehavior.opaque,
                    onTapUp: (d) => _onPreviewTap(d, box),
                    // viewFinderSwipeAction: 左右滑切换 captureMode (±1 clamp)
                    onHorizontalDragEnd: (d) {
                      final v = d.primaryVelocity ?? 0;
                      if (v.abs() < 200) return;
                      final m = _captureMode + (v < 0 ? 1 : -1);
                      if (m >= 0 && m <= 2) {
                        setState(() {
                          _captureMode = m;
                          _bookQuads = null;
                          _quad = null;
                          _sensorQuad = null;
                          _quadVisible = false; // 旧框 _dispQuads 渐隐
                          _resetQuadFilters();
                        });
                        _auto.setEnabled(false);
                        _startAuto(); // mode 切换重置武装延迟
                      }
                    },
                    child: Center(child: CameraPreview(c)),
                  );
                }),
                // gridMode 三分网格
                if (_gridOn)
                  IgnorePointer(
                    child: RepaintBoundary(
                      child: CustomPaint(
                          painter: const _GridPainter(),
                          child: const SizedBox.expand()),
                    ),
                  ),
                // 实时边框层 (SPCaptureQuadBorderView/SPCaptureBookBorderView):
                // setBorderViewVisible:animated: — 0.3s alpha 淡入淡出;
                // 消失时沿用 _dispQuads 渐隐, 书模双框/单框同一通道
                if (_dispQuads != null)
                  IgnorePointer(
                    child: RepaintBoundary(
                      child: AnimatedOpacity(
                        opacity: _quadVisible ? 1.0 : 0.0,
                        duration: const Duration(milliseconds: 300),
                        child: CustomPaint(
                          painter: _QuadPainter.multi(_dispQuads!,
                              previewSize: _displayPreviewSize(c) ??
                                  const Size(1, 1)),
                          child: const SizedBox.expand(),
                        ),
                      ),
                    ),
                  ),
                // 自动拍摄转圈 (setupUIForAutoCaptureManager: 中央 100px 圆环, 线宽 6)
                if (_autoProgress > 0)
                  Center(
                    child: IgnorePointer(
                      child: CustomPaint(
                        size: const Size(100, 100),
                        painter: _AutoProgressPainter(_autoProgress),
                      ),
                    ),
                  ),
                // SPCameraFocusPointAnimator — 对焦框
                if (_focusMark != null)
                  Positioned(
                    left: _focusMark!.dx - 35,
                    top: _focusMark!.dy - 35,
                    child: IgnorePointer(
                      child: Container(
                        width: 70, height: 70,
                        decoration: BoxDecoration(
                          border: Border.all(
                              color: Colors.amberAccent, width: 2),
                          borderRadius: BorderRadius.circular(6),
                        ),
                      ),
                    ),
                  ),
                // showFlashEffect 快门闪白
                if (_flashOverlay)
                  Container(color: Colors.white.withValues(alpha: 0.85)),
                // 诊断角标 (debug): 帧数/置信度/异常 — 无 logcat 可定位
                if (kDebugMode)
                  Positioned(
                    top: 4, left: 4,
                    child: IgnorePointer(
                      child: Container(
                        padding: const EdgeInsets.symmetric(
                            horizontal: 6, vertical: 2),
                        color: Colors.black45,
                        child: Text(
                          'f=$_dbgFrames conf=${_dbgConf.toStringAsFixed(2)}'
                          '${_dbgErr != null ? ' ERR' : ''}',
                          style: const TextStyle(
                              color: Colors.white70, fontSize: 10)),
                      ),
                    ),
                  ),
                // 书模引导 (bookModeAnimationOverlay): 首次检出边框前常显
                if (_captureMode == 1 && _bookQuads == null)
                  Positioned(
                    top: 130, left: 0, right: 0,
                    child: IgnorePointer(
                      child: Center(
                        child: Container(
                          padding: const EdgeInsets.symmetric(
                              horizontal: 16, vertical: 8),
                          decoration: BoxDecoration(
                            color: Colors.black54,
                            borderRadius: BorderRadius.circular(18),
                          ),
                          child: const Text('将摊开的书本对准取景框',
                              style: TextStyle(
                                  color: Colors.white, fontSize: 15)),
                        ),
                      ),
                    ),
                  ),
                // 提示条 (SPCaptureSuggestionsView + frameDoc 扩展态)
                if (_suggestion != CaptureSuggestion.none &&
                    _suggestion != CaptureSuggestion.ok)
                  Positioned(
                    top: 80, left: 0, right: 0,
                    child: IgnorePointer(
                      child: Center(
                        child: Container(
                          padding: const EdgeInsets.symmetric(
                              horizontal: 16, vertical: 8),
                          decoration: BoxDecoration(
                            color: Colors.black54,
                            borderRadius: BorderRadius.circular(18),
                          ),
                          child: Text(_suggestion.label,
                              style: const TextStyle(
                                  color: Colors.white, fontSize: 15)),
                        ),
                      ),
                    ),
                  ),
                // 底部控制区 — SPCameraiPhoneInterfaceController 原版布局:
                // changeCaptureModeControl (段控件) 浮于 controlsContainer 上;
                // controlsStrip: torch 左 / colorMode 中 / zoom 右;
                // takePictureBtn 居中, cancel 左, gallery 右;
                // manualModeButton 在快门下方
                Positioned(
                  bottom: 0, left: 0, right: 0,
                  child: Column(
                    mainAxisSize: MainAxisSize.min,
                    children: [
                      // ModeSegmentedControl — iOS 深色药丸分段
                      Padding(
                        padding: const EdgeInsets.only(bottom: 14),
                        child: SPSegmented<int>(
                          items: const [(0, 'DOCUMENT'), (1, 'BOOK'), (2, 'QR')],
                          selected: _captureMode,
                          onChanged: (m) {
                            setState(() {
                              _captureMode = m;
                              _bookQuads = null;
                              _quad = null;
                              _sensorQuad = null;
                              _quadVisible = false;
                              _resetQuadFilters();
                              _auto.stop();
                              _startAuto(); // 模式延迟表 [0.5, 2.5]
                            });
                          },
                        ),
                      ),
                      Container(
                        color: const Color(0x99000000),
                        child: SafeArea(
                          top: false,
                          child: Column(
                            mainAxisSize: MainAxisSize.min,
                            children: [
                              // controlsStrip (h=44): torch+14 左, colorMode 中,
                              // zoom/grid 右
                              SizedBox(
                                height: SP.stripHeight,
                                child: Row(children: [
                                  const SizedBox(width: 14),
                                  // torchButton
                                  SPToolButton(
                                    onTap: _cycleFlash,
                                    active: _flashMode != FlashMode.off,
                                    child: Icon(
                                      switch (_flashMode) {
                                        FlashMode.auto => Icons.flash_auto,
                                        FlashMode.always => Icons.flash_on,
                                        FlashMode.torch => Icons.flashlight_on,
                                        _ => Icons.flash_off,
                                      },
                                      color: _flashMode == FlashMode.off
                                          ? Colors.white
                                          : const Color(0xFFFFD60A),
                                      size: 20,
                                    ),
                                  ),
                                  const Spacer(),
                                  // colorModeButton (strip 中央)
                                  SPToolButton(
                                    onTap: _showColorModeSheet,
                                    child: Text(
                                      _colorModes
                                          .firstWhere((m) =>
                                              m.algo == _algoMode &&
                                              m.cm == _colorModel,
                                              orElse: () => _colorModes[1])
                                          .short,
                                      style: const TextStyle(
                                          color: Colors.white,
                                          fontSize: 11,
                                          fontWeight: FontWeight.w600,
                                          letterSpacing: 0.5),
                                    ),
                                  ),
                                  const Spacer(),
                                  // gridModeButton
                                  SPToolButton(
                                    onTap: () => setState(() {
                                      _gridOn = !_gridOn;
                                      _prefs.grid = _gridOn; _prefs.save();
                                    }),
                                    active: _gridOn,
                                    child: const Icon(Icons.grid_on,
                                        color: Colors.white, size: 18),
                                  ),
                                  const SizedBox(width: 10),
                                  // zoomedModeButton (hasTelephoto 才显示)
                                  if (_maxZoom > 1.5)
                                    SPToolButton(
                                      onTap: _toggleZoom,
                                      active: _zoomMode == 1,
                                      child: Text(
                                        _zoomMode == 1
                                            ? '${_maxZoom.clamp(_baseZoom, 3.0).toStringAsFixed(0)}×'
                                            : (_baseZoom - _baseZoom.round()).abs() < 0.05
                                                ? '${_baseZoom.round()}×'
                                                : '${_baseZoom.toStringAsFixed(1)}×',
                                        style: const TextStyle(
                                            color: Colors.white,
                                            fontSize: 11,
                                            fontWeight: FontWeight.w600),
                                      ),
                                    ),
                                  const SizedBox(width: 14),
                                ]),
                              ),
                              // 快门行: cancelButton(左) / takePictureBtn(中) /
                              //         galleryButton+batchCount(右)
                              Padding(
                                padding:
                                    const EdgeInsets.symmetric(vertical: 10),
                                child: Row(children: [
                                  Expanded(
                                    child: Center(
                                      // cancelButton 44×44 — 关闭取景屏
                                      child: SPToolButton(
                                        size: 44,
                                        onTap: () =>
                                            Navigator.of(context).pop(),
                                        child: const Icon(Icons.close,
                                            color: Colors.white, size: 22),
                                      ),
                                    ),
                                  ),
                                  // takePictureBtn — 白圈+内盘, AUTO 显 "A"
                                  if (_captureMode != 2)
                                    GestureDetector(
                                      onTap: _shutterPress,
                                      child: Container(
                                        width: SP.shutterSize,
                                        height: SP.shutterSize,
                                        decoration: BoxDecoration(
                                          shape: BoxShape.circle,
                                          border: Border.all(
                                              color: _autoMode
                                                  ? SP.accent
                                                  : Colors.white,
                                              width: 4),
                                        ),
                                        child: Center(
                                          child: _autoMode
                                              ? const Text('A',
                                                  style: TextStyle(
                                                      color: SP.accent,
                                                      fontSize: 22,
                                                      fontWeight:
                                                          FontWeight.w700))
                                              : Container(
                                                  width: 56, height: 56,
                                                  decoration:
                                                      const BoxDecoration(
                                                    shape: BoxShape.circle,
                                                    color: Colors.white,
                                                  ),
                                                ),
                                        ),
                                      ),
                                    )
                                  else
                                    const SizedBox(
                                        width: SP.shutterSize,
                                        height: SP.shutterSize),
                                  Expanded(
                                    child: Center(
                                      // galleryButton — 相册导入
                                      child: SPToolButton(
                                        size: 44,
                                        onTap: _importFromGallery,
                                        child: const Icon(
                                            Icons.photo_library_outlined,
                                            color: Colors.white, size: 21),
                                      ),
                                    ),
                                  ),
                                ]),
                              ),
                              // manualModeButton — 快门正下方 AUTO 切换
                              GestureDetector(
                                onTap: () => setState(() {
                                  _autoMode = !_autoMode;
                                  _auto.setEnabled(_autoMode);
                                  if (!_autoMode) _autoProgress = 0;
                                  _prefs.auto = _autoMode; _prefs.save();
                                }),
                                child: Padding(
                                  padding:
                                      const EdgeInsets.only(bottom: 12, top: 0),
                                  child: Container(
                                    padding: const EdgeInsets.symmetric(
                                        horizontal: 12, vertical: 4),
                                    decoration: BoxDecoration(
                                      color: _autoMode
                                          ? SP.accent.withValues(alpha: 0.25)
                                          : Colors.white
                                              .withValues(alpha: 0.10),
                                      borderRadius: BorderRadius.circular(12),
                                      border: Border.all(
                                          color: _autoMode
                                              ? SP.accent
                                              : Colors.white38,
                                          width: 1),
                                    ),
                                    child: Text(
                                      _autoMode ? 'AUTO' : 'MANUAL',
                                      style: TextStyle(
                                        color: _autoMode
                                            ? Colors.white
                                            : Colors.white70,
                                        fontSize: 11,
                                        fontWeight: FontWeight.w700,
                                        letterSpacing: 1.4,
                                      ),
                                    ),
                                  ),
                                ),
                              ),
                            ],
                          ),
                        ),
                      ),
                    ],
                  ),
                ),
                // batchCountIndicatorButton — 批量连扫收口 (快门行右侧)
                if (_sessionDoc != null && widget.document == null)
                  Positioned(
                    right: 20, bottom: 130,
                    child: GestureDetector(
                      onTap: () =>
                          Navigator.of(context).pop(_sessionDoc),
                      child: Container(
                        padding: const EdgeInsets.symmetric(
                            horizontal: 14, vertical: 8),
                        decoration: BoxDecoration(
                          color: Colors.white,
                          borderRadius: BorderRadius.circular(18),
                          border: Border.all(color: SP.accent, width: 1.5),
                        ),
                        child: Text(
                          '${_sessionDoc!.pages.length} ›',
                          style: const TextStyle(
                              color: SP.accent,
                              fontWeight: FontWeight.w700,
                              fontSize: 13),
                        ),
                      ),
                    ),
                  ),
                SafeArea(
                  child: Align(
                    alignment: Alignment.topCenter,
                    child: Padding(
                      padding: const EdgeInsets.all(12),
                      child: Text(
                        _quad == null ? '对准文档' : '已识别边界',
                        style: TextStyle(
                          color: _quad == null ? Colors.white70 : SP.accentHi,
                          fontSize: 14,
                        ),
                      ),
                    ),
                  ),
                ),
              ],
            ),
    );
  }

  // 色彩条弹层 (SPColorModeStripViewController — 4 模式)
  void _showColorModeSheet() {
    // 弹层期间解除 AUTO 武装 — 否则倒计时在弹层下继续跑触发误拍
    _auto.stop();
    _pendingShot = false;
    showModalBottomSheet(
      context: context,
      backgroundColor: SP.dark1,
      builder: (ctx) => SafeArea(
        child: Column(
          mainAxisSize: MainAxisSize.min,
          children: [
            for (final m in _colorModes)
              ListTile(
                title: Text(m.label,
                    style: const TextStyle(color: Colors.white)),
                trailing: (m.algo == _algoMode && m.cm == _colorModel)
                    ? const Icon(Icons.check, color: SP.accent)
                    : null,
                onTap: () {
                  setState(() {
                    _algoMode = m.algo;
                    _colorModel = m.cm;
                  });
                  _prefs.algo = m.algo;
                  _prefs.colorMode = m.cm;
                  _prefs.save();
                  Navigator.pop(ctx);
                },
              ),
          ],
        ),
      ),
    ).then((_) => _startAuto()); // 弹层关闭 → 重新武装
  }

  // 相机帧坐标(传感器方向) → 显示坐标(竖屏): 按 sensorOrientation 旋转
  // + 角序重排: 旋转后数组序漂移 (sensor-TL → display-TR), warp 按序映射
  // element0→输出TL, 必须重排回 TL,TR,BR,BL 语义否则输出转 90°
  static ScQuadNorm _rotateForDisplay(ScQuadNorm q, int orientation) {
    ({double x, double y}) r(double x, double y) => switch (orientation) {
          90 => (x: 1.0 - y, y: x),          // 顺时针 90°
          270 => (x: y, y: 1.0 - x),         // 逆时针 90°
          180 => (x: 1.0 - x, y: 1.0 - y),
          _ => (x: x, y: y),
        };
    final pts = [for (final p in q.points) r(p.x, p.y)];
    // element0 = 显示空间左上, 循环移位保持缠绕方向.
    // BUG-3 修正: min(x+y) 对强透视梯形会误判 (真实 TL 未必是 min x+y);
    // 改用距原点 (0,0) 平方距离, 对四边形几何最左上的顶点更稳健.
    var i0 = 0;
    var best = pts[0].x * pts[0].x + pts[0].y * pts[0].y;
    for (var i = 1; i < 4; i++) {
      final s = pts[i].x * pts[i].x + pts[i].y * pts[i].y;
      if (s < best) { best = s; i0 = i; }
    }
    return ScQuadNorm(
        [for (var i = 0; i < 4; i++) pts[(i0 + i) % 4]],
        confidence: q.confidence);
  }
}

/// gridMode — 三分法网格 overlay (原版 GridModeButton 开关)
class _GridPainter extends CustomPainter {
  const _GridPainter();

  @override
  void paint(Canvas canvas, Size size) {
    final p = Paint()
      ..color = Colors.white30
      ..strokeWidth = 0.7;
    for (var i = 1; i < 3; i++) {
      canvas.drawLine(
          Offset(size.width * i / 3, 0), Offset(size.width * i / 3, size.height), p);
      canvas.drawLine(
          Offset(0, size.height * i / 3), Offset(size.width, size.height * i / 3), p);
    }
  }

  @override
  bool shouldRepaint(_GridPainter old) => false;
}

/// 四边形 overlay (SPCaptureQuadBorderView) — 书模多框
class _QuadPainter extends CustomPainter {
  _QuadPainter(ScQuadNorm quad, {required this.previewSize})
      : quads = [quad];
  _QuadPainter.multi(this.quads, {required this.previewSize});
  final List<ScQuadNorm> quads;
  final Size previewSize; // 已是显示方向 (CameraPreview 内部完成旋转)

  @override
  void paint(Canvas canvas, Size size) {
    // contain-fit (AspectRatio CameraPreview) — min scale
    final scale = math.min(
        size.width / previewSize.width, size.height / previewSize.height);
    final dx = (size.width - previewSize.width * scale) / 2;
    final dy = (size.height - previewSize.height * scale) / 2;
    for (final quad in quads) {
      final path = Path();
      for (var i = 0; i < 4; i++) {
        final px = quad.points[i].x * previewSize.width * scale + dx;
        final py = quad.points[i].y * previewSize.height * scale + dy;
        if (i == 0) {
          path.moveTo(px, py);
        } else {
          path.lineTo(px, py);
        }
      }
      path.close();
      // SPBorderViewTheme camera: fill=color@0.32, stroke+points 同色, width=3
      canvas.drawPath(path,
          Paint()..color = SP.quadFillCam..style = PaintingStyle.fill);
      canvas.drawPath(
          path,
          Paint()
            ..color = SP.quadStroke
            ..style = PaintingStyle.stroke
            ..strokeWidth = 3);
      // bulletsMode=2 圆点手柄 — 白圈+蓝芯
      for (var i = 0; i < 4; i++) {
        final c = Offset(quad.points[i].x * previewSize.width * scale + dx,
            quad.points[i].y * previewSize.height * scale + dy);
        canvas.drawCircle(c, 6, Paint()..color = Colors.white);
        canvas.drawCircle(c, 4.5, Paint()..color = SP.handleDot);
      }
    }
  }

  @override
  bool shouldRepaint(_QuadPainter old) => old.quads != quads;
}

/// 自动拍摄进度环 (CAShapeLayer 100×100, lineWidth 6, strokeEnd=progress)
class _AutoProgressPainter extends CustomPainter {
  _AutoProgressPainter(this.progress);
  final double progress;

  @override
  void paint(Canvas canvas, Size size) {
    final c = size.center(Offset.zero);
    final r = size.width / 2;
    final paint = Paint()
      ..color = SP.accent
      ..style = PaintingStyle.stroke
      ..strokeWidth = 6
      ..strokeCap = StrokeCap.round;
    // 底环
    canvas.drawCircle(
        c, r - 3, paint..color = Colors.white30);
    // 进度弧 (12 点起顺时针)
    paint.color = SP.accent;
    canvas.drawArc(Rect.fromCircle(center: c, radius: r - 3),
        -math.pi / 2, progress * 2 * math.pi, false, paint);
  }

  @override
  bool shouldRepaint(_AutoProgressPainter old) => old.progress != progress;
}
