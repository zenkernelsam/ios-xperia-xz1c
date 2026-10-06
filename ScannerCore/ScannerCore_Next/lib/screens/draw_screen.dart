// draw_screen.dart — 标注工具 (DrawAnnotationStepOperation 近似)
// 画笔笔画 (归一化坐标) → isolate 绘入图像 → 返回 JPEG
import 'dart:typed_data';
import 'dart:ui' as ui;

import 'package:flutter/material.dart';

import '../pipeline/process_job.dart';

class DrawScreen extends StatefulWidget {
  const DrawScreen({super.key, required this.jpeg});
  final Uint8List jpeg;

  @override
  State<DrawScreen> createState() => _DrawScreenState();
}

class _DrawScreenState extends State<DrawScreen> {
  final _strokes = <List<Offset>>[];
  final _strokeColors = <Color>[];
  Color _color = const Color(0xFFFF3B30);
  double _brush = 6;
  bool _busy = false;
  Size _disp = Size.zero;
  Offset _imgOff = Offset.zero;
  Size _imgSize = Size.zero;

  static const _palette = [
    Color(0xFFFF3B30), Color(0xFFFFCC00), Color(0xFF34C759),
    Color(0xFF0A84FF), Color(0xFFFFFFFF), Color(0xFF000000),
  ];

  void _layout(BoxConstraints c, Size imgSize) {
    final dw = c.maxWidth, dh = c.maxHeight;
    final ar = imgSize.width / imgSize.height;
    var w = dw, h = w / ar;
    if (h > dh) { h = dh; w = h * ar; }
    _disp = Size(w, h);
    _imgOff = Offset((dw - w) / 2, (dh - h) / 2);
    _imgSize = imgSize;
  }

  Offset _toNorm(Offset p) => Offset(
        ((p.dx - _imgOff.dx) / _disp.width).clamp(0.0, 1.0),
        ((p.dy - _imgOff.dy) / _disp.height).clamp(0.0, 1.0));

  Future<void> _apply() async {
    if (_busy || _strokes.isEmpty) return;
    setState(() => _busy = true);
    try {
      final norm = [
        for (final s in _strokes)
          [for (final p in s) ...[p.dx, p.dy]],
      ];
      // 笔刷屏宽 → 图宽占比
      final widthNorm = _brush / _disp.width;
      final out = await runDrawJob(
          widget.jpeg, norm, _color.toARGB32(), widthNorm);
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
        title: const Text('标注'),
        actions: [
          IconButton(
            icon: const Icon(Icons.undo, size: 20),
            tooltip: '撤销',
            onPressed: _busy || _strokes.isEmpty
                ? null
                : () => setState(() {
                      _strokes.removeLast();
                      _strokeColors.removeLast();
                    }),
          ),
          TextButton(
              onPressed: _busy ? null : _apply, child: const Text('应用')),
        ],
      ),
      body: LayoutBuilder(
        builder: (ctx, cons) {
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
                    onPanStart: (d) => setState(() {
                      _strokes.add([_toNorm(d.localPosition)]);
                      _strokeColors.add(_color);
                    }),
                    onPanUpdate: (d) => setState(() =>
                        _strokes.last.add(_toNorm(d.localPosition))),
                    child: CustomPaint(
                      painter: _DrawPainter(
                          _strokes, _strokeColors, _brush, _imgOff, _disp),
                    ),
                  ),
                ),
                if (_busy) const Center(child: CircularProgressIndicator()),
              ]);
            },
          );
        },
      ),
      bottomNavigationBar: SafeArea(
        child: Row(children: [
          const SizedBox(width: 12),
          for (final c in _palette)
            GestureDetector(
              onTap: () => setState(() => _color = c),
              child: Container(
                width: 26, height: 26,
                margin: const EdgeInsets.symmetric(horizontal: 4),
                decoration: BoxDecoration(
                  color: c, shape: BoxShape.circle,
                  border: Border.all(
                      color: c == _color ? Colors.white : Colors.white24,
                      width: c == _color ? 2.5 : 1),
                ),
              ),
            ),
          Expanded(
            child: Slider(
                value: _brush, min: 2, max: 24,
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
    return _imgSize = Size(im.width.toDouble(), im.height.toDouble());
  }
}

class _DrawPainter extends CustomPainter {
  _DrawPainter(this.strokes, this.colors, this.brush, this.off, this.disp);
  final List<List<Offset>> strokes;
  final List<Color> colors;
  final double brush;
  final Offset off;
  final Size disp;

  @override
  void paint(Canvas canvas, Size size) {
    for (var i = 0; i < strokes.length; ++i) {
      final paint = Paint()
        ..color = colors[i]
        ..strokeWidth = brush
        ..strokeCap = StrokeCap.round
        ..style = PaintingStyle.stroke;
      final s = strokes[i];
      for (var k = 1; k < s.length; ++k) {
        canvas.drawLine(
            off + Offset(s[k - 1].dx * disp.width, s[k - 1].dy * disp.height),
            off + Offset(s[k].dx * disp.width, s[k].dy * disp.height),
            paint);
      }
    }
  }

  @override
  bool shouldRepaint(_DrawPainter old) => true;
}
