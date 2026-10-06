// ppm2png.dart — PPM(P6)→PNG 转换 (testbench 产物可视化)
import 'dart:io';
import 'dart:typed_data';
import 'package:image/image.dart' as img;

void main(List<String> args) async {
  for (final path in args) {
    final bytes = await File(path).readAsBytes();
    // 解析 P6 头
    int i = 0;
    String tok() {
      while (i < bytes.length && bytes[i] <= 32) i++;
      if (i < bytes.length && bytes[i] == 35) { while (bytes[i] != 10) i++; return tok(); }
      final s = i; while (i < bytes.length && bytes[i] > 32) i++;
      return String.fromCharCodes(bytes.sublist(s, i));
    }
    if (tok() != 'P6') { stderr.writeln('$path not P6'); continue; }
    final w = int.parse(tok()), h = int.parse(tok());
    tok(); // maxval
    i++; // 单空白
    final px = bytes.sublist(i, i + w * h * 3);
    final im = img.Image.fromBytes(
        width: w, height: h, bytes: Uint8List.fromList(px).buffer, numChannels: 3);
    final out = path.replaceAll('.ppm', '.png');
    await File(out).writeAsBytes(img.encodePng(im));
    stdout.writeln('$out');
  }
}
