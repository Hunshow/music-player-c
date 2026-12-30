#!/usr/bin/env python3
"""音乐播放器的黑盒回归测试。

通过标准输入向可执行文件发送菜单操作，检查标准输出与退出状态。
只依赖 Python 3 标准库，不依赖第三方包。

用法：
    python tests/test_music_player.py [--encoding utf-8|gbk] [-v] [可执行文件路径]

Windows 上默认使用 build/music_player.exe，Linux/macOS 上默认使用 build/music_player。
默认按 UTF-8 与程序交互；传入 --encoding gbk 可以测试用 -fexec-charset=GBK
编译出的 GBK 版本。
"""

from __future__ import annotations

import os
import re
import subprocess
import sys
import traceback
from pathlib import Path
from typing import Callable


ROOT = Path(__file__).resolve().parent.parent
DEFAULT_BINARY = ROOT / "build" / ("music_player.exe" if os.name == "nt" else "music_player")
TESTS: list[Callable[[Path], None]] = []
VERBOSE = False
ENCODING = "utf-8"


def test(function: Callable[[Path], None]) -> Callable[[Path], None]:
    """把一个测试函数登记到执行列表。"""
    TESTS.append(function)
    return function


def require(condition: bool, message: str, output: str | None = None) -> None:
    """断言条件成立；失败时附带程序输出的最后几十行，方便定位。"""
    if not condition:
        if output is not None:
            message += "\n--- program output (tail) ---\n" + "\n".join(
                output.splitlines()[-60:]
            )
        raise AssertionError(message)


def require_in(output: str, *needles: str) -> None:
    for needle in needles:
        require(needle in output, f"输出中缺少：{needle!r}", output)


def require_not_in(output: str, *needles: str) -> None:
    for needle in needles:
        require(needle not in output, f"输出中不应出现：{needle!r}", output)


def run_session(
    binary: Path,
    *lines: str,
    raw: str | None = None,
    timeout: float = 15.0,
) -> str:
    """运行一次程序。

    普通用法传入若干行（函数会自动补行尾换行）；测试 EOF、CRLF 等场景时用 raw。
    返回解码后的标准输出，并断言退出码为 0、标准错误为空。
    """
    if raw is None:
        text = "\n".join(lines) + ("\n" if lines else "")
    else:
        text = raw

    try:
        completed = subprocess.run(
            [str(binary)],
            input=text.encode(ENCODING),
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            timeout=timeout,
            check=False,
        )
    except subprocess.TimeoutExpired as exc:
        raise AssertionError(f"程序运行超时（{timeout} 秒），可能陷入死循环。") from exc

    output = completed.stdout.decode(ENCODING, errors="replace")
    errors = completed.stderr.decode(ENCODING, errors="replace")
    # Windows 文本模式下 C 运行库会把 "\n" 写成 "\r\n"，统一成 "\n" 再断言。
    output = output.replace("\r\n", "\n").replace("\r", "\n")
    errors = errors.replace("\r\n", "\n").replace("\r", "\n")

    if completed.returncode != 0:
        raise AssertionError(
            f"程序退出码为 {completed.returncode}，应为 0。\n"
            f"标准错误：{errors}\n--- program output (tail) ---\n"
            + "\n".join(output.splitlines()[-60:])
        )
    if errors.strip():
        raise AssertionError(f"程序向标准错误输出了内容：{errors!r}")
    if VERBOSE:
        print(output)
    return output


def table_blocks(output: str, heading: str) -> list[dict[str, object]]:
    """提取指定标题（歌曲列表/播放队列/播放历史）的所有非空表格。

    每个表格返回 {"titles": [...], "text": "原始各行"}。
    空表格只打印一句“××为空！”，不会出现标题分隔线，因此不会出现在结果中。
    """
    marker = f"---------------- {heading} ----------------"
    blocks: list[dict[str, object]] = []
    for part in output.split(marker)[1:]:
        titles: list[str] = []
        rows: list[str] = []
        for line in part.splitlines():
            if line.startswith("共"):
                break
            match = re.match(r"^\s*\d+\s+(\S+)", line)
            if match:
                titles.append(match.group(1))
                rows.append(line)
        blocks.append({"titles": titles, "text": "\n".join(rows)})
    return blocks


def displayed_title_lists(output: str, heading: str) -> list[list[str]]:
    """依次返回每个非空表格中的歌名列表。测试使用的歌名不含空格。"""
    return [block["titles"] for block in table_blocks(output, heading)]


def now_playing_titles(output: str) -> list[str]:
    """按出现顺序返回所有“正在播放”的歌曲名。"""
    return re.findall(r"正在播放 =+\n\s*歌名：([^\n]+)", output)


def now_playing_blocks(output: str) -> list[str]:
    """返回每个“正在播放”块的正文（歌名、歌手、专辑三行）。"""
    return re.findall(
        r"========== 正在播放 ==========\n(.*?)==============================",
        output,
        flags=re.DOTALL,
    )


# ============================================================================
# 歌曲管理（单链表）
# ============================================================================


@test
def test_empty_states_do_not_crash(binary: Path) -> None:
    """所有结构为空时，每个只读/删除类操作都应给出友好提示。"""
    output = run_session(
        binary,
        "1", "2", "3", "4", "5", "6", "0",   # 空歌曲库
        "2", "2", "3", "4", "0",            # 空队列：显示、清空、打乱
        "3",                                 # 查看空历史
        "6",                                 # 空历史不能重播
        "7",                                 # 空历史不能清空
        "4",                                 # 从空队列播放
        "5",                                 # 从空歌曲库随机播放
        "0",
    )
    require_in(
        output,
        "歌曲列表为空，无法删除。",
        "歌曲列表为空，无法修改。",
        "歌曲列表为空，无法查询。",
        "歌曲列表为空，无法排序。",
        "歌曲列表为空！",
        "播放队列为空！",
        "播放队列已经是空的。",
        "播放队列为空，无法打乱！",
        "播放历史为空！",
        "播放历史为空，没有可回退的歌曲。",
        "播放历史已经是空的。",
        "播放队列为空，无法播放。请先在“播放队列管理”中添加歌曲。",
        "歌曲列表为空，无法随机播放。请先添加歌曲。",
        "感谢使用，再见！",
    )
    require_not_in(output, "Traceback", "Segmentation fault")


@test
def test_add_query_and_display(binary: Path) -> None:
    """添加三首歌：保持插入顺序，按歌名查询，查不到时给出提示。"""
    output = run_session(
        binary,
        "1",
        "1", "七里香", "周杰伦", "七里香",
        "1", "晴天", "周杰伦", "叶惠美",
        "1", "夜曲", "周杰伦", "十一月的萧邦",
        "4", "晴天",
        "4", "稻香",
        "5",
        "0", "0",
    )
    require_in(
        output,
        "歌曲《七里香》添加成功！",
        "歌曲《晴天》添加成功！",
        "歌曲《夜曲》添加成功！",
        "共 3 首歌曲",
        "歌名：晴天\n  歌手：周杰伦\n  专辑：叶惠美",
        "未找到歌曲《稻香》。",
    )
    require(
        displayed_title_lists(output, "歌曲列表") == [["七里香", "晴天", "夜曲"]],
        "歌曲列表的显示顺序应与添加顺序一致",
        output,
    )
    require(output.count("找到歌曲：") == 1, "查询晴天应只命中一次", output)


@test
def test_add_input_validation(binary: Path) -> None:
    """添加歌曲时拒绝空内容、纯空白、过长内容，并允许重新输入。"""
    output = run_session(
        binary,
        "1",
        "1",
        "", "   ", "x" * 100, "ValidSong",   # 歌名：空、空白、过长、合法
        "", "ValidArtist",                    # 歌手：空、合法
        "x" * 100, "ValidAlbum",              # 专辑：过长、合法
        "5",
        "0", "0",
    )
    require_in(
        output,
        "输入不能为空，请重新输入。",
        "内容过长（最多 99 字节），请重新输入。",
        "歌曲《ValidSong》添加成功！",
        "共 1 首歌曲",
    )
    require(
        output.count("输入不能为空，请重新输入。") == 3,
        "应出现 3 次空输入提示（歌名为空、歌名纯空白、歌手为空）",
        output,
    )
    require(
        output.count("内容过长（最多 99 字节），请重新输入。") == 2,
        "应出现 2 次过长提示（歌名、专辑）",
        output,
    )
    blocks = table_blocks(output, "歌曲列表")
    require(len(blocks) == 1, "应显示一张歌曲表", output)
    require_in(str(blocks[0]["text"]), "ValidSong", "ValidArtist", "ValidAlbum")


@test
def test_invalid_menu_input_is_rejected(binary: Path) -> None:
    """菜单输入只接受 0~99 的整数；空行、小数、字母、超长行都不会让程序崩溃。"""
    output = run_session(
        binary,
        "x" * 600,   # 超过整行缓冲区，应被丢弃而不是拆成多次菜单输入
        "abc",
        "",
        "1.5",
        "100",
        "-1",
        "1abc",
        "9",         # 合法整数但在主菜单中没有对应功能
        "  0  ",     # 前后带空格的 0 是合法输入
    )
    require(
        output.count("输入过长，请输入菜单中显示的数字编号。") == 1,
        "超长菜单行应提示一次并重新读取",
        output,
    )
    require(
        output.count("输入无效，请输入菜单中显示的数字编号。") == 5,
        "abc / 1.5 / 100 / -1 / 1abc 应分别提示输入无效",
        output,
    )
    require(
        output.count("输入不能为空，请输入数字编号。") == 1,
        "空行应提示不能为空",
        output,
    )
    require(
        output.count("无效的选择，请重新输入！") == 1,
        "主菜单编号 9 应提示无效选择",
        output,
    )
    require_in(output, "感谢使用，再见！")
    require_not_in(output, "Traceback", "添加成功")


@test
def test_modify_keeps_blank_fields_and_renames(binary: Path) -> None:
    """修改时直接回车保留原值；三项均可更新；修改歌名后旧歌名查不到。"""
    output = run_session(
        binary,
        "1",
        "1", "A", "ArtistA", "AlbumA",
        "1", "B", "ArtistB", "AlbumB",
        "1", "C", "ArtistC", "AlbumC",
        "3", "B", "", "ArtistB-New", "",   # 只改歌手
        "4", "B",
        "3", "B", "B2", "", "AlbumB2",     # 改歌名和专辑
        "4", "B2",
        "4", "B",
        "3", "Missing",
        "5",
        "0", "0",
    )
    require(
        output.count("歌曲信息修改成功！") == 2,
        "两次修改应各提示一次成功",
        output,
    )
    require_in(
        output,
        "歌名：B\n  歌手：ArtistB-New\n  专辑：AlbumB",
        "歌名：B2\n  歌手：ArtistB-New\n  专辑：AlbumB2",
        "未找到歌曲《B》。",
        "未找到歌曲《Missing》，修改失败。",
        "共 3 首歌曲",
    )
    require(
        displayed_title_lists(output, "歌曲列表") == [["A", "B2", "C"]],
        "修改后的列表应为 A、B2、C",
        output,
    )


@test
def test_delete_head_middle_tail_and_missing(binary: Path) -> None:
    """删除头、中、尾节点，删除后释放节点；不存在的歌名给出提示。"""
    output = run_session(
        binary,
        "1",
        "1", "A", "artist", "album",
        "1", "B", "artist", "album",
        "1", "C", "artist", "album",
        "1", "D", "artist", "album",
        "2", "A",             # 头节点
        "2", "C",             # 中间节点
        "2", "D",             # 尾节点
        "2", "不存在",         # 查无此歌
        "5",                  # 只剩 B
        "2", "B",             # 删除最后一首
        "5",                  # 空列表
        "2",                  # 对空列表执行删除：不应再读取歌名
        "0", "0",
    )
    for title in ("A", "C", "D", "B"):
        require_in(output, f"歌曲《{title}》已删除。")
    require_in(output, "未找到歌曲《不存在》，删除失败。", "歌曲列表为空，无法删除。")
    require(
        displayed_title_lists(output, "歌曲列表") == [["B"]],
        "删除 A、C、D 后应只剩 B",
        output,
    )
    require(
        output.count("共 1 首歌曲") == 1,
        "仅第一次显示时应有一首歌",
        output,
    )
    require(output.count("歌曲列表为空！") == 1, "最后应显示一次空列表提示", output)


@test
def test_sort_by_title(binary: Path) -> None:
    """按歌名升序排序，重复歌名保留；排序结果会显示出来。"""
    output = run_session(
        binary,
        "1",
        "1", "banana", "artist-b", "album",
        "1", "apple", "artist-a1", "album",
        "1", "cherry", "artist-c", "album",
        "1", "apple", "artist-a2", "album",
        "6",
        "0", "0",
    )
    require_in(output, "已按歌名升序排序！", "共 4 首歌曲")
    blocks = table_blocks(output, "歌曲列表")
    require(len(blocks) == 1, "排序后应显示一张表", output)
    require(
        blocks[0]["titles"] == ["apple", "apple", "banana", "cherry"],
        "排序结果应为 apple、apple、banana、cherry",
        output,
    )
    require_in(str(blocks[0]["text"]), "artist-a1", "artist-a2")


@test
def test_titles_with_spaces_and_crlf_input(binary: Path) -> None:
    """歌名、歌手、专辑可以包含空格；Windows 的 CRLF 换行也能正确处理。"""
    raw = (
        "1\r\n"
        "1\r\n"
        "Lemon Tree\r\n"
        "Fool's Garden\r\n"
        "Dish of the Day\r\n"
        "4\r\n"
        "Lemon Tree\r\n"
        "5\r\n"
        "0\r\n"
        "0\r\n"
    )
    output = run_session(binary, raw=raw)
    require_in(
        output,
        "歌曲《Lemon Tree》添加成功！",
        "歌名：Lemon Tree\n  歌手：Fool's Garden\n  专辑：Dish of the Day",
        "共 1 首歌曲",
        "感谢使用，再见！",
    )
    require_not_in(output, "未找到", "输入无效", "\r")


# ============================================================================
# 播放队列（队列）
# ============================================================================


@test
def test_queue_fifo_duplicates_and_clear(binary: Path) -> None:
    """队列先进先出、允许重复入队、找不存在的歌不入队，清空后为空。"""
    output = run_session(
        binary,
        "1",
        "1", "Alpha", "ArtistA", "AlbumA",
        "1", "Beta", "ArtistB", "AlbumB",
        "1", "Gamma", "ArtistC", "AlbumC",
        "0",
        "2",
        "1", "Alpha",
        "1", "Beta",
        "1", "Alpha",
        "1", "不存在",
        "2",
        "0",
        "4",                  # 播放 Alpha
        "4",                  # 播放 Beta
        "2", "3", "2", "3", "0",   # 清空、确认空、再次清空
        "4",                  # 空队列不能再播放
        "3",                  # 查看历史
        "0",
    )
    require(
        displayed_title_lists(output, "播放队列") == [["Alpha", "Beta", "Alpha"]],
        "入队顺序应为 Alpha、Beta、Alpha（允许重复）",
        output,
    )
    require_in(output, "共有 3 首待播放歌曲。", "未找到歌曲《不存在》，请先在歌曲管理中添加。")
    require(
        output.count("歌曲《Alpha》已加入播放队列队尾。") == 2,
        "Alpha 应成功入队两次",
        output,
    )
    require(
        now_playing_titles(output) == ["Alpha", "Beta"],
        "播放顺序应先进先出：Alpha，然后 Beta",
        output,
    )
    require_in(output, "播放队列已清空！", "播放队列已经是空的。", "播放队列为空，无法播放。")
    require(
        displayed_title_lists(output, "播放历史") == [["Beta", "Alpha"]],
        "播放后历史应从栈顶开始显示：Beta、Alpha",
        output,
    )
    require_in(output, "共有 2 条播放记录。")
    for block in table_blocks(output, "播放队列") + table_blocks(output, "播放历史"):
        require_not_in(str(block["text"]), "Gamma")


@test
def test_queue_shuffle_preserves_all_songs(binary: Path) -> None:
    """Fisher-Yates 打乱只改变顺序，不丢失、不重复歌曲；单首/空队列无需打乱。"""
    output = run_session(
        binary,
        "1",
        "1", "S1", "a", "x",
        "1", "S2", "a", "x",
        "1", "S3", "a", "x",
        "1", "S4", "a", "x",
        "1", "S5", "a", "x",
        "0",
        "2",
        "1", "S1", "1", "S2", "1", "S3", "1", "S4", "1", "S5",
        "4", "2",              # 打乱并显示（第 1 次）
        "4", "2",              # 再打乱并显示（第 2 次）
        "4", "2",              # 再打乱并显示（第 3 次）
        "3",                  # 清空
        "1", "S1",             # 只放一首
        "4", "2",              # 单首打乱应提示无需打乱
        "0", "0",
    )
    tables = displayed_title_lists(output, "播放队列")
    require(len(tables) == 4, f"应有 4 张队列表（3 次打乱后 + 1 次单首），实际 {len(tables)}", output)
    expected = ["S1", "S2", "S3", "S4", "S5"]
    for index, titles in enumerate(tables[:3], start=1):
        require(
            sorted(titles) == expected and len(titles) == 5,
            f"第 {index} 次打乱后应仍是 5 首不同歌曲的排列，实际为 {titles}",
            output,
        )
    require(tables[3] == ["S1"], "清空后只入队 S1，队列应只有 S1", output)
    require(
        output.count("播放队列已随机打乱！") == 3,
        "应出现 3 次打乱成功提示",
        output,
    )
    require_in(output, "播放队列中只有一首歌曲，无需打乱！", "播放队列已清空！")
    require_in(output, "共有 5 首待播放歌曲。")


# ============================================================================
# 播放历史（栈）与播放功能
# ============================================================================


@test
def test_play_history_lifo_replay_last_and_clear(binary: Path) -> None:
    """每次播放入栈（最近在最前）；重播出栈并重新入队；清空后为空。"""
    output = run_session(
        binary,
        "1",
        "1", "A", "artist-a", "album-a",
        "1", "B", "artist-b", "album-b",
        "1", "C", "artist-c", "album-c",
        "0",
        "2", "1", "A", "1", "B", "0",
        "4",                        # 播放 A
        "4",                        # 播放 B（队列已空）
        "3",                        # 历史：B、A
        "6",                        # 重播最近一首 B：出栈并重新入队
        "3",                        # 历史只剩 A
        "2", "2", "0",              # 队列：B
        "4",                        # 播放 B，历史恢复为 B、A
        "3",                        # 历史：B、A
        "7",                        # 清空历史
        "3",                        # 空历史提示
        "7",                        # 再次清空提示
        "0",
    )
    require(
        now_playing_titles(output) == ["A", "B", "B"],
        "播放顺序应为 A、B，重播后再次播放 B",
        output,
    )
    require(
        displayed_title_lists(output, "播放历史") == [["B", "A"], ["A"], ["B", "A"]],
        "历史应从栈顶开始：第一次 B,A；出栈后 A；再次播放后 B,A",
        output,
    )
    require(
        displayed_title_lists(output, "播放队列") == [["B"]],
        "重播最近一首后，B 应被重新放入播放队列",
        output,
    )
    require_in(
        output,
        "已将最近播放的《B》重新加入播放队列队尾。",
        "播放历史已清空！",
        "播放历史为空！",
        "播放历史已经是空的。",
        "共有 2 条播放记录。",
        "共有 1 条播放记录。",
    )


@test
def test_random_play_records_history_without_touching_queue(binary: Path) -> None:
    """随机播放只从歌曲库选歌并记入历史，不删除歌曲，也不改变播放队列。"""
    output = run_session(
        binary,
        "1",
        "1", "R1", "artist-r1", "album-r1",
        "1", "R2", "artist-r2", "album-r2",
        "1", "R3", "artist-r3", "album-r3",
        "0",
        "5", "5", "5", "5", "5",
        "2", "2", "0",              # 队列应仍为空
        "3",                        # 查看历史
        "0",
    )
    played = now_playing_titles(output)
    require(len(played) == 5, f"应随机播放 5 次，实际 {len(played)} 次", output)
    require(
        set(played) <= {"R1", "R2", "R3"},
        f"随机播放结果应都来自歌曲库，实际为 {played}",
        output,
    )
    require(
        table_blocks(output, "播放队列") == [],
        "随机播放不应向播放队列添加歌曲",
        output,
    )
    require_in(output, "播放队列为空！")
    history_tables = displayed_title_lists(output, "播放历史")
    require(len(history_tables) == 1 and len(history_tables[0]) == 5, "应有 5 条历史记录", output)
    require(
        set(history_tables[0]) <= {"R1", "R2", "R3"},
        f"历史记录应来自歌曲库，实际为 {history_tables[0]}",
        output,
    )
    require_in(output, "共有 5 条播放记录。")


@test
def test_queue_and_history_hold_copies(binary: Path) -> None:
    """队列和栈保存歌曲副本：之后修改歌曲库不会改变已入队/已播放的记录。"""
    output = run_session(
        binary,
        "1",
        "1", "Song", "OldArtist", "OldAlbum",
        "0",
        "2", "1", "Song", "0",          # 先入队
        "1",
        "3", "Song", "Renamed", "NewArtist", "NewAlbum",   # 再改歌曲库
        "0",
        "2", "2", "0",                  # 队列里应仍是旧信息
        "4",                            # 播放队列里的旧副本 Song
        "3",                            # 历史里也应是旧信息
        "0",
    )
    require_in(output, "歌曲信息修改成功！")
    queue_blocks = table_blocks(output, "播放队列")
    require(len(queue_blocks) == 1, "应显示一张队列表", output)
    queue_text = str(queue_blocks[0]["text"])
    require(
        queue_blocks[0]["titles"] == ["Song"],
        "修改歌曲库后，播放队列仍应保存旧歌名 Song",
        output,
    )
    require_in(queue_text, "OldArtist", "OldAlbum")
    require_not_in(queue_text, "Renamed", "NewArtist", "NewAlbum")

    playing = now_playing_blocks(output)
    require(len(playing) == 1, "应播放一次", output)
    require_in(playing[0], "歌名：Song", "歌手：OldArtist", "专辑：OldAlbum")
    require_not_in(playing[0], "Renamed", "NewArtist", "NewAlbum")

    history_blocks = table_blocks(output, "播放历史")
    require(len(history_blocks) == 1, "应显示一张历史表", output)
    history_text = str(history_blocks[0]["text"])
    require(history_blocks[0]["titles"] == ["Song"], "历史记录应保存旧歌名 Song", output)
    require_in(history_text, "OldArtist", "OldAlbum")
    require_not_in(history_text, "Renamed", "NewArtist", "NewAlbum")


# ============================================================================
# 退出与 EOF 处理
# ============================================================================


@test
def test_eof_exits_cleanly_from_any_prompt(binary: Path) -> None:
    """标准输入结束（EOF）时应正常退出、释放内存，不能死循环。"""
    output = run_session(binary, raw="1\n1\n未完成的歌\n")
    require_in(output, "输入结束，程序退出。", "感谢使用，再见！")
    require_not_in(output, "添加成功", "Traceback")

    empty = run_session(binary, raw="")
    require_in(empty, "输入结束，程序退出。", "感谢使用，再见！")

    queue_eof = run_session(binary, raw="2\n1\n")
    require_in(queue_eof, "输入结束，程序退出。", "感谢使用，再见！")
    require_not_in(queue_eof, "已加入播放队列队尾")

    no_newline = run_session(binary, raw="0")
    require_in(no_newline, "感谢使用，再见！")
    require_not_in(no_newline, "输入结束，程序退出。")


def main(argv: list[str]) -> int:
    global VERBOSE, ENCODING
    positional: list[str] = []
    arguments = iter(argv[1:])
    for argument in arguments:
        if argument in ("-v", "--verbose"):
            VERBOSE = True
        elif argument == "--encoding":
            try:
                ENCODING = next(arguments).lower()
            except StopIteration:
                print("--encoding 后面需要指定编码，例如 utf-8 或 gbk。")
                return 2
        elif argument.startswith("--encoding="):
            ENCODING = argument.split("=", 1)[1].lower()
        else:
            positional.append(argument)

    binary = Path(positional[0]) if positional else DEFAULT_BINARY
    if not binary.is_absolute():
        binary = (Path.cwd() / binary).resolve()

    if not binary.is_file():
        print(f"找不到可执行文件：{binary}")
        print("请先编译程序，或把可执行文件路径作为参数传入。")
        return 2

    print(f"测试目标：{binary}（输入输出编码：{ENCODING}）")
    failures = 0
    for function in TESTS:
        try:
            function(binary)
        except Exception:  # noqa: BLE001 - 测试运行器需要报告所有失败
            failures += 1
            print(f"FAIL  {function.__name__}")
            traceback.print_exc()
        else:
            print(f"PASS  {function.__name__}")

    print()
    print(f"共 {len(TESTS)} 个测试：{len(TESTS) - failures} 通过，{failures} 失败。")
    return 1 if failures else 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv))
