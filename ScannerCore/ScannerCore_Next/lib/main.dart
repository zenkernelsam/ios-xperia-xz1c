import 'package:flutter/material.dart';
import 'package:permission_handler/permission_handler.dart';

import 'screens/document_list_screen.dart';
import 'ui/sp_theme.dart';

void main() {
  runApp(const ScannerCoreNextApp());
}

class ScannerCoreNextApp extends StatelessWidget {
  const ScannerCoreNextApp({super.key});

  @override
  Widget build(BuildContext context) {
    return MaterialApp(
      title: 'ScannerCore-Next',
      theme: spLightTheme(),
      darkTheme: spDarkTheme(),
      themeMode: ThemeMode.light,
      home: const _PermissionGate(),
    );
  }
}

/// 启动门: 相机权限 → 文档列表
class _PermissionGate extends StatefulWidget {
  const _PermissionGate();

  @override
  State<_PermissionGate> createState() => _PermissionGateState();
}

class _PermissionGateState extends State<_PermissionGate> {
  @override
  void initState() {
    super.initState();
    _ask();
  }

  Future<void> _ask() async {
    await [Permission.camera].request();
    if (mounted) setState(() {});
  }

  @override
  Widget build(BuildContext context) => const DocumentListScreen();
}
