#!/usr/bin/env ruby
# frozen_string_literal: true

# =============================================================================
# NeetAndAngel iOS 移植 · 把 game/ 以「文件夹引用」挂进 Xcode 工程
# -----------------------------------------------------------------------------
# 交接文档 §7.3 方案 A 要求在 Xcode 图形界面里把 game 文件夹拖进 Runner 工程
# 并选 “Create folder references”。真机上要复现、要回滚、要交给别人做，靠手工
# 拖拽都不靠谱，所以这里用 xcodeproj gem 把它脚本化。
#
# 为什么必须是「文件夹引用」而不是「group」：
#   group（黄色文件夹）只登记每个文件，6300 个文件会把 pbxproj 撑成几万行，
#   而且新增资源必须同步改工程文件；folder reference（蓝色文件夹）只登记
#   一个目录，构建时整棵目录树原样拷进 Runner.app/game/，目录结构与磁盘完全
#   一致，正好匹配 Dart 侧按路径直接读文件的方式。
#
# 用法
#   ruby tools/add_game_folder_reference.rb add     # 挂上（幂等）
#   ruby tools/add_game_folder_reference.rb remove  # 摘掉，出小体积 IPA
#   ruby tools/add_game_folder_reference.rb status  # 只看当前状态
# =============================================================================

require 'xcodeproj'

PROJECT_PATH = File.expand_path('../app/ios/Runner.xcodeproj', __dir__)
TARGET_NAME = 'Runner'
FOLDER_NAME = 'game'
# 相对于 SOURCE_ROOT（即 app/ios/）的路径：app/ios/../../game
#  => <主工作区>/game
RELATIVE_PATH = '../../game'

def open_project
  abort "[ERROR] 找不到工程: #{PROJECT_PATH}" unless Dir.exist?(PROJECT_PATH)
  Xcodeproj::Project.open(PROJECT_PATH)
end

def runner_target(project)
  target = project.targets.find { |candidate| candidate.name == TARGET_NAME }
  abort "[ERROR] 工程里没有名为 #{TARGET_NAME} 的 target" if target.nil?
  target
end

def existing_reference(project)
  project.main_group.files.find do |file|
    file.path == RELATIVE_PATH && file.last_known_file_type == 'folder'
  end
end

def existing_build_file(target, reference)
  return nil if reference.nil?
  target.resources_build_phase.files.find { |bf| bf.file_ref == reference }
end

def report(target, project)
  reference = existing_reference(project)
  build_file = existing_build_file(target, reference)
  puts "工程        : #{PROJECT_PATH}"
  puts "目标        : #{TARGET_NAME} (Resources 构建阶段)"
  puts "文件夹引用  : #{reference ? "已挂载 -> #{reference.path}" : '未挂载'}"
  puts "参与拷贝    : #{build_file ? '是' : '否'}"
  puts "解析后目录  : #{File.expand_path(RELATIVE_PATH, File.dirname(PROJECT_PATH))}"
  reference && build_file
end

def add(project)
  target = runner_target(project)
  if report(target, project)
    puts '已是挂载状态，无需改动。'
    return
  end

  # 显式构造 PBXFileReference 而不用 group.new_reference：
  # 后者会按路径猜文件类型，对目录可能生成 group，语义就不是
  # 「整目录原样拷贝」了。这里逐字段写死，行为完全确定。
  reference = project.new(Xcodeproj::Project::Object::PBXFileReference)
  reference.name = FOLDER_NAME
  reference.path = RELATIVE_PATH
  reference.source_tree = '<group>'
  reference.last_known_file_type = 'folder'
  project.main_group.children << reference

  build_file = project.new(Xcodeproj::Project::Object::PBXBuildFile)
  build_file.file_ref = reference
  target.resources_build_phase.files << build_file

  project.save
  puts '已挂载：'
  report(target, open_project)
end

def remove(project)
  target = runner_target(project)
  reference = existing_reference(project)
  abort '当前未挂载，无需移除。' if reference.nil?

  build_file = existing_build_file(target, reference)
  target.resources_build_phase.files.delete(build_file) if build_file
  project.main_group.children.delete(reference)
  reference.remove_from_project

  project.save
  puts '已移除文件夹引用：'
  report(target, open_project)
end

case ARGV.first
when 'add'    then add(open_project)
when 'remove' then remove(open_project)
when 'status' then report(runner_target(open_project), open_project)
else
  abort "用法: ruby #{__FILE__} {add|remove|status}"
end
