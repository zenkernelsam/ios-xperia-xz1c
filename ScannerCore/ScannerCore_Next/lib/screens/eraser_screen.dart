// eraser_screen.dart — 擦除工具 (SPEraserViewController / InpaintingFilter 近似)
// 笔刷涂抹生成掩码 → isolate 分层扩散修复 → 返回修复后 JPEG
import 'dart:typed_data';
import 'dart:ui' as ui;

import 'package:flutter/material.dart';

import '../pipeline/process_job.dart';

class EraserScreen extends StatefulWidget {
  const EraserScreen({super.key, required this.jpeg});
  final Uint8List jpeg;

  @override
  State<EraserScreen> createState() => _EraserScreenState();
}

class _EraserScreenState extends State<EraserScreen> {
  static const _maskW = 512, _maskH = 512;
  final _mask = Uint8List(_maskW * _maskH);
  final _strokes = <List<Offset>>[[]];
  double _brush = 24; // 屏幕空间笔刷半径
  bool _busy = false;

  Size _disp = Size.zero;
  Offset _imgOff = Offset.zero;
  Size _imgSize = Size.zero;

  void _layout(BoxConstraints c, Size imgAspect) {
    final dw = c.maxWidth, dh = c.maxHeight;
    final ar = imgAspect.width / imgAspect.height;
    var w = dw, h = w / ar;
    if (h > dh) { h = dh; w = h * ar; }
    _disp = Size(w, h);
    _imgOff = Offset((dw - w) / 2, (dh - h) / 2);
    _imgSize = imgAspect;
  }

  void _stamp(Offset p) {
    // 屏幕点 → 512² 掩码格 + 圆章
    final lx = (p.dx - _imgOff.dx) / _disp.width;
    final ly = (p.dy - _imgOff.dy) / _disp.height;
    if (lx < 0 || ly < 0 || lx >= 1 || ly >= 1) return;
    final r = _brush / _disp.width; // 归一化半径
    final cx = (lx * _maskW).round(), cy = (ly * _maskH).round();
    final rr = (r * _maskW).ceil();
    for (int y = cy - rr; y <= cy + rr; ++y) {
      for (int x = cx - rr; x <= cx + rr; ++x) {
        if (x < 0 || y < 0 || x >= _maskW || y >= _maskH) continue;
        final dx = x - cx, dy = y - cy;
        if (dx * dx + dy * dy <= rr * rr) _mask[y * _maskW + x] = 255;
      }
    }
  }

  Future<void> _apply() async {
    if (_busy) return;
    setState(() => _busy = true);
    try {
      final out = await runInpaintJob(widget.jpeg, _mask, _maskW, _maskH);
      if (mounted) Navigator.of(context).pop(out);
    } catch (_) {
      if (mounted) setState(() => _busy = false);
    }
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      backgroundColor: Colors.black,
      appBar: AppBar(
        backgroundColor: Colors.black,
        title: const Text('擦除'),
        actions: [
          IconButton(
            icon: const Icon(Icons.undo, size: 20),
            tooltip: '清除全部',
            onPressed: _busy ? null : () => setState(() {
              _mask.fillRange(0, _mask.length, 0);
              _strokes
                ..clear()
                ..add([]);
            }),
          ),
          TextButton(
              onPressed: _busy ? null : _apply, child: const Text('应用')),
        ],
      ),
      body: LayoutBuilder(
        builder: (ctx, cons) {
          // 图片显示尺寸未知 → 首帧解码得 AR
          return FutureBuilder<Size>(
            future: _imgAspect(),
            builder: (ctx, snap) {
              if (!snap.hasData) {
                return const Center(child: CircularProgressIndicator());
              }
              _layout(cons, snap.data!);
              return Stack(children: [
                Positioned.fromRect(
                  rect: _imgOff & _disp,
                  child: Image.memory(widget.jpeg, fit: BoxFit.fill),
                ),
                Positioned.fill(
                  child: GestureDetector(
                    onPanStart: (d) {
                      _strokes.add([d.localPosition]);
                      _stamp(d.localPosition);
                      setState(() {});
                    },
                    onPanUpdate: (d) {
                      _strokes.last.add(d.localPosition);
                      // 相邻点间插值防断线
                      final a = _strokes.last[_strokes.last.length - 2];
                      final b = d.localPosition;
                      final n = ((b - a).distance / (_brush * .5)).ceil();
                      for (int i = 1; i <= n; ++i) {
                        _stamp(Offset.lerp(a, b, i / n)!);
                      }
                      setState(() {});
                    },
                    child: CustomPaint(
                      painter: _MaskPainter(_strokes, _brush),
                    ),
                  ),
                ),
                if (_busy)
                  const Center(child: CircularProgressIndicator()),
              ]);
            },
          );
        },
      ),
      bottomNavigationBar: SafeArea(
        child: Row(children: [
          const SizedBox(width: 16),
          const Text('笔刷', style: TextStyle(fontSize: 12)),
          Expanded(
            child: Slider(
                value: _brush, min: 8, max: 80,
                onChanged: (v) => setState(() => _brush = v)),
          ),
        ]),
      ),
    );
  }

  Future<Size> _imgAspect() async {
    if (_imgSize != Size.zero) return _imgSize;
    final codec = await ui.instantiateImageCodec(widget.jpeg);
    final im = (await codec.getNextFrame()).image;
    return _imgSize =
        Size(im.width.toDouble(), im.height.toDouble());
  }
}

class _MaskPainter extends CustomPainter {
  _MaskPainter(this.strokes, this.brush);
  final List<List<Offset>> strokes;
  final double brush;

  @override
  void paint(Canvas canvas, Size size) {
    final paint = Paint()
      ..color = const Color(0x66FF3B30)
      ..style = PaintingStyle.fill;
    for (final s in strokes) {
      for (final p in s) {
        canvas.drawCircle(p, brush, paint);
      }
    }
  }

  @override
  bool shouldRepaint(_MaskPainter old) => true;
}
