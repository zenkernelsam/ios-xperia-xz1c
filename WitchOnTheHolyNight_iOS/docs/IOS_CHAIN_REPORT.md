# iOS 段无人值守结果

- 运行时间：2026-09-17 14:41:57
- 静态库：已就绪
- 链条结果：失败
- 失败阶段：阶段 B：build_app.sh ios
- IPA：未执行

## 产物


## 关键日志

- 引擎构建：`work/logs/engine_ios_release.log`
- 链条全程：`work/logs/chain_ios_pipeline.log`

## 尾部摘要（最后 30 行）

```
This will become an error in a future version of Flutter. Please contact the plugin maintainers to request Swift Package Manager adoption.
════════════════════════════════════════════════════════════════════════════════
No valid code signing certificates were found
You can connect to your Apple Developer account by signing in with your Apple ID
in Xcode and create an iOS Development Certificate as well as a Provisioning 
Profile for your project by:
  1- Open the Flutter project's Xcode target with
       open ios/Runner.xcworkspace
  2- Select the 'Runner' project in the navigator then the 'Runner' target
     in the project settings
  3- Make sure a 'Development Team' is selected under Signing & Capabilities > Team. 
     You may need to:
         - Log in with your Apple ID in Xcode first
         - Ensure you have a valid unique Bundle ID
         - Register your device with your Apple Developer Account
         - Let Xcode automatically provision a profile for your app
  4- Build or run your project again
  5- Trust your newly created Development Certificate on your iOS device
     via Settings > General > Device Management > [your new certificate] > Trust

For more information, please visit:
  https://developer.apple.com/library/content/documentation/IDEs/Conceptual/
  AppDistributionGuide/MaintainingCertificates/MaintainingCertificates.html

Or run on an iOS simulator without code signing
════════════════════════════════════════════════════════════════════════════════
No development certificates available to code sign app for device deployment
[14:41:57] iOS App 构建失败（见上方日志）

===== 阶段 D：写报告 + git 备份 =====

```
