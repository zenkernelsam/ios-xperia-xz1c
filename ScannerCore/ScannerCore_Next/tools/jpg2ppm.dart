// jpg2ppm.dart — JPG→P6 PPM 转换 (真图回归输入, testbench --detect/--full 用)
// 用法: dart run tools/jpg2ppm.dart <in.jpg> <out.ppm> [maxDim]
import 'dart:io';
import 'dart:typed_data';
import 'package:image/image.dart' as img;

void main(List<String> args) {
  if (args.length < 2) {
    stderr.writeln('usage: jpg2ppm <in> <out.ppm> [maxDim]');
    exit(2);
  }
  final bytes = File(args[0]).readAsBytesSync();
  var im = img.decodeImage(bytes);
  if (im == null) {
    stderr.writeln('decode failed: ${args[0]}');
    exit(1);
  }
  im = img.bakeOrientation(im);
  if (args.length >= 3) {
    final md = int.parse(args[2]);
    if (im.width > md || im.height > md) {
      im = im.width >= im.height
          ? img.copyResize(im, width: md)
          : img.copyResize(im, height: md);
    }
  }
  final f = File(args[1]).openWrite();
  f.write('P6\n${im.width} ${im.height}\n255\n');
  final buf = BytesBuilder();
  for (var y = 0; y < im.height; ++y) {
    for (var x = 0; x < im.width; ++x) {
      final p = im.getPixel(x, y);
      buf.addByte(p.r.toInt());
      buf.addByte(p.g.toInt());
      buf.addByte(p.b.toInt());
    }
  }
  f.add(buf.takeBytes());
  f.close();
  stdout.writeln('${args[1]} ${im.width}x${im.height}');
}
