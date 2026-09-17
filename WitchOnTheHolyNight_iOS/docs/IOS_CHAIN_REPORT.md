# iOS 段无人值守结果

- 运行时间：2026-09-17 14:27:12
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
    /Users/ciscohe/.local/share/mise/installs/ruby/3.3.9/lib/ruby/gems/3.3.0/gems/molinillo-0.8.0/lib/molinillo/resolution.rb:182:in `resolve'
    /Users/ciscohe/.local/share/mise/installs/ruby/3.3.9/lib/ruby/gems/3.3.0/gems/molinillo-0.8.0/lib/molinillo/resolver.rb:43:in `resolve'
    /Users/ciscohe/.local/share/mise/installs/ruby/3.3.9/lib/ruby/gems/3.3.0/gems/cocoapods-1.16.2/lib/cocoapods/resolver.rb:94:in `resolve'
    /Users/ciscohe/.local/share/mise/installs/ruby/3.3.9/lib/ruby/gems/3.3.0/gems/cocoapods-1.16.2/lib/cocoapods/installer/analyzer.rb:1082:in `block in resolve_dependencies'
    /Users/ciscohe/.local/share/mise/installs/ruby/3.3.9/lib/ruby/gems/3.3.0/gems/cocoapods-1.16.2/lib/cocoapods/user_interface.rb:64:in `section'
    /Users/ciscohe/.local/share/mise/installs/ruby/3.3.9/lib/ruby/gems/3.3.0/gems/cocoapods-1.16.2/lib/cocoapods/installer/analyzer.rb:1080:in `resolve_dependencies'
    /Users/ciscohe/.local/share/mise/installs/ruby/3.3.9/lib/ruby/gems/3.3.0/gems/cocoapods-1.16.2/lib/cocoapods/installer/analyzer.rb:125:in `analyze'
    /Users/ciscohe/.local/share/mise/installs/ruby/3.3.9/lib/ruby/gems/3.3.0/gems/cocoapods-1.16.2/lib/cocoapods/installer.rb:422:in `analyze'
    /Users/ciscohe/.local/share/mise/installs/ruby/3.3.9/lib/ruby/gems/3.3.0/gems/cocoapods-1.16.2/lib/cocoapods/installer.rb:244:in `block in resolve_dependencies'
    /Users/ciscohe/.local/share/mise/installs/ruby/3.3.9/lib/ruby/gems/3.3.0/gems/cocoapods-1.16.2/lib/cocoapods/user_interface.rb:64:in `section'
    /Users/ciscohe/.local/share/mise/installs/ruby/3.3.9/lib/ruby/gems/3.3.0/gems/cocoapods-1.16.2/lib/cocoapods/installer.rb:243:in `resolve_dependencies'
    /Users/ciscohe/.local/share/mise/installs/ruby/3.3.9/lib/ruby/gems/3.3.0/gems/cocoapods-1.16.2/lib/cocoapods/installer.rb:162:in `install!'
    /Users/ciscohe/.local/share/mise/installs/ruby/3.3.9/lib/ruby/gems/3.3.0/gems/cocoapods-1.16.2/lib/cocoapods/command/install.rb:52:in `run'
    /Users/ciscohe/.local/share/mise/installs/ruby/3.3.9/lib/ruby/gems/3.3.0/gems/claide-1.1.0/lib/claide/command.rb:334:in `run'
    /Users/ciscohe/.local/share/mise/installs/ruby/3.3.9/lib/ruby/gems/3.3.0/gems/cocoapods-1.16.2/lib/cocoapods/command.rb:52:in `run'
    /Users/ciscohe/.local/share/mise/installs/ruby/3.3.9/lib/ruby/gems/3.3.0/gems/cocoapods-1.16.2/bin/pod:55:in `<top (required)>'
    /Users/ciscohe/.local/share/mise/installs/ruby/3.3.9/bin/pod:32:in `load'
    /Users/ciscohe/.local/share/mise/installs/ruby/3.3.9/bin/pod:32:in `<main>'

Error output from CocoaPods:
↳

    [!] Automatically assigning platform `iOS` with version `13.0` on target `Runner` because no platform was specified. Please specify a platform for this target in your Podfile. See `https://guides.cocoapods.org/syntax/podfile.html#platform`.

Error: The plugin "flutter_engine_bridge" requires a higher minimum iOS deployment version than your application is targeting.
To build, increase your application's deployment target to at least 15.0 as described at https://flutter.dev/to/ios-deploy
Error running pod install
[14:27:12] iOS App 构建失败（见上方日志）

===== 阶段 D：写报告 + git 备份 =====

```
