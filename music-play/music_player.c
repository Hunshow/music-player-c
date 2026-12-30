/*
 * music_player.c —— 简易音乐播放器（C11，控制台菜单版）
 * ---------------------------------------------------------------------------
 * 课程作业：作业1 - 线性表 - 模仿 QQ 音乐播放器
 *
 * 程序用三种线性结构模拟一个音乐播放器：
 *   1. 单链表：管理歌曲库（增、删、改、查、显示、按歌名排序）；
 *   2. 链式队列：管理待播放的歌曲，先进先出；
 *   3. 链式栈：管理播放历史，最近播放的歌曲位于栈顶。
 *
 * “播放”是模拟播放：在控制台显示歌曲信息，并把歌曲压入播放历史，
 * 不读取、不解码真正的音频文件。
 *
 * 按照《C版本-音乐播放器实现步骤》的阶段划分：
 *   第一阶段  头文件与常量定义
 *   第二阶段  歌曲、链表节点、队列、栈的结构体
 *   第三阶段  单链表（歌曲管理）操作
 *   第四阶段  队列（播放队列）操作
 *   第五阶段  栈（播放历史）操作
 *   第六阶段  辅助功能（输入、计数、随机选歌等）
 *   第七阶段  菜单系统
 *   第八阶段  主程序整合
 *   第九阶段  测试与调试：见仓库 tests/ 目录
 *
 * 编译（UTF-8 终端 / Linux / macOS）：
 *   gcc -std=c11 -Wall -Wextra -Wpedantic -O2 music_player.c -o music_player
 *
 * 编译（中文 Windows 的 GBK 控制台，与作业文档的命令一致）：
 *   gcc -std=c11 -Wall -Wextra -Wpedantic -O2 -fexec-charset=GBK music_player.c -o music_player.exe
 */

/* ========================================================================== *
 * 第一阶段：头文件与常量定义
 * ========================================================================== */

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* 字符串缓冲区包含结尾的 '\0'，所以实际最多可输入 MAX_XXX_LEN - 1 字节。 */
#define MAX_NAME_LEN 100
#define MAX_ARTIST_LEN 100
#define MAX_ALBUM_LEN 100

/* 菜单、提示等整行输入使用的缓冲区大小。 */
#define INPUT_BUFFER_SIZE 512

/* 菜单编号允许的范围。 */
#define MAX_MENU_CHOICE 99

/* ========================================================================== *
 * 第二阶段：数据结构定义
 * ========================================================================== */

/* 2.1 歌曲信息：歌名、歌手、专辑。 */
typedef struct {
    char name[MAX_NAME_LEN];
    char artist[MAX_ARTIST_LEN];
    char album[MAX_ALBUM_LEN];
} Song;

/* 2.2 单链表节点：歌曲库中的一首歌曲。 */
typedef struct ListNode {
    Song song;
    struct ListNode *next;
} ListNode;

/* 2.3 链式队列节点与队列：保存歌曲的副本，先进先出。 */
typedef struct QueueNode {
    Song song;
    struct QueueNode *next;
} QueueNode;

typedef struct {
    QueueNode *front; /* 队头：下一首被播放的歌曲 */
    QueueNode *rear;  /* 队尾：最近加入队列的歌曲 */
    int size;         /* 队列中的歌曲数量 */
} Queue;

/* 2.4 链式栈节点与栈：保存歌曲的副本，后进先出。 */
typedef struct StackNode {
    Song song;
    struct StackNode *next;
} StackNode;

typedef struct {
    StackNode *top; /* 栈顶：最近播放的歌曲 */
    int size;       /* 播放记录数量 */
} Stack;

/* 输入状态：读取整行输入的返回值。 */
typedef enum {
    LINE_EOF = 0,
    LINE_OK = 1,
    LINE_TOO_LONG = -1
} LineStatus;

/* 带提示的字段输入状态。 */
typedef enum {
    INPUT_EOF = 0,
    INPUT_OK = 1,
    INPUT_KEEP = 2 /* 仅修改歌曲时使用：直接回车保留原值 */
} InputStatus;

/*
 * 下面两个辅助函数在第六阶段才给出完整定义，但第三、第四阶段就会用到，
 * 因此先在这里声明。
 */
static InputStatus promptField(const char *prompt, char *output, size_t capacity,
                               int emptyMeansKeep);
static size_t randomIndex(size_t count);

/* ========================================================================== *
 * 第三阶段：单链表（歌曲管理）操作
 * ========================================================================== */

/*
 * 3.1 创建链表节点
 * 分配一个新节点，把歌曲内容复制进去，next 置为 NULL。
 * 成功返回新节点，内存不足返回 NULL。
 */
static ListNode *createListNode(const Song *song)
{
    ListNode *node = (ListNode *)malloc(sizeof(*node));
    if (node == NULL) {
        return NULL;
    }
    node->song = *song;
    node->next = NULL;
    return node;
}

/*
 * 3.2 添加歌曲到链表（尾插法）
 * 成功返回 1，内存不足返回 0。允许同名歌曲，删除/查询等操作只匹配第一首。
 */
static int addSongToList(ListNode **head, const Song *song)
{
    ListNode *node = createListNode(song);
    if (node == NULL) {
        return 0;
    }

    if (*head == NULL) {
        *head = node;
        return 1;
    }

    ListNode *tail = *head;
    while (tail->next != NULL) {
        tail = tail->next;
    }
    tail->next = node;
    return 1;
}

/*
 * 3.3 按歌名查找歌曲
 * 精确匹配（strcmp），返回第一首同名歌曲的节点；未找到返回 NULL。
 */
static ListNode *findSongInList(ListNode *head, const char *name)
{
    ListNode *current = head;
    while (current != NULL) {
        if (strcmp(current->song.name, name) == 0) {
            return current;
        }
        current = current->next;
    }
    return NULL;
}

/*
 * 3.4 按歌名删除歌曲
 * 删除第一首匹配的歌曲并释放节点。成功返回 1，未找到返回 0。
 * 用二级指针遍历，因此删除头节点、中间节点、尾节点都不需要特殊处理。
 */
static int deleteSongFromList(ListNode **head, const char *name)
{
    ListNode **link = head;
    while (*link != NULL) {
        if (strcmp((*link)->song.name, name) == 0) {
            ListNode *victim = *link;
            *link = victim->next;
            free(victim);
            return 1;
        }
        link = &(*link)->next;
    }
    return 0;
}

/*
 * 3.5 显示所有歌曲
 * 按链表顺序带序号显示歌曲信息；空链表给出提示。
 */
static void displayAllSongs(const ListNode *head)
{
    if (head == NULL) {
        puts("歌曲列表为空！");
        return;
    }

    int index = 1;
    puts("");
    puts("---------------- 歌曲列表 ----------------");
    printf("%-6s %-28s %-20s %-28s\n", "序号", "歌名", "歌手", "专辑");
    puts("------------------------------------------------------------");
    for (const ListNode *current = head; current != NULL; current = current->next) {
        printf("%-6d %-28s %-20s %-28s\n",
               index, current->song.name, current->song.artist, current->song.album);
        ++index;
    }
    puts("------------------------------------------------------------");
    printf("共 %d 首歌曲\n", index - 1);
}

/*
 * 3.6 修改歌曲信息
 * 依次输入新的歌名、歌手、专辑；某一项直接回车表示保留原值。
 * 修改先写入临时副本，三项全部确认成功后才写回节点，避免中途 EOF 产生半截修改。
 * 返回 1 表示操作完成，返回 0 表示输入提前结束（EOF），此时调用者应退出程序。
 */
static int modifySongInList(ListNode *node)
{
    char input[INPUT_BUFFER_SIZE];
    Song updated = node->song;
    InputStatus status;

    status = promptField("请输入新的歌名（直接回车保留原值）：",
                         input, sizeof(updated.name), 1);
    if (status == INPUT_EOF) {
        return 0;
    }
    if (status == INPUT_OK) {
        strcpy(updated.name, input);
    }

    status = promptField("请输入新的歌手（直接回车保留原值）：",
                         input, sizeof(updated.artist), 1);
    if (status == INPUT_EOF) {
        return 0;
    }
    if (status == INPUT_OK) {
        strcpy(updated.artist, input);
    }

    status = promptField("请输入新的专辑（直接回车保留原值）：",
                         input, sizeof(updated.album), 1);
    if (status == INPUT_EOF) {
        return 0;
    }
    if (status == INPUT_OK) {
        strcpy(updated.album, input);
    }

    node->song = updated;
    puts("歌曲信息修改成功！");
    return 1;
}

/*
 * 3.7 按歌名排序（冒泡排序）
 * 使用 strcmp 比较歌名，按字节序升序排列；只在严格大于时交换，因此排序是稳定的。
 * 这里通过交换节点中的歌曲数据完成排序，不改变节点地址。
 */
static void sortSongsByName(ListNode *head)
{
    if (head == NULL || head->next == NULL) {
        return;
    }

    ListNode *end = NULL;
    int swapped;
    do {
        swapped = 0;
        ListNode *current = head;
        while (current->next != end) {
            if (strcmp(current->song.name, current->next->song.name) > 0) {
                Song temp = current->song;
                current->song = current->next->song;
                current->next->song = temp;
                swapped = 1;
            }
            current = current->next;
        }
        end = current;
    } while (swapped);
}

/* 释放整个歌曲链表，并把头指针置为 NULL。 */
static void freeSongList(ListNode **head)
{
    ListNode *current = *head;
    while (current != NULL) {
        ListNode *next = current->next;
        free(current);
        current = next;
    }
    *head = NULL;
}

/* ========================================================================== *
 * 第四阶段：队列（播放队列）操作
 * ========================================================================== */

/* 4.1 初始化队列。 */
static void initQueue(Queue *queue)
{
    queue->front = NULL;
    queue->rear = NULL;
    queue->size = 0;
}

/*
 * 4.2 入队
 * 把歌曲的副本插入队尾。成功返回 1，内存不足返回 0。
 * 队列不保存链表节点指针，因此之后删除或修改歌曲库中的歌曲不会影响已入队的副本。
 */
static int enqueue(Queue *queue, const Song *song)
{
    QueueNode *node = (QueueNode *)malloc(sizeof(*node));
    if (node == NULL) {
        return 0;
    }
    node->song = *song;
    node->next = NULL;

    if (queue->rear == NULL) {
        queue->front = node;
        queue->rear = node;
    } else {
        queue->rear->next = node;
        queue->rear = node;
    }
    ++queue->size;
    return 1;
}

/*
 * 4.3 出队
 * 取出队头歌曲并释放节点。成功返回 1 并把歌曲写入 *out；空队列返回 0。
 */
static int dequeue(Queue *queue, Song *out)
{
    if (queue->front == NULL) {
        return 0;
    }

    QueueNode *node = queue->front;
    queue->front = node->next;
    if (queue->front == NULL) {
        queue->rear = NULL;
    }
    --queue->size;
    if (out != NULL) {
        *out = node->song;
    }
    free(node);
    return 1;
}

/* 4.4 显示播放队列。 */
static void displayQueue(const Queue *queue)
{
    if (queue->front == NULL) {
        puts("播放队列为空！");
        return;
    }

    int index = 1;
    puts("");
    puts("---------------- 播放队列 ----------------");
    printf("%-6s %-28s %-20s %-28s\n", "序号", "歌名", "歌手", "专辑");
    puts("------------------------------------------------------------");
    for (const QueueNode *current = queue->front; current != NULL; current = current->next) {
        printf("%-6d %-28s %-20s %-28s\n",
               index, current->song.name, current->song.artist, current->song.album);
        ++index;
    }
    puts("------------------------------------------------------------");
    printf("共有 %d 首待播放歌曲。\n", queue->size);
}

/* 4.5 清空播放队列：逐个释放节点并把队列恢复为空队列。 */
static void clearQueue(Queue *queue)
{
    while (queue->front != NULL) {
        QueueNode *next = queue->front->next;
        free(queue->front);
        queue->front = next;
    }
    queue->rear = NULL;
    queue->size = 0;
}

/*
 * 4.6 随机打乱播放队列
 * 把队列节点指针收集到临时数组，用 Fisher-Yates 洗牌后重新链接。
 * 只改变待播放的顺序，节点数量和每个节点的数据都不变。
 */
static void shuffleQueue(Queue *queue)
{
    if (queue->size == 0) {
        puts("播放队列为空，无法打乱！");
        return;
    }
    if (queue->size == 1) {
        puts("播放队列中只有一首歌曲，无需打乱！");
        return;
    }

    size_t count = (size_t)queue->size;
    QueueNode **nodes = (QueueNode **)malloc(count * sizeof(*nodes));
    if (nodes == NULL) {
        puts("内存分配失败，无法打乱播放队列！");
        return;
    }

    QueueNode *current = queue->front;
    for (size_t i = 0; i < count; ++i) {
        nodes[i] = current;
        current = current->next;
    }

    for (size_t i = count - 1; i > 0; --i) {
        size_t j = randomIndex(i + 1);
        QueueNode *temp = nodes[i];
        nodes[i] = nodes[j];
        nodes[j] = temp;
    }

    for (size_t i = 0; i + 1 < count; ++i) {
        nodes[i]->next = nodes[i + 1];
    }
    nodes[count - 1]->next = NULL;
    queue->front = nodes[0];
    queue->rear = nodes[count - 1];
    free(nodes);

    puts("播放队列已随机打乱！");
}

/* ========================================================================== *
 * 第五阶段：栈（播放历史）操作
 * ========================================================================== */

/* 5.1 初始化栈。 */
static void initStack(Stack *stack)
{
    stack->top = NULL;
    stack->size = 0;
}

/*
 * 5.2 入栈
 * 把刚播放的歌曲副本压入栈顶。成功返回 1，内存不足返回 0。
 */
static int push(Stack *stack, const Song *song)
{
    StackNode *node = (StackNode *)malloc(sizeof(*node));
    if (node == NULL) {
        return 0;
    }
    node->song = *song;
    node->next = stack->top;
    stack->top = node;
    ++stack->size;
    return 1;
}

/*
 * 5.3 出栈
 * 弹出栈顶歌曲并释放节点。成功返回 1 并把歌曲写入 *out；空栈返回 0。
 */
static int pop(Stack *stack, Song *out)
{
    if (stack->top == NULL) {
        return 0;
    }

    StackNode *node = stack->top;
    stack->top = node->next;
    --stack->size;
    if (out != NULL) {
        *out = node->song;
    }
    free(node);
    return 1;
}

/* 5.4 显示播放历史：从栈顶开始遍历，最近播放的歌曲排在最前面。 */
static void displayStack(const Stack *stack)
{
    if (stack->top == NULL) {
        puts("播放历史为空！");
        return;
    }

    int index = 1;
    puts("");
    puts("---------------- 播放历史 ----------------");
    puts("（最近播放的歌曲排在最前）");
    printf("%-6s %-28s %-20s %-28s\n", "序号", "歌名", "歌手", "专辑");
    puts("------------------------------------------------------------");
    for (const StackNode *current = stack->top; current != NULL; current = current->next) {
        printf("%-6d %-28s %-20s %-28s\n",
               index, current->song.name, current->song.artist, current->song.album);
        ++index;
    }
    puts("------------------------------------------------------------");
    printf("共有 %d 条播放记录。\n", stack->size);
}

/* 5.5 清空播放历史：逐个释放节点并把栈恢复为空栈。 */
static void clearStack(Stack *stack)
{
    while (stack->top != NULL) {
        StackNode *next = stack->top->next;
        free(stack->top);
        stack->top = next;
    }
    stack->size = 0;
}

/* ========================================================================== *
 * 第六阶段：辅助功能
 * ========================================================================== */

/*
 * 读取一整行输入（最多 size - 1 个字节，不含换行）。
 * 返回值：LINE_OK 读取成功；LINE_EOF 输入结束；LINE_TOO_LONG 本行过长（剩余内容已丢弃）。
 * 会去掉行尾的 "\r\n" 或 "\n"，因此兼容 Windows 的 CRLF 换行。
 */
static LineStatus readLine(char *buffer, size_t size)
{
    if (fgets(buffer, (int)size, stdin) == NULL) {
        return LINE_EOF;
    }

    size_t length = strlen(buffer);
    if (length > 0 && buffer[length - 1] == '\n') {
        buffer[--length] = '\0';
        if (length > 0 && buffer[length - 1] == '\r') {
            buffer[--length] = '\0';
        }
        return LINE_OK;
    }

    if (feof(stdin)) {
        if (length > 0 && buffer[length - 1] == '\r') {
            buffer[--length] = '\0';
        }
        return LINE_OK;
    }

    /* 缓冲区已满而仍未遇到换行：丢弃这一行剩余字符，下次从新的一行重新读取。 */
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {
        /* discard */
    }
    return LINE_TOO_LONG;
}

/* 判断字符串是否只由空白字符组成（空串也视为空白）。 */
static int isBlankString(const char *text)
{
    while (*text != '\0') {
        if (!isspace((unsigned char)*text)) {
            return 0;
        }
        ++text;
    }
    return 1;
}

/*
 * 显示提示并读取一个非空字段，存入 output（容量 capacity）。
 * emptyMeansKeep 为真时，直接输入空行返回 INPUT_KEEP（调用方保留原值）。
 * 输入过长或为空会提示并重新输入；遇到 EOF 返回 INPUT_EOF。
 */
static InputStatus promptField(const char *prompt, char *output, size_t capacity,
                               int emptyMeansKeep)
{
    char input[INPUT_BUFFER_SIZE];

    for (;;) {
        fputs(prompt, stdout);
        fflush(stdout);

        LineStatus lineStatus = readLine(input, sizeof(input));
        if (lineStatus == LINE_EOF) {
            return INPUT_EOF;
        }
        if (lineStatus == LINE_TOO_LONG) {
            puts("输入过长，请重新输入。");
            continue;
        }
        if (input[0] == '\0') {
            if (emptyMeansKeep) {
                return INPUT_KEEP;
            }
            puts("输入不能为空，请重新输入。");
            continue;
        }
        if (isBlankString(input)) {
            puts("输入不能为空，请重新输入。");
            continue;
        }
        if (strlen(input) >= capacity) {
            printf("内容过长（最多 %lu 字节），请重新输入。\n",
                   (unsigned long)(capacity - 1));
            continue;
        }
        strcpy(output, input);
        return INPUT_OK;
    }
}

/*
 * 显示提示并读取一个 0 ~ MAX_MENU_CHOICE 的整数菜单选项。
 * 成功返回 1；输入结束返回 0。空行、非数字、带多余字符、超出范围的输入都会重新提示。
 */
static int readMenuChoice(int *choice)
{
    char input[INPUT_BUFFER_SIZE];

    for (;;) {
        fputs("请输入选项编号：", stdout);
        fflush(stdout);

        LineStatus lineStatus = readLine(input, sizeof(input));
        if (lineStatus == LINE_EOF) {
            return 0;
        }
        if (lineStatus == LINE_TOO_LONG) {
            puts("输入过长，请输入菜单中显示的数字编号。");
            continue;
        }

        char *start = input;
        while (isspace((unsigned char)*start)) {
            ++start;
        }
        if (*start == '\0') {
            puts("输入不能为空，请输入数字编号。");
            continue;
        }

        errno = 0;
        char *end = NULL;
        long value = strtol(start, &end, 10);
        if (end == start || errno == ERANGE) {
            puts("输入无效，请输入菜单中显示的数字编号。");
            continue;
        }
        while (isspace((unsigned char)*end)) {
            ++end;
        }
        if (*end != '\0' || value < 0 || value > MAX_MENU_CHOICE) {
            puts("输入无效，请输入菜单中显示的数字编号。");
            continue;
        }

        *choice = (int)value;
        return 1;
    }
}

/* 6.1 从键盘读取一首歌曲的歌名、歌手、专辑。返回 1 成功，0 表示输入结束。 */
static int inputSong(Song *song)
{
    char input[INPUT_BUFFER_SIZE];
    InputStatus status;

    status = promptField("请输入歌曲名称：", input, sizeof(song->name), 0);
    if (status != INPUT_OK) {
        return 0;
    }
    strcpy(song->name, input);

    status = promptField("请输入歌手：", input, sizeof(song->artist), 0);
    if (status != INPUT_OK) {
        return 0;
    }
    strcpy(song->artist, input);

    status = promptField("请输入专辑：", input, sizeof(song->album), 0);
    if (status != INPUT_OK) {
        return 0;
    }
    strcpy(song->album, input);
    return 1;
}

/* 6.2 获取歌曲库中的歌曲数量（遍历单链表）。 */
static int getListLength(const ListNode *head)
{
    int count = 0;
    for (const ListNode *current = head; current != NULL; current = current->next) {
        ++count;
    }
    return count;
}

/*
 * 返回 [0, count) 范围内近似均匀分布的随机下标。
 * 使用拒绝采样去掉 rand() 取模带来的偏差，避免 count 不能整除 RAND_MAX + 1 时的不公平。
 */
static size_t randomIndex(size_t count)
{
    if (count <= 1) {
        return 0;
    }
    const unsigned long range = (unsigned long)RAND_MAX + 1UL;
    const unsigned long limit = range - range % (unsigned long)count;
    unsigned long value;
    do {
        value = (unsigned long)rand();
    } while (value >= limit);
    return (size_t)(value % (unsigned long)count);
}

/*
 * 6.3 从歌曲库中等概率随机选择一首歌曲。
 * 空链表返回 NULL。返回的是链表节点的指针，调用方只读使用。
 */
static const Song *getRandomSong(const ListNode *head)
{
    int count = getListLength(head);
    if (count == 0) {
        return NULL;
    }

    size_t index = randomIndex((size_t)count);
    const ListNode *current = head;
    while (index > 0 && current != NULL) {
        current = current->next;
        --index;
    }
    return current == NULL ? NULL : &current->song;
}

/* 显示一首歌曲的详细信息（查询、播放时使用）。 */
static void printSongInfo(const Song *song)
{
    printf("  歌名：%s\n", song->name);
    printf("  歌手：%s\n", song->artist);
    printf("  专辑：%s\n", song->album);
}

/* 模拟播放一首歌：打印歌曲信息。真正的入栈操作由调用者完成。 */
static void printNowPlaying(const Song *song)
{
    puts("");
    puts("========== 正在播放 ==========");
    printSongInfo(song);
    puts("  播放结束。");
    puts("==============================");
}

/*
 * 把歌曲加入播放队列：提示输入歌名，在歌曲库中查找后入队。
 * 返回 1 表示操作完成，0 表示输入结束（EOF）。
 */
static int addSongToQueue(ListNode *songs, Queue *queue)
{
    char name[MAX_NAME_LEN];
    InputStatus status = promptField("请输入要加入播放队列的歌曲名称：",
                                     name, sizeof(name), 0);
    if (status == INPUT_EOF) {
        return 0;
    }

    ListNode *found = findSongInList(songs, name);
    if (found == NULL) {
        printf("未找到歌曲《%s》，请先在歌曲管理中添加。\n", name);
        return 1;
    }
    if (!enqueue(queue, &found->song)) {
        puts("内存分配失败，无法加入播放队列！");
        return 1;
    }
    printf("歌曲《%s》已加入播放队列队尾。\n", name);
    return 1;
}

/* 从队头取出一首歌并模拟播放，播放后压入播放历史。 */
static void playNextFromQueue(Queue *queue, Stack *history)
{
    Song song;
    if (!dequeue(queue, &song)) {
        puts("播放队列为空，无法播放。请先在“播放队列管理”中添加歌曲。");
        return;
    }
    printNowPlaying(&song);
    if (!push(history, &song)) {
        puts("提示：内存不足，本次播放未能记入播放历史。");
    }
}

/* 从歌曲库随机选一首歌模拟播放，并压入播放历史；不改变播放队列。 */
static void playRandomSong(const ListNode *songs, Stack *history)
{
    const Song *song = getRandomSong(songs);
    if (song == NULL) {
        puts("歌曲列表为空，无法随机播放。请先添加歌曲。");
        return;
    }
    printNowPlaying(song);
    if (!push(history, song)) {
        puts("提示：内存不足，本次播放未能记入播放历史。");
    }
}

/*
 * 扩展功能：重播最近一首。
 * 把播放历史栈顶的歌曲出栈，并重新加入播放队列队尾。
 */
static void replayLastSong(Queue *queue, Stack *history)
{
    if (history->top == NULL) {
        puts("播放历史为空，没有可回退的歌曲。");
        return;
    }
    if (!enqueue(queue, &history->top->song)) {
        puts("内存分配失败，无法重新加入播放队列！");
        return;
    }
    Song song;
    pop(history, &song);
    printf("已将最近播放的《%s》重新加入播放队列队尾。\n", song.name);
}

/* 扩展功能：清空播放历史。 */
static void clearHistoryWithPrompt(Stack *history)
{
    if (history->size == 0) {
        puts("播放历史已经是空的。");
        return;
    }
    clearStack(history);
    puts("播放历史已清空！");
}

/* ========================================================================== *
 * 第七阶段：菜单系统
 * ========================================================================== */

static void showMainMenu(void)
{
    puts("");
    puts("================ 音乐播放器 ================");
    puts("  1. 歌曲管理");
    puts("  2. 播放队列管理");
    puts("  3. 播放历史查看");
    puts("  4. 播放歌曲（从队列中播放）");
    puts("  5. 随机播放（从歌曲列表中随机选择）");
    puts("  6. 重播最近一首（出栈并重新入队）");
    puts("  7. 清空播放历史");
    puts("  0. 退出程序");
    puts("============================================");
}

static void showSongMenu(void)
{
    puts("");
    puts("================ 歌曲管理 ================");
    puts("  1. 添加歌曲");
    puts("  2. 删除歌曲");
    puts("  3. 修改歌曲");
    puts("  4. 查询歌曲");
    puts("  5. 显示所有歌曲");
    puts("  6. 按名称排序");
    puts("  0. 返回主菜单");
    puts("==========================================");
}

static void showQueueMenu(void)
{
    puts("");
    puts("============== 播放队列管理 ==============");
    puts("  1. 添加歌曲到播放队列");
    puts("  2. 显示播放队列");
    puts("  3. 清空播放队列");
    puts("  4. 随机打乱播放队列");
    puts("  0. 返回主菜单");
    puts("==========================================");
}

/*
 * 7.2.1 歌曲管理子菜单。
 * 返回 1 表示正常返回主菜单，返回 0 表示输入结束、应退出整个程序。
 */
static int songManagementMenu(ListNode **songs)
{
    for (;;) {
        showSongMenu();
        int choice;
        if (!readMenuChoice(&choice)) {
            return 0;
        }

        switch (choice) {
        case 0:
            return 1;

        case 1: { /* 添加歌曲 */
            Song song;
            if (!inputSong(&song)) {
                return 0;
            }
            if (addSongToList(songs, &song)) {
                printf("歌曲《%s》添加成功！\n", song.name);
            } else {
                puts("内存分配失败，添加歌曲失败！");
            }
            break;
        }

        case 2: { /* 删除歌曲 */
            if (*songs == NULL) {
                puts("歌曲列表为空，无法删除。");
                break;
            }
            char name[MAX_NAME_LEN];
            if (promptField("请输入要删除的歌曲名称：", name, sizeof(name), 0) == INPUT_EOF) {
                return 0;
            }
            if (deleteSongFromList(songs, name)) {
                printf("歌曲《%s》已删除。\n", name);
            } else {
                printf("未找到歌曲《%s》，删除失败。\n", name);
            }
            break;
        }

        case 3: { /* 修改歌曲 */
            if (*songs == NULL) {
                puts("歌曲列表为空，无法修改。");
                break;
            }
            char name[MAX_NAME_LEN];
            if (promptField("请输入要修改的歌曲名称：", name, sizeof(name), 0) == INPUT_EOF) {
                return 0;
            }
            ListNode *found = findSongInList(*songs, name);
            if (found == NULL) {
                printf("未找到歌曲《%s》，修改失败。\n", name);
                break;
            }
            if (!modifySongInList(found)) {
                return 0;
            }
            break;
        }

        case 4: { /* 查询歌曲 */
            if (*songs == NULL) {
                puts("歌曲列表为空，无法查询。");
                break;
            }
            char name[MAX_NAME_LEN];
            if (promptField("请输入要查询的歌曲名称：", name, sizeof(name), 0) == INPUT_EOF) {
                return 0;
            }
            ListNode *found = findSongInList(*songs, name);
            if (found == NULL) {
                printf("未找到歌曲《%s》。\n", name);
            } else {
                puts("找到歌曲：");
                printSongInfo(&found->song);
            }
            break;
        }

        case 5: /* 显示所有歌曲 */
            displayAllSongs(*songs);
            break;

        case 6: /* 按歌名排序 */
            if (*songs == NULL) {
                puts("歌曲列表为空，无法排序。");
                break;
            }
            sortSongsByName(*songs);
            puts("已按歌名升序排序！");
            displayAllSongs(*songs);
            break;

        default:
            puts("无效的选择，请重新输入！");
            break;
        }
    }
}

/*
 * 7.2.2 播放队列管理子菜单。
 * 返回 1 正常返回主菜单；返回 0 输入结束。
 */
static int queueManagementMenu(ListNode *songs, Queue *queue)
{
    for (;;) {
        showQueueMenu();
        int choice;
        if (!readMenuChoice(&choice)) {
            return 0;
        }

        switch (choice) {
        case 0:
            return 1;
        case 1:
            if (!addSongToQueue(songs, queue)) {
                return 0;
            }
            break;
        case 2:
            displayQueue(queue);
            break;
        case 3:
            if (queue->size == 0) {
                puts("播放队列已经是空的。");
            } else {
                clearQueue(queue);
                puts("播放队列已清空！");
            }
            break;
        case 4:
            shuffleQueue(queue);
            break;
        default:
            puts("无效的选择，请重新输入！");
            break;
        }
    }
}

/* ========================================================================== *
 * 第八阶段：主程序整合
 * ========================================================================== */

int main(void)
{
    ListNode *songs = NULL; /* 歌曲库（单链表） */
    Queue queue;            /* 播放队列 */
    Stack history;          /* 播放历史（栈） */
    int exitProgram = 0;

    initQueue(&queue);
    initStack(&history);
    srand((unsigned int)time(NULL));

    puts("欢迎使用简易音乐播放器！");

    while (!exitProgram) {
        showMainMenu();

        int choice;
        if (!readMenuChoice(&choice)) {
            puts("\n输入结束，程序退出。");
            break;
        }

        int inputFinished = 0;
        switch (choice) {
        case 0:
            exitProgram = 1;
            break;
        case 1:
            if (!songManagementMenu(&songs)) {
                inputFinished = 1;
            }
            break;
        case 2:
            if (!queueManagementMenu(songs, &queue)) {
                inputFinished = 1;
            }
            break;
        case 3:
            displayStack(&history);
            break;
        case 4:
            playNextFromQueue(&queue, &history);
            break;
        case 5:
            playRandomSong(songs, &history);
            break;
        case 6:
            replayLastSong(&queue, &history);
            break;
        case 7:
            clearHistoryWithPrompt(&history);
            break;
        default:
            puts("无效的选择，请重新输入！");
            break;
        }

        if (inputFinished) {
            puts("\n输入结束，程序退出。");
            exitProgram = 1;
        }
    }

    /* 无论正常退出还是输入结束，都释放全部动态内存，避免内存泄漏。 */
    freeSongList(&songs);
    clearQueue(&queue);
    clearStack(&history);
    puts("感谢使用，再见！");
    return 0;
}
