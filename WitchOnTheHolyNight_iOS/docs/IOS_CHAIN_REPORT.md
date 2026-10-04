# iOS 段无人值守结果

- 运行时间：2026-10-04 16:04:09
- 静态库：已就绪
- 链条结果：失败
- 失败阶段：阶段 B：build_app.sh ios
- IPA：未执行

## 产物

- `WitchOnTheHolyNight_1.0.60.ipa`（1.1G）
- `WitchOnTheHolyNight_1.0.62.ipa`（1.1G）
- `WitchOnTheHolyNight_1.0.64.ipa`（1.1G）
- `WitchOnTheHolyNight_1.0.66.ipa`（1.1G）
- `WitchOnTheHolyNight_1.0.68.ipa`（1.1G）
- `WitchOnTheHolyNight_1.0.70.ipa`（1.1G）
- `WitchOnTheHolyNight_1.0.72.ipa`（1.1G）
- `WitchOnTheHolyNight-lite_1.0.61.ipa`（ 63M）
- `WitchOnTheHolyNight-lite_1.0.63.ipa`（ 63M）
- `WitchOnTheHolyNight-lite_1.0.65.ipa`（ 63M）
- `WitchOnTheHolyNight-lite_1.0.67.ipa`（ 63M）
- `WitchOnTheHolyNight-lite_1.0.69.ipa`（ 63M）
- `WitchOnTheHolyNight-lite_1.0.71.ipa`（ 63M）
- `WitchOnTheHolyNight-lite_1.0.73.ipa`（ 63M）

## 关键日志

- 引擎构建：`work/logs/engine_ios_release.log`
- 链条全程：`work/logs/chain_ios_pipeline.log`

## 尾部摘要（最后 30 行）

```
Build description path: /Users/ciscohe/Desktop/Patch/WitchOnTheHolyNight_iOS/app/ios/build/ios_dd/Build/Intermediates.noindex/XCBuildData/e59df69bab65a8772b81f5d347210843.xcbuilddata
ClangStatCache /Applications/Xcode.app/Contents/Developer/Toolchains/XcodeDefault.xctoolchain/usr/bin/clang-stat-cache /Applications/Xcode.app/Contents/Developer/Platforms/iPhoneOS.platform/Developer/SDKs/iPhoneOS26.2.sdk /Users/ciscohe/Desktop/Patch/WitchOnTheHolyNight_iOS/app/ios/build/ios_dd/SDKStatCaches.noindex/iphoneos26.2-23C57-dc75598d0054f22ec865fa860f139d723794476bd08197c3e2abd9bb477ef7f7.sdkstatcache
    cd /Users/ciscohe/Desktop/Patch/WitchOnTheHolyNight_iOS/app/ios
    /Applications/Xcode.app/Contents/Developer/Toolchains/XcodeDefault.xctoolchain/usr/bin/clang-stat-cache /Applications/Xcode.app/Contents/Developer/Platforms/iPhoneOS.platform/Developer/SDKs/iPhoneOS26.2.sdk -o /Users/ciscohe/Desktop/Patch/WitchOnTheHolyNight_iOS/app/ios/build/ios_dd/SDKStatCaches.noindex/iphoneos26.2-23C57-dc75598d0054f22ec865fa860f139d723794476bd08197c3e2abd9bb477ef7f7.sdkstatcache

Ld /Users/ciscohe/Desktop/Patch/WitchOnTheHolyNight_iOS/app/ios/build/ios_dd/Build/Products/Release-iphoneos/flutter_engine_bridge/flutter_engine_bridge.framework/flutter_engine_bridge normal (in target 'flutter_engine_bridge' from project 'Pods')
    cd /Users/ciscohe/Desktop/Patch/WitchOnTheHolyNight_iOS/app/ios/Pods
    /Applications/Xcode.app/Contents/Developer/Toolchains/XcodeDefault.xctoolchain/usr/bin/clang -Xlinker -reproducible -target arm64-apple-ios15.0 -dynamiclib -isysroot /Applications/Xcode.app/Contents/Developer/Platforms/iPhoneOS.platform/Developer/SDKs/iPhoneOS26.2.sdk -Os -L/Users/ciscohe/Desktop/Patch/WitchOnTheHolyNight_iOS/app/ios/build/ios_dd/Build/Intermediates.noindex/EagerLinkingTBDs/Release-iphoneos -L/Users/ciscohe/Desktop/Patch/WitchOnTheHolyNight_iOS/app/ios/build/ios_dd/Build/Products/Release-iphoneos/flutter_engine_bridge -L/Users/ciscohe/Desktop/Patch/WitchOnTheHolyNight_iOS/app/ios/.symlinks/plugins/flutter_engine_bridge/ios/Libs -L/var/run/com.apple.security.cryptexd/mnt/com.apple.MobileAsset.MetalToolchain-v17.3.7003.10.OXKJAa/Metal.xctoolchain/usr/lib/swift/iphoneos -L/Applications/Xcode.app/Contents/Developer/Platforms/iPhoneOS.platform/Developer/SDKs/iPhoneOS26.2.sdk/usr/lib/swift -F/Users/ciscohe/Desktop/Patch/WitchOnTheHolyNight_iOS/app/ios/build/ios_dd/Build/Intermediates.noindex/EagerLinkingTBDs/Release-iphoneos -F/Users/ciscohe/Desktop/Patch/WitchOnTheHolyNight_iOS/app/ios/build/ios_dd/Build/Products/Release-iphoneos/flutter_engine_bridge -F/Users/ciscohe/Developer/flutter/bin/cache/artifacts/engine/ios-release/Flutter.xcframework/ios-arm64 -filelist /Users/ciscohe/Desktop/Patch/WitchOnTheHolyNight_iOS/app/ios/build/ios_dd/Build/Intermediates.noindex/Pods.build/Release-iphoneos/flutter_engine_bridge.build/Objects-normal/arm64/flutter_engine_bridge.LinkFileList -install_name @rpath/flutter_engine_bridge.framework/flutter_engine_bridge -Xlinker -rpath -Xlinker /usr/lib/swift -Xlinker -rpath -Xlinker @executable_path/Frameworks -Xlinker -rpath -Xlinker @loader_path/Frameworks -dead_strip -Xlinker -object_path_lto -Xlinker /Users/ciscohe/Desktop/Patch/WitchOnTheHolyNight_iOS/app/ios/build/ios_dd/Build/Intermediates.noindex/Pods.build/Release-iphoneos/flutter_engine_bridge.build/Objects-normal/arm64/flutter_engine_bridge_lto.o -Xlinker -dependency_info -Xlinker /Users/ciscohe/Desktop/Patch/WitchOnTheHolyNight_iOS/app/ios/build/ios_dd/Build/Intermediates.noindex/Pods.build/Release-iphoneos/flutter_engine_bridge.build/Objects-normal/arm64/flutter_engine_bridge_dependency_info.dat -fobjc-arc -fobjc-link-runtime -L/Applications/Xcode.app/Contents/Developer/Toolchains/XcodeDefault.xctoolchain/usr/lib/swift/iphoneos -L/usr/lib/swift -Xlinker -add_ast_path -Xlinker /Users/ciscohe/Desktop/Patch/WitchOnTheHolyNight_iOS/app/ios/build/ios_dd/Build/Intermediates.noindex/Pods.build/Release-iphoneos/flutter_engine_bridge.build/Objects-normal/arm64/flutter_engine_bridge.swiftmodule @/Users/ciscohe/Desktop/Patch/WitchOnTheHolyNight_iOS/app/ios/build/ios_dd/Build/Intermediates.noindex/Pods.build/Release-iphoneos/flutter_engine_bridge.build/Objects-normal/arm64/flutter_engine_bridge-linker-args.resp -ObjC -lbz2 -lc++ -lengine_project -lengine_vendors -liconv -lresolv -lxml2 -lz -framework AVFoundation -framework Accelerate -framework AudioToolbox -framework CoreAudio -framework CoreBluetooth -framework CoreFoundation -framework CoreGraphics -framework CoreMedia -framework CoreMotion -framework CoreText -framework CoreVideo -framework Foundation -framework IOSurface -framework Metal -framework OpenGLES -framework QuartzCore -framework Security -framework UIKit -framework VideoToolbox -weak_framework CoreHaptics -weak_framework GameController -force_load /Users/ciscohe/Desktop/Patch/WitchOnTheHolyNight_iOS/app/ios/Pods/../.symlinks/plugins/flutter_engine_bridge/ios/Libs/libengine_project.a -framework Flutter -framework Accelerate -framework AudioToolbox -framework AVFoundation -framework CoreAudio -framework CoreBluetooth -framework CoreFoundation -framework CoreGraphics -framework CoreMedia -framework CoreMotion -framework CoreText -framework CoreVideo -framework Foundation -framework IOSurface -framework Metal -framework OpenGLES -framework QuartzCore -framework Security -framework UIKit -framework VideoToolbox -compatibility_version 1 -current_version 1 -o /Users/ciscohe/Desktop/Patch/WitchOnTheHolyNight_iOS/app/ios/build/ios_dd/Build/Products/Release-iphoneos/flutter_engine_bridge/flutter_engine_bridge.framework/flutter_engine_bridge
ld: warning: search path '/var/run/com.apple.security.cryptexd/mnt/com.apple.MobileAsset.MetalToolchain-v17.3.7003.10.OXKJAa/Metal.xctoolchain/usr/lib/swift/iphoneos' not found
ld: warning: Could not find or use auto-linked framework 'CoreAudioTypes': framework 'CoreAudioTypes' not found
ld: warning: Could not find or use auto-linked framework 'UIUtilities': framework 'UIUtilities' not found
ld: warning: Could not parse or use implicit file '/Applications/Xcode.app/Contents/Developer/Platforms/iPhoneOS.platform/Developer/SDKs/iPhoneOS.sdk/System/Library/Frameworks/SwiftUICore.framework/SwiftUICore.tbd': cannot link directly with 'SwiftUICore' because product being built is not an allowed client of it
Undefined symbols for architecture arm64:
  "(anonymous namespace)::TVPInitDirectSound(int)", referenced from:
      void* std::__1::__thread_proxy[abi:ne200100]<std::__1::tuple<std::__1::unique_ptr<std::__1::__thread_struct, std::__1::default_delete<std::__1::__thread_struct>>, engine_open_game_async::$_0>>(void*) in libengine_project.a[2](engine_api.cpp.o)
ld: symbol(s) not found for architecture arm64
clang: error: linker command failed with exit code 1 (use -v to see invocation)

note: Run script build phase 'Thin Binary' will be run during every build because the option to run the script phase "Based on dependency analysis" is unchecked. (in target 'Runner' from project 'Runner')
note: Run script build phase 'Run Script' will be run during every build because the option to run the script phase "Based on dependency analysis" is unchecked. (in target 'Runner' from project 'Runner')
** BUILD FAILED **


The following build commands failed:
	Ld /Users/ciscohe/Desktop/Patch/WitchOnTheHolyNight_iOS/app/ios/build/ios_dd/Build/Products/Release-iphoneos/flutter_engine_bridge/flutter_engine_bridge.framework/flutter_engine_bridge normal (in target 'flutter_engine_bridge' from project 'Pods')
	Building workspace Runner with scheme Runner and configuration Release
(2 failures)
[16:04:09] iOS App 构建失败（见上方日志）

===== 阶段 D：写报告 + git 备份 =====

```
