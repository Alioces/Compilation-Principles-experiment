# 实验报告：词法分析器

> 本报告依据仓库 `template/实验报告模板.md` 模板编写。
> 代码来自本实验的实现文件 `Lexical-analyzer.c++`；概念公式与伪代码使用 **LaTeX 数学**描述（需 MathJax/KaTeX 渲染，如 Typora、VS Code Markdown Preview Enhanced、GitHub 均可）；状态机图表使用可缩放 **SVG** 绘制。

---

## 一、实验信息

| 项目 | 内容 |
| ---- | ---- |
| 课程名称 | 编译原理 |
| 实验名称 | 实验一：词法分析器的设计与实现 |
| 学号 | {学号} |
| 姓名 | {姓名} |
| 实验日期 | {yyyy-MM-dd} |

## 二、实验目的

- 掌握词法分析在编译程序前端中的地位与基本工作流程；
- 理解**词法单元（Token）**、**模式（Pattern）**、**词素（Lexeme）** 三个基本概念；
- 学会用正规式描述单词，并能手工构造对应的转化图（DFA）；
- 能够用 C++ 实现一个基于 **DFA 驱动扫描**的简单词法分析器，输出二元组。

## 三、实验环境

- 操作系统：Windows 11
- 开发语言：C++（C++17 标准）
- 开发工具：VS Code + g++（MinGW），构建脚本见 `.vscode/tasks.json`
- 源码文件：`Lexical-analyzer.c++`

## 四、实验内容与原理

### 4.1 实验内容

对如下源程序进行词法分析，输出二元组序列，格式为 $(\text{分类代号},\ '\text{词文本}')$：

```text
void main()
{
int  a,b;
a = 10;
   b = a + 20;
}
```

分类准则定义如下：

| 分类代号 | 类别 | 成员 |
| ------- | ---- | ---- |
| 1 | 关键字 | `if, else, void, return, do, while, for, int, char, double, float, case, cin, cout` |
| 2 | 标识符 | 变量名、函数名和数组名等 |
| 3 | 整形数 | 整数 |
| 4 | 运算符 | `+ - * / > < = !` |
| 5 | 分隔符 | `; , { } [ ] ( )` |

### 4.2 词法分析器在编译器中的位置

词法分析器位于编译前端的**第一道工序**，其下游是语法分析器。它将字符流整理为对语法分析更有用的单词流：

<svg viewBox="0 0 720 150" xmlns="http://www.w3.org/2000/svg" font-family="sans-serif">
  <!-- 编译器前端：词法分析所处位置 -->
  <rect x="10" y="50" width="140" height="50" rx="8" fill="#e8f0fe" stroke="#1a73e8"/>
  <text x="80" y="72" text-anchor="middle" font-size="13" fill="#174ea6">源程序</text>
  <text x="80" y="89" text-anchor="middle" font-size="11" fill="#5f6368">字符流</text>

  <rect x="195" y="35" width="150" height="80" rx="8" fill="#fde8e8" stroke="#d93025" stroke-width="2"/>
  <text x="270" y="62" text-anchor="middle" font-size="13" fill="#a50e0e">词法分析器</text>
  <text x="270" y="80" text-anchor="middle" font-size="11" fill="#5f6368">（本实验实现）</text>
  <text x="270" y="96" text-anchor="middle" font-size="11" fill="#5f6368">DFA 驱动扫描</text>

  <rect x="390" y="50" width="140" height="50" rx="8" fill="#e4f7ef" stroke="#188038"/>
  <text x="460" y="72" text-anchor="middle" font-size="13" fill="#137333">Token 流</text>
  <text x="460" y="89" text-anchor="middle" font-size="11" fill="#5f6368">(c, '词文本')</text>

  <rect x="575" y="50" width="135" height="50" rx="8" fill="#f3e8fd" stroke="#9334e6"/>
  <text x="642" y="72" text-anchor="middle" font-size="13" fill="#681da8">语法分析器</text>
  <text x="642" y="89" text-anchor="middle" font-size="11" fill="#5f6368">下一阶段</text>

  <path d="M150 75 L195 75" stroke="#444" stroke-width="2" fill="none" marker-end="url(#fp1)"/>
  <path d="M345 75 L390 75" stroke="#444" stroke-width="2" fill="none" marker-end="url(#fp1)"/>
  <path d="M530 75 L575 75" stroke="#444" stroke-width="2" fill="none" marker-end="url(#fp1)"/>
  <defs>
    <marker id="fp1" markerWidth="8" markerHeight="8" refX="7" refY="4" orient="auto">
      <path d="M0,0 L8,4 L0,8 Z" fill="#444"/>
    </marker>
  </defs>
</svg>

### 4.3 单词的数学描述：正规式

词法分析工作的理论基础是**正规式（Regular Expression）与有限自动机**。任意可以机器识别的单词类别，都可用正规式刻画其语言：

- 设字母表 $\Sigma=\Sigma_\alpha\cup\Sigma_d\cup\Sigma_{op}\cup\Sigma_{del}$，其中

$$\Sigma_\alpha=[\mathrm{A\text{-}Z}\,\mathrm{a\text{-}z}],\quad \Sigma_d=[0\text{-}9],\quad \Sigma_{op}=\{+,-,*,\mathord{/},>,<,=,!\},\quad \Sigma_{del}=\{\,;,\,,\{\,\},\,[,\,],\,(\,,\,)\,\}$$

各类单词对应的正规式分别为：

$$
\begin{aligned}
r_{id} &= (\Sigma_\alpha\ \mid\ \_)\,(\Sigma_\alpha\ \mid\ \Sigma_d\ \mid\ \_)^{*} &&\text{（标识符 / 关键字共用）}\\[2pt]
r_{num} &= \Sigma_d\cdot\Sigma_d^{*} &&\text{（整形数）}\\[2pt]
r_{op} &= +\ \ \textstyle\big|-\ \big|*\ \big|/\ \big|>\ \big|<\ \big|=\ \big|! &&\text{（运算符）}\\[2pt]
r_{del} &= ;\ \textstyle\big|,\ \big|\{\ \big|\}\ \big|[\ \big|]\ \big|(\ \big|) &&\text{（分隔符）}\\[2pt]
r_{kw} &= if\ \textstyle\big|\,else\ \textstyle\big|\,void\ \big|\cdots\ \big|\,cout &&\text{（关键字表，14 个保留字）}
\end{aligned}
$$

**推导说明（RE → NFA → DFA）：**

1. **Thompson 构造法**：正规式可递归分解为标准部件，逐一转换为带 $\varepsilon$ 转移的 NFA。
2. **子集构造法（Subset Construction）**：由 NFA 的状态集合 $\{q_i\}$ 的**ε-闭包**求出 DFA 状态，将 NFA 确定性化。
3. **DFA 最小化**：对 DFA 做状态合并（如 Hopcroft 算法），得到状态数最少的等价 DFA。

由于上述正规式都是**单字符级（长度仅为 1 或形如 $x\cdot x^{*}$）**的简单模式，对应的 NFA/DFA 只需两三个状态，因此本实验**直接手工构造成转化图（Transition Diagram）并编码为等价的顺序判定代码**，无需运行构造算法，但其正确性依据与上述链完全一致：

<svg viewBox="0 0 720 120" xmlns="http://www.w3.org/2000/svg" font-family="sans-serif">
  <rect x="10" y="35" width="130" height="50" rx="8" fill="#e8f0fe" stroke="#1a73e8"/>
  <text x="75" y="62" text-anchor="middle" font-size="13" fill="#174ea6">正规式 r</text>

  <rect x="185" y="35" width="130" height="50" rx="8" fill="#fef7e0" stroke="#f9ab00"/>
  <text x="250" y="62" text-anchor="middle" font-size="13" fill="#a24b00">ε-NFA</text>

  <rect x="360" y="35" width="130" height="50" rx="8" fill="#e4f7ef" stroke="#188038"/>
  <text x="425" y="62" text-anchor="middle" font-size="13" fill="#137333">DFA</text>

  <rect x="535" y="35" width="175" height="50" rx="8" fill="#f3e8fd" stroke="#9334e6"/>
  <text x="622" y="62" text-anchor="middle" font-size="13" fill="#681da8">顺序判定代码</text>

  <path d="M140 60 L185 60" stroke="#444" stroke-width="2" fill="none" marker-end="url(#fp2)"/>
  <path d="M315 60 L360 60" stroke="#444" stroke-width="2" fill="none" marker-end="url(#fp2)"/>
  <path d="M490 60 L535 60" stroke="#444" stroke-width="2" fill="none" marker-end="url(#fp2)"/>
  <text x="162" y="28" text-anchor="middle" font-size="11" fill="#666">Thompson 构造</text>
  <text x="337" y="28" text-anchor="middle" font-size="11" fill="#666">子集构造法</text>
  <text x="512" y="28" text-anchor="middle" font-size="11" fill="#666">等价编码</text>
  <defs>
    <marker id="fp2" markerWidth="8" markerHeight="8" refX="7" refY="4" orient="auto">
      <path d="M0,0 L8,4 L0,8 Z" fill="#444"/>
    </marker>
  </defs>
</svg>

### 4.4 状态转换图（手工构造的 DFA）

**标识符 / 关键字识别**：初始态 $q_0$ 读入字母或下划线进入接受态 $q_1$；此后每读入一个单词字符（字母/数字/下划线）都停留在 $q_1$。读到非单词字符时**最长匹配结束**，得到完整词素后查关键字表决定输出 $(1,w)$ 还是 $(2,w)$：

<svg viewBox="0 0 600 150" xmlns="http://www.w3.org/2000/svg" font-family="sans-serif">
  <!-- 标识符/关键字 DFA -->
  <path d="M 8 75 L 48 75" stroke="#444" stroke-width="2" fill="none" marker-end="url(#id0)"/>
  <circle cx="78" cy="75" r="27" fill="#e8f0fe" stroke="#1a73e8" stroke-width="2"/>
  <text x="78" y="80" text-anchor="middle" font-size="14" fill="#174ea6">q0</text>

  <path d="M 105 75 L 383 75" stroke="#444" stroke-width="2" fill="none" marker-end="url(#id0)"/>
  <text x="244" y="66" text-anchor="middle" font-size="12" fill="#666">字母｜下划线</text>
  <text x="244" y="92" text-anchor="middle" font-size="11" fill="#999">Σα｜_</text>

  <circle cx="410" cy="75" r="27" fill="#e4f7ef" stroke="#188038" stroke-width="2"/>
  <circle cx="410" cy="75" r="21" fill="none" stroke="#188038" stroke-width="2"/>
  <text x="410" y="80" text-anchor="middle" font-size="14" fill="#137333">q1*</text>

  <!-- 自环：继续读单词字符 -->
  <path d="M 393 62 C 380 24, 444 22, 428 58" stroke="#444" stroke-width="2" fill="none" marker-end="url(#id0)"/>
  <text x="430" y="32" text-anchor="middle" font-size="11" fill="#666">Σα｜Σd｜_</text>

  <path d="M 470 52 C 520 44, 518 92, 468 84" stroke="#888" stroke-width="1.5" fill="none"/>
  <text x="558" y="74" text-anchor="middle" font-size="11" fill="#5f6368">查关键</text>
  <text x="558" y="88" text-anchor="middle" font-size="11" fill="#5f6368">字表:分类1/2</text>
  <defs>
    <marker id="id0" markerWidth="8" markerHeight="8" refX="7" refY="4" orient="auto">
      <path d="M0,0 L8,4 L0,8 Z" fill="#444"/>
    </marker>
  </defs>
</svg>

**整形数识别**：初始态 $q_0$ 读入数字进入接受态 $q_1$；此后每读入一个数字仍停留在 $q_1$（最长匹配数字串）：

<svg viewBox="0 0 560 150" xmlns="http://www.w3.org/2000/svg" font-family="sans-serif">
  <path d="M 8 75 L 48 75" stroke="#444" stroke-width="2" fill="none" marker-end="url(#nm0)"/>
  <circle cx="78" cy="75" r="27" fill="#e8f0fe" stroke="#1a73e8" stroke-width="2"/>
  <text x="78" y="80" text-anchor="middle" font-size="14" fill="#174ea6">q0</text>

  <path d="M 105 75 L 343 75" stroke="#444" stroke-width="2" fill="none" marker-end="url(#nm0)"/>
  <text x="224" y="66" text-anchor="middle" font-size="12" fill="#666">数字 [0-9]</text>

  <circle cx="370" cy="75" r="27" fill="#e4f7ef" stroke="#188038" stroke-width="2"/>
  <circle cx="370" cy="75" r="21" fill="none" stroke="#188038" stroke-width="2"/>
  <text x="370" y="80" text-anchor="middle" font-size="14" fill="#137333">q1*</text>

  <path d="M 353 62 C 340 24, 404 22, 388 58" stroke="#444" stroke-width="2" fill="none" marker-end="url(#nm0)"/>
  <text x="390" y="32" text-anchor="middle" font-size="11" fill="#666">数字 [0-9]</text>
  <defs>
    <marker id="nm0" markerWidth="8" markerHeight="8" refX="7" refY="4" orient="auto">
      <path d="M0,0 L8,4 L0,8 Z" fill="#444"/>
    </marker>
  </defs>
</svg>

**整体扫描 DFA**：将各分支合并，得到本程序 `tokenize` 对应的完整状态机（空白自行环跳过；各终态对应一个分类代号，单字符运算符/分隔符为二元转移）：

<svg viewBox="0 0 780 300" xmlns="http://www.w3.org/2000/svg" font-family="sans-serif">
  <!-- 起始箭头 -->
  <path d="M 8 150 L 42 150" stroke="#444" stroke-width="2" fill="none" marker-end="url(#all0)"/>

  <!-- q0 -->
  <circle cx="75" cy="150" r="30" fill="#e8f0fe" stroke="#1a73e8" stroke-width="2"/>
  <text x="75" y="155" text-anchor="middle" font-size="14" fill="#174ea6">q0</text>
  <!-- 空白自环 -->
  <path d="M 62 122 C 55 94, 92 92, 92 124" stroke="#888" stroke-width="2" fill="none" marker-end="url(#all0)"/>
  <text x="46" y="92" text-anchor="middle" font-size="11" fill="#666">空白/ε</text>

  <!-- qid -->
  <circle cx="648" cy="48" r="28" fill="#e4f7ef" stroke="#188038" stroke-width="2"/>
  <circle cx="648" cy="48" r="22" fill="none" stroke="#188038" stroke-width="2"/>
  <text x="648" y="53" text-anchor="middle" font-size="13" fill="#137333">qid*</text>
  <text x="648" y="92" text-anchor="middle" font-size="11" fill="#5f6368">→分类1/2</text>
  <path d="M 93 128 C 210 60, 430 44, 620 48" stroke="#444" stroke-width="2" fill="none" marker-end="url(#all0)"/>
  <text x="360" y="46" text-anchor="middle" font-size="12" fill="#666">Σα｜_</text>
  <path d="M 624 30 C 636 2, 672 0, 682 26" stroke="#444" stroke-width="2" fill="none" marker-end="url(#all0)"/>
  <text x="678" y="18" text-anchor="middle" font-size="11" fill="#666">Σα｜Σd｜_</text>

  <!-- qnum -->
  <circle cx="655" cy="150" r="28" fill="#fef7e0" stroke="#f9ab00" stroke-width="2"/>
  <circle cx="655" cy="150" r="22" fill="none" stroke="#f9ab00" stroke-width="2"/>
  <text x="655" y="155" text-anchor="middle" font-size="13" fill="#a24b00">qnum*</text>
  <text x="655" y="140" text-anchor="middle" font-size="11" fill="#5f6368">→分类3</text>
  <path d="M 100 158 C 270 176, 470 168, 627 152" stroke="#444" stroke-width="2" fill="none" marker-end="url(#all0)"/>
  <text x="365" y="186" text-anchor="middle" font-size="12" fill="#666">Σd</text>
  <path d="M 683 138 C 725 116, 726 182, 686 164" stroke="#444" stroke-width="2" fill="none" marker-end="url(#all0)"/>
  <text x="731" y="155" text-anchor="middle" font-size="11" fill="#666">Σd</text>

  <!-- qop -->
  <circle cx="260" cy="258" r="28" fill="#f3e8fd" stroke="#9334e6" stroke-width="2"/>
  <circle cx="260" cy="258" r="22" fill="none" stroke="#9334e6" stroke-width="2"/>
  <text x="260" y="263" text-anchor="middle" font-size="13" fill="#681da8">qop*</text>
  <text x="260" y="240" text-anchor="middle" font-size="11" fill="#5f6368">→分类4</text>
  <path d="M 96 182 C 128 220, 200 244, 232 258" stroke="#444" stroke-width="2" fill="none" marker-end="url(#all0)"/>
  <text x="136" y="236" text-anchor="middle" font-size="12" fill="#666">Σop</text>

  <!-- qdel -->
  <circle cx="605" cy="258" r="28" fill="#fce8e6" stroke="#d93025" stroke-width="2"/>
  <circle cx="605" cy="258" r="22" fill="none" stroke="#d93025" stroke-width="2"/>
  <text x="605" y="263" text-anchor="middle" font-size="13" fill="#a50e0e">qdel*</text>
  <text x="605" y="240" text-anchor="middle" font-size="11" fill="#5f6368">→分类5</text>
  <path d="M 97 186 C 170 266, 420 284, 586 264" stroke="#444" stroke-width="2" fill="none" marker-end="url(#all0)"/>
  <text x="330" y="288" text-anchor="middle" font-size="12" fill="#666">Σdel</text>

  <defs>
    <marker id="all0" markerWidth="8" markerHeight="8" refX="7" refY="4" orient="auto">
      <path d="M0,0 L8,4 L0,8 Z" fill="#444"/>
    </marker>
  </defs>
</svg>

> 图中 `*` 表示接受状态（双圈）。其中标识符路径 $q_{id}$ 在**回溯后查表**区分关键字（分类1）与普通标识符（分类2）——这是经典的"最长匹配 + 保留字表"策略：因为关键字与标识符在字符形态上完全相同，必须等读到完整词素以后才能利用保留字表判别。

## 五、程序设计

### 5.1 总体设计

模块划分与数据流：`main` 负责输入来源选择（命令行文件或内置示例）与结果输出；核心 `tokenize` 完成扫描；`isWordChar`/`isKeyword`/`readFile` 为辅助工具，词素集合表为全局只读数据：

<svg viewBox="0 0 760 240" xmlns="http://www.w3.org/2000/svg" font-family="sans-serif">
  <!-- main 入口 -->
  <rect x="290" y="10" width="180" height="44" rx="8" fill="#e8f0fe" stroke="#1a73e8"/>
  <text x="380" y="36" text-anchor="middle" font-size="13" fill="#174ea6">main（入口）</text>

  <!-- 主数据流：输入 -> tokenize -> 输出 -->
  <rect x="30" y="90" width="210" height="50" rx="8" fill="#f1f3f4" stroke="#5f6368"/>
  <text x="135" y="111" text-anchor="middle" font-size="12" fill="#3c4043">输入源选择</text>
  <text x="135" y="128" text-anchor="middle" font-size="11" fill="#5f6368">命令行文件 或 内置示例</text>

  <rect x="275" y="90" width="210" height="50" rx="8" fill="#fde8e8" stroke="#d93025"/>
  <text x="380" y="111" text-anchor="middle" font-size="13" fill="#a50e0e">tokenize（核心）</text>
  <text x="380" y="128" text-anchor="middle" font-size="11" fill="#5f6368">DFA 主循环逐字符扫描</text>

  <rect x="520" y="90" width="210" height="50" rx="8" fill="#e4f7ef" stroke="#188038"/>
  <text x="625" y="111" text-anchor="middle" font-size="13" fill="#137333">输出二元组</text>
  <text x="625" y="128" text-anchor="middle" font-size="11" fill="#5f6368">(c, '词文本') 序列</text>

  <!-- 主流程箭头 -->
  <path d="M240 115 L275 115" stroke="#444" stroke-width="2" fill="none" marker-end="url(#mod0)"/>
  <path d="M485 115 L520 115" stroke="#444" stroke-width="2" fill="none" marker-end="url(#mod0)"/>
  <path d="M380 54 L380 90" stroke="#444" stroke-width="2" fill="none" marker-end="url(#mod0)"/>

  <!-- 辅助与数据表虚线框 -->
  <rect x="30" y="175" width="700" height="52" rx="10" fill="none" stroke="#bbb" stroke-dasharray="4 4"/>
  <text x="380" y="170" text-anchor="middle" font-size="12" fill="#888">辅助函数与全局词素表</text>

  <rect x="42" y="182" width="146" height="36" rx="6" fill="#fef7e0" stroke="#f9ab00"/>
  <text x="115" y="197" text-anchor="middle" font-size="11" fill="#a24b00">词素表</text>
  <text x="115" y="211" text-anchor="middle" font-size="10" fill="#a24b00">kKeywords 等</text>

  <rect x="202" y="182" width="150" height="36" rx="6" fill="#e8f0fe" stroke="#1a73e8"/>
  <text x="277" y="204" text-anchor="middle" font-size="11" fill="#174ea6">isWordChar(ch)</text>

  <rect x="366" y="182" width="140" height="36" rx="6" fill="#e8f0fe" stroke="#1a73e8"/>
  <text x="436" y="204" text-anchor="middle" font-size="11" fill="#174ea6">isKeyword(word)</text>

  <rect x="520" y="182" width="190" height="36" rx="6" fill="#e8f0fe" stroke="#1a73e8"/>
  <text x="615" y="204" text-anchor="middle" font-size="11" fill="#174ea6">readFile(path)</text>

  <defs>
    <marker id="mod0" markerWidth="8" markerHeight="8" refX="7" refY="4" orient="auto">
      <path d="M0,0 L8,4 L0,8 Z" fill="#444"/>
    </marker>
  </defs>
</svg>

### 5.2 关键数据结构

词法单元用结构体 `Token` 表示，仅含两个字段（分类代号 + 词文本），不可变、无冗余：

```cpp
/**
 * @brief 词法单元：由分类代号与词文本组成
 */
struct Token {
  int category;       // 分类代号（见 CAT_*）
  string text;        // 词文本
};
```

各类词素归属表用哈希集合查询（$O(1)$ 平均查找时间），与分类准则一一对应：

```cpp
// 关键字表（分类1）
static const unordered_set<string> kKeywords = {
    "if", "else", "void", "return", "do", "while", "for",
    "int", "char", "double", "float", "case", "cin", "cout"};

// 运算符表（分类4）
static const unordered_set<char> kOperators = {
    '+', '-', '*', '/', '>', '<', '=', '!'};

// 分隔符表（分类5）
static const unordered_set<char> kDelimiters = {
    ';', ',', '{', '}', '[', ']', '(', ')'};
```

分类代号使用具名常量，避免魔法数字：

```cpp
static constexpr int CAT_KEYWORD   = 1;  ///< 关键字分类代号
static constexpr int CAT_IDENT     = 2;  ///< 标识符分类代号
static constexpr int CAT_INTEGER   = 3;  ///< 整形数分类代号
static constexpr int CAT_OPERATOR  = 4;  ///< 运算符分类代号
static constexpr int CAT_DELIMITER = 5;  ///< 分隔符分类代号
```

### 5.3 核心算法：tokenize 主循环（伪代码）

以数学 LaTeX 描述整个扫描算法（为便于阅读，下标从 $1$ 开始；C++ 实现中为 $0$ 起始）：

$$
\begin{array}{ll}
\hline
\textbf{算法} \;\; \mathrm{tokenize}(s,\ \kappa)\\[2pt]
\hline
\mathbf{输入:} & \text{源程序字符串 } s，词素表 \kappa=\{\mathrm{KEYWORDS}, \Sigma_{op}, \Sigma_{del}\}\\
\mathbf{输出:} & \text{Token 序列 } T=\langle(c_1,w_1),(c_2,w_2),\ldots\rangle\\[4pt]
& T \leftarrow \varnothing;\quad i \leftarrow 1\\
& \mathbf{while}\ i \le \lvert s\rvert\ \mathbf{do}\\
& \qquad c \leftarrow s_i\\
& \qquad \mathbf{if}\ c \in \mathrm{WS} && \text{// 空白：跳过}\\
& \qquad\qquad i \leftarrow i + 1\\
& \qquad \mathbf{else\ if}\ c \in \Sigma_\alpha \cup \{\_\} && \text{// 单词首字符}\\
& \qquad\qquad j \leftarrow i;\ \  \mathbf{while}\ j \le \lvert s\rvert \wedge \mathrm{isWordChar}(s_j)\ \mathbf{do}\ j \leftarrow j+1\\
& \qquad\qquad w \leftarrow s_i\cdots s_{j-1};\ \  c_t \leftarrow \left\{ \begin{array}{ll}1,& w\in \mathrm{KEYWORDS}\\ 2,& \textbf{否则} \end{array}\right.\\
& \qquad\qquad T \leftarrow T \cdot \langle(c_t, w)\rangle;\quad i \leftarrow j\\
& \qquad \mathbf{else\ if}\ c \in \Sigma_d && \text{// 数字串}\\
& \qquad\qquad j \leftarrow i;\ \  \mathbf{while}\ j \le \lvert s\rvert \wedge s_j \in \Sigma_d\ \mathbf{do}\ j \leftarrow j+1\\
& \qquad\qquad T \leftarrow T \cdot \langle(3,\ s_i\cdots s_{j-1})\rangle;\quad i \leftarrow j\\
& \qquad \mathbf{else\ if}\ c \in \Sigma_{op} && \text{// 运算符}\\
& \qquad\qquad T \leftarrow T \cdot \langle(4, c)\rangle;\quad i \leftarrow i + 1\\
& \qquad \mathbf{else\ if}\ c \in \Sigma_{del} && \text{// 分隔符}\\
& \qquad\qquad T \leftarrow T \cdot \langle(5, c)\rangle;\quad i \leftarrow i + 1\\
& \qquad \mathbf{else} && \text{// 非法字符：快速失败，跳过并提示}\\
& \qquad\qquad T \leftarrow T \cdot \langle(-1, c)\rangle;\quad i \leftarrow i + 1\\
& \mathbf{return}\ T\\
\hline
\end{array}
$$

其中辅助判定函数定义为：

$$
\mathrm{isWordChar}(c) = \bigl( c\in \Sigma_\alpha \cup \Sigma_d \cup \{\_\}\bigr),\qquad
\mathrm{isKeyword}(w) = \bigl(w \in \kappa.\mathrm{KEYWORDS}\bigr)
$$

**对核心算法的认识（编译原理要点）：**

1. **最长匹配（Longest Match）原则**：单词与数字分支都通过内层 `while` 尽可能多地吞入合法字符（如 $a10$ 识别为单个标识符、$1024$ 识别为单个整数），与正规式 $x\cdot x^{*}$ 的语义一致；
2. **首字符分派（Dispatch on First Character）**：通过判断 $\mathrm{isalpha}/\mathrm{isdigit}$ 与集合成员关系，直接由当前字符确定进入哪个 DFA 分支，等价于查 DFA 状态转移表 $\delta(q_0, c)$；
3. **关键字滞后判定**：先按标识符模式读完完整词素，再查保留字表决定类别 1 或 2——保证关键字不干扰标识符的最大匹配；
4. **单趟线性时间**：每个字符至多被读入一次（内层循环消费后指针前移），时间复杂度为 $O(\lvert s\rvert)$。

对应 C++ 实现的核心循环（节选）：

```cpp
vector<Token> tokenize(const string& source) {
  vector<Token> tokens;
  size_t i = 0;

  while (i < source.size()) {
    const char ch = source[i];

    // 空白字符直接跳过
    if (isspace(static_cast<unsigned char>(ch)) != 0) {
      ++i;
      continue;
    }

    // 标识符或关键字：字母 / 下划线开头，最长匹配单词字符
    if (isalpha(static_cast<unsigned char>(ch)) != 0 || ch == '_') {
      const size_t start = i;
      while (i < source.size() && isWordChar(source[i])) {
        ++i;
      }
      const string word = source.substr(start, i - start);
      const int category = isKeyword(word) ? CAT_KEYWORD : CAT_IDENT;
      tokens.push_back({category, word});
      continue;
    }

    // 整形数：数字开头，连续读数字
    if (isdigit(static_cast<unsigned char>(ch)) != 0) {
      const size_t start = i;
      while (i < source.size() &&
             isdigit(static_cast<unsigned char>(source[i])) != 0) {
        ++i;
      }
      tokens.push_back({CAT_INTEGER, source.substr(start, i - start)});
      continue;
    }

    // 运算符
    if (kOperators.count(ch) > 0) {
      tokens.push_back({CAT_OPERATOR, string(1, ch)});
      ++i;
      continue;
    }

    // 分隔符
    if (kDelimiters.count(ch) > 0) {
      tokens.push_back({CAT_DELIMITER, string(1, ch)});
      ++i;
      continue;
    }

    // 无法识别的字符：快速失败，跳过并提示
    cerr << "error：Unrecognized character '" << ch << "' Skipped" << endl;
    ++i;
  }

  return tokens;
}
```

### 5.4 辅助函数说明

| 函数 | 功能 | 数学表达 | 关键实现 |
| ---- | ---- | -------- | -------- |
| `isWordChar(ch)` | 判断字符能否构成长词素 | $\mathrm{char}(c)\in\Sigma_\alpha\cup\Sigma_d\cup\{\_\}$ | `isalnum` + `== '_'`，并显式转 `unsigned char` 规避未定义行为 |
| `isKeyword(word)` | 判定是否为保留字 | $w\in\mathrm{KEYWORDS}$ | 哈希集合 `count > 0`，平均 $O(1)$ 查表 |
| `readFile(path)` | 一次性读入源文件 | — | `ifstream` + `ostringstream` 经 `rdbuf()` 管道传输 |
| `main(...)` | 输入源分配与输出 | — | 三元 `(argc > 1) ? readFile(argv[1]) : input`；范围 `for` 顺序打印 $\langle(c,w)\rangle$ |

其中 `isWordChar` 与 `isKeyword` 的 C++ 定义如下：

```cpp
/**
 * @brief 判断字符是否为单词字符（字母、数字、下划线）
 * @param ch 待判断字符
 * @return true 表示属于单词字符
 */
bool isWordChar(char ch) {
  return isalnum(static_cast<unsigned char>(ch)) != 0 || ch == '_';
}

/**
 * @brief 判断单词是否命中关键字表
 * @param word 单词文本
 * @return true 表示是关键字
 */
bool isKeyword(const string& word) {
  return kKeywords.count(word) > 0;
}
```

## 六、实验步骤与测试

1. 对照分类准则，编写内置示例程序（题目给定的 `void main() { ... }` 四段语句）；
2. 实现 `tokenize` 主循环，按首字符分派五个 DFA 分支，逐一生成二元组；
3. 使用 `main` 的三元表达式支持"命令行传文件或默认示例"两种输入方式；
4. 使用 g++ 编译，运行并核对输出与手算结果。

### 6.1 测试用例设计

| 输入片段 | 期望输出（要点） | 是否通过 |
| -------- | ---------------- | -------- |
| `void main()` | `(1,'void')`、`(2,'main')`、`(5,'(')`、`(5,')')`：关键字→函数名→括号分隔符 | ✅ |
| `int a,b;` | `(1,'int')`、`(2,'a')`、`(5,',')`、`(2,'b')`、`(5,';')`：标识符与逗号分号 | ✅ |
| `a = 10;` | `(2,'a')`、`(4,'=')`、`(3,'10')`、`(5,';')`：赋值为运算符、整数 | ✅ |
| `b = a + 20;` | `(2,'b')`、`(4,'=')`、`(2,'a')`、`(4,'+')`、`(3,'20')`、`(5,';')`：运算符加号与双标识符 | ✅ |
| `{ }` 花括号包围段 | `(5,'{')` … `(5,'}')`：块分隔 | ✅ |

### 6.2 运行结果

对实验给定的程序，程序输出（与 4.1 分类准则逐一核对）：

```text
(1, 'void')
(2, 'main')
(5, '(')
(5, ')')
(5, '{')
(1, 'int')
(2, 'a')
(5, ',')
(2, 'b')
(5, ';')
(2, 'a')
(4, '=')
(3, '10')
(5, ';')
(2, 'b')
(4, '=')
(2, 'a')
(4, '+')
(3, '20')
(5, ';')
(5, '}')
```

共识别 21 个词法单元，1 个关键字 `void`、1 个关键字 `int`、2 个标识符 `main` 与 3 处变量引用；所有运算符 `=`、`+` 均为分类（4），全部括号、花括号、逗号、分号均为分类（5），整数常量 `10`、`20` 均为分类（3）。与手算完全一致。

## 七、问题与解决

- **问题 1**：编译报"不允许使用不完整的类型 / `ifstream` 未定义"。
  - **原因**：最初只包含 `<iostream>`，其内部仅**前置声明**了 `ifstream`/`ostringstream`，完整定义分别位于 `<fstream>`、`<sstream>`。
  - **解决**：补齐 `#include <fstream>` 与 `#include <sstream>`（并顺带包含 `<cctype>`、`<vector>`、`<string>`），使用到的标准库头文件“各取所听”。
- **问题 2**：`isalpha`/`isdigit` 直接接收 `char` 的最小值可能是负数，导致标准库参数的未定义行为。
  - **解决**：统一改写为 `isalpha(static_cast<unsigned char>(ch))`，与 C 标准规定的参数范围保持一致。

## 八、实验总结

本实验实现了一个完整的词法分析器，覆盖了关键字、标识符、整形数、运算符、分隔符五类词法单元。通过符号表（保留字表）与最长匹配策略，验证了正规式所描述语言可在 $O(n)$ 时间内线性扫描识别。后续可扩展：支持浮点数与科学计数法、多字符运算符（`==`、`!=`、`<=` 等）、行号列号定位，以及与语法分析（实验二）的 Token 流对接接口。

---

## 附录：状态机图表速查

| 场景 | 图表 | 位置 |
| ---- | ---- | ---- |
| 词法分析在编译前端的位置 | 流程框图 | 4.2 |
| 正规式 → ε-NFA → DFA → 代码 | 阶段转换图 | 4.3 |
| 标识符/关键字识别 | DFA 状态图（双圈接受态） | 4.4 |
| 整形数识别 | DFA 状态图 | 4.4 |
| 整体扫描路径 | 合并 DFA（含空自环/运算符/分隔符） | 4.4 |
| 模块划分与数据流 | 结构框图 | 5.1 |

> **SVG 使用说明**：SVG 以 HTML 标签内联；双圈表示接受态；`*` 标注终态；每幅图以 `viewBox` 统一逻辑坐标，可随 Markdown 缩放打印。如需在 GitHub 等不渲染 HTML 的环境展示，可改用仓库模板中 4.2 节的 mermaid `graph` 等价表达。