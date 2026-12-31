# sudoku

C++ 实现的跨平台数独游戏，命令行操作易上手，可以在开发间隙用来放松身心。数百行代码，初学者也可以轻松掌握。
欢迎通过pull request的方式来添加功能或修复缺陷。

## 感谢贡献者

<a href="https://github.com/mayerui/sudoku/graphs/contributors">
  <img src="https://contrib.rocks/image?repo=mayerui/sudoku" />
</a>

## 特性

1. 跨平台/编译器 : Linux/Windows/macOS [![Linux](https://github.com/mayerui/sudoku/actions/workflows/ci-linux.yml/badge.svg)](https://github.com/mayerui/sudoku/actions/workflows/ci-linux.yml) [![Windows](https://github.com/mayerui/sudoku/actions/workflows/ci-windows.yml/badge.svg)](https://github.com/mayerui/sudoku/actions/workflows/ci-windows.yml) [![macOS](https://github.com/mayerui/sudoku/actions/workflows/ci-macos.yml/badge.svg)](https://github.com/mayerui/sudoku/actions/workflows/ci-macos.yml)
2. 多语言：English/中文
3. 无第三方库依赖
4. 控制台运行

## 依赖

1. cmake 3.12及以上
2. C++17

## 构建

```shell
cmake -B build -S .
cmake --build build
```

## 运行

构建步骤生成的 `sudoku` 可执行文件在 `bin` 目录下

```shell
./sudoku  # 直接启动
./sudoku -l filename  # 读取游戏进度文件
./sudoku -h  # 获取帮助信息
```

## 操作说明

- 0 删除已填入数字
- u 撤销上一步操作
- r 重做上一步被撤销的操作
- enter 尝试通关
- esc 退出游戏
- c 开启 / 关闭候选数字提示
- n 切换普通填写模式 / 笔记模式
笔记模式下 1–9 添加/移除笔记，0 清空当前格全部笔记
- u 撤销最近一次有效编辑（支持正式数字与笔记）
- r 重做最近一次被撤销的编辑（支持正式数字与笔记）

### 存档与读档

- 启动时使用 `./sudoku -l <文件名>` 读取存档；存档格式为 `SUDOKU_SAVE_V2`，旧版存档不再兼容。
- 存档会完整保存棋盘、笔记、光标位置、填写/笔记模式、候选提示开关，以及完整的撤销栈与重做栈；读档后 `u` / `r` 的效果与保存前完全一致。
- 新局按 `esc` 保存时，输入一个不存在的文件名即可，已存在的文件不会被覆盖。
- 读档局按 `esc` 保存时可选择：
  - `1` 覆盖原存档：直接覆写本次读入的存档文件；
  - `2` 另存为新文件：输入新文件名，若该文件已存在会提示并要求重新输入，不会静默覆盖；另存成功后，后续覆盖将指向新文件。

### 普通模式

- w 光标上移↑
- a 光标左移←
- s 光标下移↓
- d 光标右移→

### VIM模式

- k 光标上移↑
- h 光标左移←
- j 光标下移↓
- l 光标右移→

## 项目结构

```bash
│--.gitignore  
│--build.bat        // Windows 一键编译脚本  
│--build.sh         // Linux/macOS 一键编译脚本  
│--CMakeLists.txt   // CMake 项目文件  
│--README.md     
└--src              // 源代码目录  
   │--block.cpp     // 数独格子组合类，可代表行、列、九宫格  
   │--block.h  
   │--color.h       // 颜色类  
   │--command.cpp   // 命令类，实现了撤销功能  
   │--command.h     
   │--common.h      // 公共头文件  
   │--input.cpp     // 输入类  
   │--input.h   
   │--main.cpp      // 入口文件  
   │--scene.cpp     // 游戏场景类  
   │--scene.h   
   │--test.cpp      // 测试文件  
   │--test.h  
   └--utility.inl   // 一些实用的全局函数  
```

## 实际验证结果

./bin/sudoku.exe -l practice.save 可加载存档，棋盘与退出时一致

## 实验三：存档与读档完善

### 实验目标

完善存档与读档功能：改用带版本标识的 `SUDOKU_SAVE_V2` 文本格式，完整持久化并恢复棋盘数字与状态、玩家笔记、光标位置、填写/笔记模式、候选提示开关，以及完整的撤销栈与重做栈；读档后继续按 `u` 撤销、`r` 重做，结果与保存前完全一致。

### 实验内容

1. 新版存档格式：首行写入 `SUDOKU_SAVE_V2` 版本标识，不再兼容旧版存档。
2. 完整持久化：每格 `value state noteMask`、光标 `_cur_point`、`_note_mode`、`_show_candidates`、撤销栈 `_vCommand` 与重做栈 `_vRedoCommand`，每条命令均含 `x y preValue curValue preNotes curNotes type`。
3. 读档文件名记录：`CScene` 以 `_loaded_filename` 记录当前读档文件，新局为空。
4. 读档局保存：按 `esc` 保存时可选择「1 覆盖原存档」或「2 另存为新文件」；另存为若文件名已存在会提示重输，不静默覆盖；新局保存保持原版不覆盖已有文件的逻辑。
5. 保存失败处理：`writeSaveFile()` 写盘失败时返回 false 并提示保存失败，不误报保存成功。

### 验证结果

- 生成新局，完成数字填写、笔记切换、模式与候选开关切换及若干次撤销/重做后，按 `esc` 保存并完全退出；再用 `./sudoku -l <文件名>` 读档，棋盘、笔记、光标、模式、候选提示均与保存前一致。
- 读档后连续执行 `u` 与 `r`，撤销/重做结果与保存前完全一致（撤销栈、重做栈均已完整恢复）。
- 读档局覆盖原存档后再次读档内容一致；另存为已存在的文件名会被提示重输，另存为新文件名后再次保存会以新文件作为原存档。
- 旧版存档（无 `SUDOKU_SAVE_V2` 首行）读档时提示加载失败并退出。
