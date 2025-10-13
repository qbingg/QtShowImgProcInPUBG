#include "Menu.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    Menu w;
    w.show();
    return a.exec();
}
/*
============================================================================
Git 版本管理流程 (个人项目简化版)
============================================================================

【初始化】
  git init
  git add .
  git commit -m "初始版本"
  git tag -a v1.0.0 -m "初始版本描述"

【日常开发】
  1. 直接在主分支开发：
     git add .
     git commit -m "功能描述"

  2. 小修复/优化：
     git add .
     git commit -m "修复：问题描述"
     git tag -a v1.0.1 -m "修复：问题描述"  # 自动指向最新commit

    （commit描述：在 git log 中显示，记录代码变更内容
        tag描述：在 git tag -n 和 git show <tag> 中显示，记录版本发布说明
        # 如果觉得重复，可以用相同描述
        git commit -m "修复窗口位置不对应问题"
        git tag -a v1.0.1 -m "修复窗口位置不对应问题"
        ）

  3. 新功能完成：
     git tag -a v1.1.0 -m "新增：功能描述"  # 自动指向最新commit

【版本回退】
  1. 查看历史：
     git log --oneline --graph --decorate --all

  2. 彻底回退到某个版本：
     git reset --hard <commit_hash或tag>
     # 例：git reset --hard v1.0.1

  3. 恢复误删（后悔药）：
     git reflog
     git reset --hard <commit_hash>

【重要命令】
  - 查看状态: git status
  - 查看分支: git branch -v
  - 查看标签: git tag -n
  - 查看历史: git log --oneline --graph --decorate
  - 比较差异: git diff

【版本号规范】
  v主版本.次版本.修订号
  - 主版本: 不兼容的API修改
  - 次版本: 向下兼容的功能性新增
  - 修订号: 向下兼容的问题修正

【当前版本】
  v1.0.0 - 基础截图和灰度显示
  v1.0.1 - 修复窗口位置和崩溃问题


*/
