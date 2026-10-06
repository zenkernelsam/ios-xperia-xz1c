// sp_theme.dart — ScannerPro 设计令牌 (对照 analysis/ui/01_设计系统.md)
// 色值来源: IDA 提取 ScannerPalette lightTheme 76 字段构造器真值
// (sub_10041Bxxx → initWithRed:green:blue:alpha: 逐个反编译)
import 'package:flutter/material.dart';

/// ScannerPalette 语义令牌 — 原版真值 (lightTheme)
abstract final class SP {
  // ── 强调色 (sp_BlueColor / accent 家族) ──
  static const accent = Color(0xFF288DFA);      // 主按钮/边框/选中 — rgba .1569 .5529 .9804
  static const accentHi = Color(0xFF3F98F7);    // 亮蓝 .2471 .5961 .9686
  static const accentSoft = Color(0xFFA7C6FB);  // 浅蓝 .6549 .7765 .9843
  static const accentDeep = Color(0xFF4F4CC1);  // 黑底强调 violet .3137 .3020 .7608

  // ── 墨蓝文本 (navy) ──
  static const ink = Color(0xFF2B3451);         // 主文本 .1686 .2039 .3176
  static const inkDark = Color(0xFF243344);     // 深文本 .1412 .2000 .2667
  static const inkSub = Color(0xFF8B939E);      // 次文本 .5451 .5765 .6196
  static const inkFaint = Color(0xFF9595A6);    // 弱文本 .5804 .5843 .6980

  // ── 浅色阶 (white scale) ──
  static const paper = Color(0xFFF8F8F8);       // 列表背景 whiteLevel6
  static const paperHi = Color(0xFFEFF0F3);     // whiteLevel1
  static const surface = Colors.white;          // 卡片/导航白
  static const hairline = Color(0xFFD4D6DD);    // whiteLevel3 分隔线
  static const fill = Color(0xFFE5E7ED);        // whiteLevel2 填充

  // ── 深色阶 (black scale) ──
  static const dark0 = Color(0xFF151618);       // 编辑屏底色
  static const dark1 = Color(0xFF202326);       // 工具条底
  static const dark2 = Color(0xFF2F3235);       // 浮层
  static const dark3 = Color(0xFF494A4C);       // 分隔/禁用

  // ── 品牌深蓝 ──
  static const deepBlue = Color(0xFF1D1877);    // darkDeepBlue .1137 .0941 .4667
  static const deepDarker = Color(0xFF03021C);  // evenDarkerDeeperBlue

  // ── 语义 ──
  static const positive = Color(0xFF30D158);    // iOS systemGreen .1882 .8196 .3451
  static const negative = Color(0xFFFF3737);    // .2157 红
  static const negativeSoft = Color(0xFFFF5353);
  static const warning = Color(0xFFEB7230);     // 橙 .9216 .4471 .1882

  // ── 相机/边框主题 (SPBorderViewTheme 真值: borderWidth 3.0/2.0) ──
  static const quadStroke = accent;             // 取景/裁剪框描边
  static const quadFillCam = Color(0x52288DFA); // camera fill = color@0.32
  static const quadFillCrop = Color(0x33288DFA);// crop fill ≈0.2
  static const dimMask = Color(0x59151618);     // 框外压暗 blackLevel0@0.35
  static const handleDot = accent;              // SPBorderPointView.fillColor

  // ── 几何常量 (SPCameraLayoutModel / uiGeometry) ──
  static const shutterSize = 72.0;              // takePictureBtn
  static const stripHeight = 44.0;              // controlsStripHeight
  static const cornerRadius = 12.0;             // SPCropToolbarView radius
  static const cardRadius = 13.0;               // SPDocumentPagePreview 圆角
}

/// 亮色主题 — 文档列表/管理侧 (ScannerPro 主界面是白底墨蓝)
ThemeData spLightTheme() {
  const cs = ColorScheme.light(
    primary: SP.accent,
    onPrimary: Colors.white,
    secondary: SP.accentHi,
    surface: SP.surface,
    onSurface: SP.ink,
    error: SP.negative,
  );
  return ThemeData(
    useMaterial3: true,
    colorScheme: cs,
    scaffoldBackgroundColor: SP.paper,
    appBarTheme: const AppBarTheme(
      backgroundColor: SP.surface,
      foregroundColor: SP.ink,
      elevation: 0,
      scrolledUnderElevation: 0.5,
      centerTitle: false,
      titleTextStyle: TextStyle(
          color: SP.ink, fontSize: 17, fontWeight: FontWeight.w600),
      iconTheme: IconThemeData(color: SP.ink, size: 22),
    ),
    floatingActionButtonTheme: const FloatingActionButtonThemeData(
      backgroundColor: SP.accent,
      foregroundColor: Colors.white,
      shape: CircleBorder(),
    ),
    bottomSheetTheme: const BottomSheetThemeData(
      backgroundColor: SP.surface,
      shape: RoundedRectangleBorder(
          borderRadius: BorderRadius.vertical(top: Radius.circular(16))),
    ),
    dialogTheme: DialogThemeData(
      backgroundColor: SP.surface,
      shape: RoundedRectangleBorder(
          borderRadius: BorderRadius.circular(SP.cardRadius)),
      titleTextStyle: const TextStyle(
          color: SP.ink, fontSize: 17, fontWeight: FontWeight.w600),
    ),
    snackBarTheme: const SnackBarThemeData(
      backgroundColor: SP.dark2,
      contentTextStyle: TextStyle(color: Colors.white),
      behavior: SnackBarBehavior.floating,
    ),
    dividerTheme: const DividerThemeData(color: SP.hairline, thickness: 0.5),
    popupMenuTheme: PopupMenuThemeData(
      color: SP.surface,
      shape: RoundedRectangleBorder(
          borderRadius: BorderRadius.circular(SP.cornerRadius)),
    ),
  );
}

/// 深色编辑主题 — 取景/编辑链 (原版 camera/pageEdit 均深色)
ThemeData spDarkTheme() {
  const cs = ColorScheme.dark(
    primary: SP.accent,
    onPrimary: Colors.white,
    secondary: SP.accentHi,
    surface: SP.dark1,
    onSurface: Colors.white,
    error: SP.negativeSoft,
  );
  return ThemeData(
    useMaterial3: true,
    colorScheme: cs,
    scaffoldBackgroundColor: SP.dark0,
    appBarTheme: const AppBarTheme(
      backgroundColor: SP.dark0,
      foregroundColor: Colors.white,
      elevation: 0,
      titleTextStyle: TextStyle(
          color: Colors.white, fontSize: 17, fontWeight: FontWeight.w600),
      iconTheme: IconThemeData(color: Colors.white, size: 22),
    ),
    sliderTheme: const SliderThemeData(
      activeTrackColor: SP.accent,
      thumbColor: Colors.white,
      inactiveTrackColor: SP.dark3,
      trackHeight: 3,
    ),
    switchTheme: SwitchThemeData(
      thumbColor: WidgetStateProperty.all(Colors.white),
      trackColor: WidgetStateProperty.resolveWith(
          (s) => s.contains(WidgetState.selected) ? SP.positive : SP.dark3),
    ),
    progressIndicatorTheme:
        const ProgressIndicatorThemeData(color: SP.accent),
    bottomSheetTheme: const BottomSheetThemeData(
      backgroundColor: SP.dark1,
      shape: RoundedRectangleBorder(
          borderRadius: BorderRadius.vertical(top: Radius.circular(16))),
    ),
  );
}

/// iOS 风格分段控件 (ModeSegmentedControl) — 深色药丸轨道 + 白色选中块
class SPSegmented<T> extends StatelessWidget {
  const SPSegmented({
    super.key,
    required this.items,
    required this.selected,
    required this.onChanged,
    this.dark = true,
  });
  final List<(T, String)> items;
  final T selected;
  final ValueChanged<T> onChanged;
  final bool dark;

  @override
  Widget build(BuildContext context) {
    return Container(
      height: 32,
      decoration: BoxDecoration(
        color: dark ? const Color(0x59000000) : SP.fill,
        borderRadius: BorderRadius.circular(16),
      ),
      padding: const EdgeInsets.all(2),
      child: Row(
        mainAxisSize: MainAxisSize.min,
        children: [
          for (final (v, label) in items)
            GestureDetector(
              onTap: () => onChanged(v),
              child: AnimatedContainer(
                duration: const Duration(milliseconds: 180),
                padding:
                    const EdgeInsets.symmetric(horizontal: 18, vertical: 5),
                decoration: BoxDecoration(
                  color: v == selected
                      ? Colors.white
                      : Colors.transparent,
                  borderRadius: BorderRadius.circular(14),
                ),
                child: Text(
                  label,
                  style: TextStyle(
                    color: v == selected
                        ? SP.ink
                        : (dark ? Colors.white : SP.inkSub),
                    fontSize: 13,
                    fontWeight: FontWeight.w600,
                    letterSpacing: 0.3,
                  ),
                ),
              ),
            ),
        ],
      ),
    );
  }
}

/// 圆形图标按钮 — 取景工具条控件 (torch/colorMode/zoom)
class SPToolButton extends StatelessWidget {
  const SPToolButton({
    super.key,
    required this.child,
    required this.onTap,
    this.active = false,
    this.size = 38,
  });
  final Widget child;
  final VoidCallback? onTap;
  final bool active;
  final double size;

  @override
  Widget build(BuildContext context) {
    return GestureDetector(
      onTap: onTap,
      child: Container(
        width: size, height: size,
        alignment: Alignment.center,
        decoration: BoxDecoration(
          shape: BoxShape.circle,
          color: active
              ? SP.accent.withValues(alpha: 0.28)
              : Colors.white.withValues(alpha: 0.12),
        ),
        child: child,
      ),
    );
  }
}
