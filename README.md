# 简易音乐播放器（C 版本）—— 歌曲管理

数据结构课程作业 **“作业1 - 线性表 - 模仿 QQ 音乐播放器”** 的完整实现。

程序按照《C版本-音乐播放器实现步骤》的阶段组织，用 C11 编写，是一个菜单驱动的控制台音乐播放器：

- **单链表** 管理歌曲库：添加、删除、修改、查询、显示、按名称排序；
- **链式队列** 管理播放队列：入队、出队播放、显示、清空、随机打乱；
- **链式栈** 管理播放历史：播放即入栈，可查看，并提供了重播最近一首、清空历史的扩展菜单。

> 这里的“播放”是**模拟播放**：在控制台显示名称、歌手和专辑，并把歌曲压入播放历史，
> 不读取、不解码真正的音频文件。歌曲数据保存在内存中，退出后不保留。

## 功能清单

### 歌曲管理（单链表）

- 添加歌曲：尾插法插入链表，允许同名歌曲；
- 删除歌曲：按歌曲名称精确匹配，删除第一首匹配的歌曲并 `free` 节点；
- 修改歌曲：可分别修改名称、歌手、专辑；某项**直接回车即保留原值**；
- 查询歌曲：按名称精确匹配，显示歌曲的完整信息；
- 显示所有歌曲：按当前链表顺序带序号显示；
- 按名称排序：稳定的冒泡排序，按 `strcmp` 字节序升序。

### 播放队列管理（链式队列，FIFO）

- 将歌曲加入播放队列：输入名称，从歌曲库找到后把**歌曲副本**插入队尾；
- 显示播放队列：先进先出的待播放顺序与数量；
- 清空播放队列：释放所有队列节点；
- 随机打乱播放队列：Fisher-Yates 洗牌，只改变待播放顺序，不增不减歌曲。

### 播放历史查看（链式栈，LIFO）

- 每次播放（队首播放或随机播放）都会把歌曲压入栈顶；
- 主菜单 `3` 直接查看播放历史：从栈顶开始显示，**最近播放的歌曲排在最前**，查看不会删除记录；
- 扩展功能 `6`：重播最近一首——栈顶出栈，并把该歌曲重新加入播放队列队尾；
- 扩展功能 `7`：清空播放历史——释放所有历史节点。

### 播放功能

- 播放歌曲：从队列队头出队并模拟播放，随后记入播放历史；
- 随机播放：从整个歌曲库等概率随机选一首歌模拟播放并记入历史，**不改变播放队列**。

### 健壮性

- 所有 `malloc` 都检查返回值，内存不足时给出提示而不是崩溃；
- 统一使用 `fgets` 整行读取，避免 `scanf` 残留换行导致菜单错位；
- 空行、非数字、带多余字符、超出范围的菜单输入都会提示并要求重新输入；
- 歌曲名称/歌手/专辑拒绝空内容、纯空白和过长内容；允许包含空格；
- 兼容 `\n`、`\r\n` 两种换行；标准输入结束（EOF）时从任意菜单安全退出；
- 正常退出与 EOF 退出都会释放歌曲链表、播放队列、播放历史中的全部动态内存。

## 菜单与操作

主菜单（`1`~`5`、`0` 与文档的菜单一致；`6`、`7` 为文档之外追加的扩展项）：

| 编号 | 功能 | 说明 |
| --- | --- | --- |
| `1` | 歌曲管理 | 进入歌曲管理子菜单 |
| `2` | 播放队列管理 | 进入播放队列子菜单 |
| `3` | 播放历史查看 | 直接显示播放历史，最近播放的排在最前 |
| `4` | 播放歌曲（从队列中播放） | 队首出队 → 模拟播放 → 压入历史 |
| `5` | 随机播放（从歌曲列表中随机选择） | 从歌曲库随机选一首 → 模拟播放 → 压入历史 |
| `6` | 重播最近一首（出栈并重新入队） | 扩展：历史栈顶出栈，重新加入播放队列队尾 |
| `7` | 清空播放历史 | 扩展：释放全部历史记录 |
| `0` | 退出程序 | 释放全部动态内存后退出 |

歌曲管理子菜单：`1` 添加歌曲、`2` 删除歌曲、`3` 修改歌曲、`4` 查询歌曲、
`5` 显示所有歌曲、`6` 按名称排序、`0` 返回主菜单。

播放队列管理子菜单：`1` 添加歌曲到播放队列、`2` 显示播放队列、
`3` 清空播放队列、`4` 随机打乱播放队列、`0` 返回主菜单。

### 上手示例

1. 主菜单输入 `1` 进入歌曲管理，选择 `1`，依次输入歌曲名称“七里香”、歌手“周杰伦”、专辑“七里香”；
   再添加“晴天”“夜曲”，选择 `5` 查看歌曲列表，`0` 返回。
2. 主菜单输入 `2` 进入播放队列管理，选择 `1`，按名称把“七里香”“晴天”加入队列；
   选择 `2` 查看队列顺序，`0` 返回。
3. 主菜单输入 `4` 两次：先播放“七里香”，再播放“晴天”（先进先出）。
4. 主菜单输入 `3`：播放历史直接显示“晴天”在最前、“七里香”在后。
5. 主菜单输入 `5`：从三首歌中随机选一首播放，并记入历史（不改变队列）。
6. 主菜单输入 `6`：把最近播放的“晴天”从历史出栈并重新加入播放队列队尾。
7. 主菜单输入 `0` 退出。

## 文档步骤与代码对照

代码按照《C版本-音乐播放器实现步骤》的阶段顺序组织，单文件内用分隔注释标明每个阶段。
类型名、函数名与文档附录的函数清单保持一致。

| 文档阶段 | 内容 | 实现位置（`music-play/music_player.c`） |
| --- | --- | --- |
| 第一阶段 1.1 | 创建项目文件 | `music-play/music_player.c` |
| 第一阶段 1.2 | 头文件 | `stdio.h`、`stdlib.h`、`string.h`、`time.h`，另加 `ctype.h`、`errno.h` 用于输入校验 |
| 第一阶段 1.3 | 常量定义 | `MAX_NAME_LEN`、`MAX_ARTIST_LEN`、`MAX_ALBUM_LEN`（均为 100） |
| 第二阶段 2.1 | 歌曲信息结构体 | `Song`（`name`、`artist`、`album`） |
| 第二阶段 2.2 | 链表节点结构体 | `ListNode`（`song`、`next`） |
| 第二阶段 2.3 | 队列节点与队列结构体 | `QueueNode`、`Queue`（`front` / `rear` / `size`） |
| 第二阶段 2.4 | 栈节点与栈结构体 | `StackNode`、`Stack`（`top` / `size`） |
| 第三阶段 3.1 | 创建链表节点 | `createListNode()` |
| 第三阶段 3.2 | 添加歌曲到链表 | `addSongToList()`（尾插法） |
| 第三阶段 3.3 | 查找歌曲 | `findSongInList()` |
| 第三阶段 3.4 | 删除歌曲 | `deleteSongFromList()` |
| 第三阶段 3.5 | 显示所有歌曲 | `displayAllSongs()` |
| 第三阶段 3.6 | 修改歌曲信息（可选） | `modifySongInList()`：空输入保留原值，已实现 |
| 第三阶段 3.7 | 按名称排序（可选） | `sortSongsByName()`：稳定冒泡排序，已实现 |
| 第三阶段 | 释放链表 | `freeSongList()` |
| 第四阶段 4.1 | 队列初始化 | `initQueue()` |
| 第四阶段 4.2 | 入队 | `enqueue()` |
| 第四阶段 4.3 | 出队 | `dequeue()` |
| 第四阶段 4.4 | 显示队列 | `displayQueue()` |
| 第四阶段 4.5 | 清空队列 | `clearQueue()` |
| 第五阶段 5.1 | 栈初始化 | `initStack()` |
| 第五阶段 5.2 | 入栈 | `push()` |
| 第五阶段 5.3 | 出栈 | `pop()` |
| 第五阶段 5.4 | 显示栈（播放历史） | `displayStack()` |
| 第五阶段 5.5 | 清空栈 | `clearStack()` |
| 第六阶段 6.1 | 输入歌曲信息 | `inputSong()`、`promptField()`、`readLine()` |
| 第六阶段 6.2 | 获取链表长度 | `getListLength()` |
| 第六阶段 6.3 | 随机选择歌曲 / 随机打乱队列 | `getRandomSong()`、`randomIndex()`；文档同节的 `shuffleQueue()` 放在第四阶段的队列操作区，使用 Fisher-Yates 洗牌 |
| 第六阶段 | 输入校验与辅助显示 | `readMenuChoice()`、`isBlankString()`、`printSongInfo()`、`printNowPlaying()`、`addSongToQueue()`、`playNextFromQueue()`、`playRandomSong()` |
| 第七阶段 7.1 | 主菜单 | `showMainMenu()`、`main()` 中的主循环 |
| 第七阶段 7.2 | 子菜单 | `showSongMenu()` / `showQueueMenu()`、`songManagementMenu()` / `queueManagementMenu()` |
| 第八阶段 | 主程序整合 | `main()`：初始化 → 循环处理菜单 → 统一释放内存 |
| 第九阶段 | 测试和调试 | `tests/test_music_player.py`（14 项黑盒回归测试） |
| 附录 | 代码结构参考 | 函数按文档附录命名；`getRandomSong()` 返回 `const Song *`，`push()` / `pop()` 返回 `int` 表示是否成功，便于边界检查 |

在文档要求之外补充的工程化细节：

- 修改歌曲时先写入临时副本，三项输入全部完成后再写回节点，中途 EOF 不会产生半截修改；
- 队列、栈保存歌曲副本而非链表节点指针，修改/删除歌曲库中的歌曲不会破坏已入队或已播放的记录；
- 排序只在严格大于时交换，因此是稳定排序；
- 随机数用拒绝采样消除 `rand() % n` 的取模偏差；
- 随机打乱使用临时指针数组 + Fisher-Yates，分配失败时原队列保持不变；
- 输入使用整行缓冲并丢弃超长行的剩余部分，超长输入不会拆成多次菜单操作；
- 提供 14 项黑盒自动化测试，以及 GitHub Actions CI（Ubuntu GCC + AddressSanitizer/UBSan）。

### 与文档示例代码的差异说明

- 文档的**主菜单描述**中，选项 `5` 是“随机播放（从歌曲列表中随机选择）”，但第八阶段示例 `main()` 的 `case 5` 误调用了 `shuffleQueue(&playQueue)`；文档附录也列出了 `getRandomSong`。本实现按主菜单描述和 `getRandomSong` 的意图，让选项 `5` 从歌曲库随机选歌播放并记入历史，不打乱队列；`shuffleQueue` 仍保留在播放队列子菜单的选项 `4`。
- 文档只给出了歌曲管理和播放队列两个子菜单。本实现在不改变主菜单 `0`~`5` 的前提下，增加了 `6` 重播最近一首、`7` 清空播放历史两个扩展项，使文档要求实现的 `pop()` / `clearStack()` 也能直接在菜单中使用。
- 文档第八阶段示例使用 `scanf` + `getchar()` 读取菜单；本实现改用 `fgets` 整行读取并用 `strtol` 校验，避免残留字符或非法输入导致菜单错位。

## 目录结构

```text
music-player/
├── .github/
│   └── workflows/
│       └── ci.yml                  # 编译 + 自动化测试（含内存/未定义行为检查）
├── music-play/
│   └── music_player.c              # 完整源代码（C11，单文件）
├── tests/
│   └── test_music_player.py        # 黑盒回归测试（Python 3 标准库）
├── .gitignore
└── README.md
```

## 编译与运行

需要支持 C11 的 GCC 或 Clang。下面的命令在仓库根目录执行（也可以按文档进入 `music-play`
目录后把源文件路径换成 `music_player.c`）。

### 中文 Windows（GBK 控制台，与作业文档的命令一致）

源文件是 UTF-8 编码；用 `-fexec-charset=GBK` 生成适合中文 Windows 默认控制台（代码页 936）的输出：

```powershell
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 -fexec-charset=GBK music-play/music_player.c -o music_player.exe
.\music_player.exe
```

最简命令（与文档相同，先进入 `music-play` 目录）：

```powershell
cd music-play
gcc music_player.c -o music_player.exe -fexec-charset=GBK
.\music_player.exe
```

### UTF-8 终端 / Linux / macOS

Windows Terminal、VS Code 集成终端等使用 UTF-8（代码页 65001）的终端，或 Linux/macOS，不要加
`-fexec-charset=GBK`：

```powershell
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 music-play/music_player.c -o music_player.exe
.\music_player.exe
```

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 music-play/music_player.c -o music_player
./music_player
```

> 不确定该用哪个构建？在终端执行 `chcp`：代码页 `936` 用 GBK 构建，`65001` 用 UTF-8 构建。
> 如果 GBK 构建在 UTF-8 终端里显示乱码，或 UTF-8 构建在 936 控制台里显示乱码，就是构建编码与终端编码不匹配。

## 自动化测试

测试脚本用管道模拟键盘输入，检查输出中的歌曲顺序、队列 FIFO、历史 LIFO、提示信息与退出状态。
只需要 Python 3 标准库，不需要安装任何第三方包。

```powershell
# Windows：先编译 UTF-8 版本
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -O2 music-play/music_player.c -o build/music_player.exe
python tests/test_music_player.py build/music_player.exe

# 也可以验证 GBK 版本
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -O2 -fexec-charset=GBK music-play/music_player.c -o build/music_player_gbk.exe
python tests/test_music_player.py --encoding gbk build/music_player_gbk.exe
```

```bash
# Linux / macOS
mkdir -p build
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -O2 music-play/music_player.c -o build/music_player
python3 tests/test_music_player.py build/music_player
```

本地验证结果（Windows，GCC 8.1.0，MinGW-w64）：

```text
UTF-8 构建：14 个测试，14 通过，0 失败
GBK   构建：14 个测试，14 通过，0 失败
```

测试覆盖：空歌曲库/空队列/空历史、添加/查询/显示、输入校验、非法菜单输入、
修改（空输入保留原值、改名）、删除头/中/尾节点、按名称排序、带空格歌名与 CRLF 输入、
队列 FIFO 与重复入队、队列清空、队列随机打乱不丢歌、播放历史 LIFO、重播出栈再入队、
历史清空、随机播放、队列/历史保存副本、任意位置 EOF 正常退出。

CI 配置见 [`.github/workflows/ci.yml`](.github/workflows/ci.yml)：在 Ubuntu 上使用
`gcc -fsanitize=address,undefined` 构建并运行同一套测试。

## 设计说明

```text
歌曲库（单链表）   head → [Song|next] → [Song|next] → ... → NULL

播放队列（队列）   front → [Song|next] → ... → [Song|next] → NULL
                     ↑ 出队（播放）              ↑ 入队（队尾）      rear

播放历史（栈）     top → [Song|next] → ... → NULL
                     ↑ 入栈（最近播放）/ 出栈（重播）
```

- 歌曲库是“全部歌曲”；队列是“待播放”；栈是“已经播放过”。
- 三者相互独立：删除或修改歌曲库中的歌曲不会改变队列/历史中保存的副本。
- 每次出队播放或随机播放后都会压栈；因此历史条数等于成功播放的次数。
- 退出时依次 `freeSongList`、`clearQueue`、`clearStack`，释放全部动态内存。
