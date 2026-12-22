# 实验报告：LR(0) 语法分析器

> 本报告依据仓库 `template/实验报告模板.md` 模板编写。
> 代码来自本实验的实现文件 `LR0-rewrite.c++`；概念公式与伪代码使用 **LaTeX 数学**描述（需 MathJax/KaTeX 渲染，如 Typora、VS Code Markdown Preview Enhanced、GitHub 均可）；状态机与模块图表使用可缩放 **SVG** 绘制。

---

## 一、实验信息

| 项目 | 内容 |
| ---- | ---- |
| 课程名称 | 编译原理 |
| 实验名称 | 实验二：LR(0) 语法分析器的设计与实现 |
| 学号 | {学号} |
| 姓名 | {姓名} |
| 实验日期 | {yyyy-MM-dd} |

## 二、实验目的

- 理解 **LR(0) 项目、项目集、项目集规范族（识别活前缀的 DFA）** 的基本概念；
- 掌握三个核心算法：
  1. 计算闭包函数 **CLOSURE(I)**；
  2. 计算转向函数 **GO(I, X)**；
  3. 构造 **ACTION 子表与 GOTO 子表** 的算法；
- 能够为给定文法构造完整的 LR(0) 分析表，并验证分析表的正确性。

## 三、实验环境

- 操作系统：Windows 11
- 开发语言：C++（C++17 标准）
- 开发工具：VS Code + g++（MinGW-w64 8.1.0）
- 编译命令：`g++ -std=c++17 -Wall -Wextra LR0-rewrite.c++ -o LR0-rewrite.exe`
- 源码文件：`LR0-rewrite.c++`

## 四、实验内容与原理

### 4.1 实验内容

对给定文法构造 LR(0) 项目集，并通过设计 ACTION 子表和 GOTO 子表构造 LR(0) 分析表。输入产生式为：

$$
E \to aA \qquad E \to bB \qquad A \to cA \qquad A \to d \qquad B \to cB \qquad B \to d
$$

### 4.2 LR 分析在编译器前端中的位置

LR 分析是语法分析的**自底向上**方法，其核心产物是 LR 分析表：由**词法分析器**产生的记号流（此处以单字符终结符简化表示），送入 **LR 驱动算法**（状态栈 + 输入缓冲 + 分析表），在归约时执行相应的**语法制导翻译**动作：

<svg viewBox="0 0 800 170" xmlns="http://www.w3.org/2000/svg" font-family="sans-serif">
  <rect x="10" y="60" width="150" height="50" rx="8" fill="#e8f0fe" stroke="#1a73e8"/>
  <text x="85" y="82" text-anchor="middle" font-size="13" fill="#174ea6">词法分析器</text>
  <text x="85" y="99" text-anchor="middle" font-size="11" fill="#5f6368">记号流 a,b,c,d</text>

  <rect x="240" y="35" width="180" height="100" rx="10" fill="#fde8e8" stroke="#d93025" stroke-width="2"/>
  <text x="330" y="60" text-anchor="middle" font-size="13" fill="#a50e0e">LR(0) 分析器</text>
  <text x="330" y="80" text-anchor="middle" font-size="11" fill="#5f6368">（本实验实现构造）</text>
  <text x="330" y="98" text-anchor="middle" font-size="11" fill="#5f6368">状态栈 + 分析表</text>
  <text x="330" y="116" text-anchor="middle" font-size="11" fill="#5f6368">移进 / 归约 / 接受</text>

  <rect x="520" y="60" width="150" height="50" rx="8" fill="#e4f7ef" stroke="#188038"/>
  <text x="595" y="82" text-anchor="middle" font-size="13" fill="#137333">分析树/中间表示</text>
  <text x="595" y="99" text-anchor="middle" font-size="11" fill="#5f6368">接受或拒绝</text>

  <rect x="150" y="60" width="80" height="50" rx="4" fill="#fef7e0" stroke="#f9ab00"/>
  <text x="190" y="82" text-anchor="middle" font-size="13" fill="#a24b00">LR 分析表</text>
  <text x="190" y="99" text-anchor="middle" font-size="11" fill="#5f6368">ACTION|GOTO</text>

  <path d="M160 85 L240 85" stroke="#444" stroke-width="2" fill="none" marker-end="url(#lrpos0)"/>
  <path d="M420 85 L520 85" stroke="#444" stroke-width="2" fill="none" marker-end="url(#lrpos0)"/>
  <defs>
    <marker id="lrpos0" markerWidth="8" markerHeight="8" refX="7" refY="4" orient="auto">
      <path d="M0,0 L8,4 L0,8 Z" fill="#444"/>
    </marker>
  </defs>
</svg>

### 4.3 LR(0) 项目与项目集

**定义 1（LR(0) 项目）** 在产生式右部的某个位置放置圆点 $\cdot$，得到形如 $[A \to \alpha \cdot \beta]$ 的式子称为该产生式的 **LR(0) 项目**。例如 $A \to cA$ 产生 $3$ 个项目：

$$
[A \to \cdot cA],\qquad [A \to c\cdot A],\qquad [A \to cA\cdot]
$$

圆点把右部划分为“已经看到的部分 $\alpha$”与“期待看到的部分 $\beta$”。若 $\beta$ 为空，称该项目为**完整项目（归约项目）**。

**定义 2（增广文法）** 为保证分析器能唯一识别“分析结束”，给文法添加一个**开始产生式** $S' \to S$，其中 $S$ 为原开始符号。本实验增广后文法为：

$$
S' \to E \qquad E \to aA \qquad E \to bB \qquad A \to cA \qquad A \to d \qquad B \to cB \qquad B \to d
$$

### 4.4 CLOSURE(I) 闭包算法

**定义 3（闭包）** 对项目集 $I$，其闭包 $\mathrm{CLOSURE}(I)$ 是满足下列两条的最小项目集 $J$：

$$
\begin{aligned}
& 1.\quad I \subseteq J;\\
& 2.\quad \text{若 } [A \to \alpha \cdot B\beta] \in J,\ B \in V_N,\ \text{则 } \forall (B\to\gamma)\in P:\ [B \to \cdot \gamma] \in J.
\end{aligned}
$$

> **直觉**：项目 $[E \to \cdot aA]$ 表示“当前正要识别 $E$，而 $E$ 可由 $aA$ 推导”。若圆点后是非终结符（如 $[S' \to \cdot E]$），则必须先识别 $E$ 的某个右部，故把 $E$ 的所有产生式的初始项目一并加入“待选项集合”。**这种“以待识别符号为目标的展开”就是闭包**。

闭包的 LaTeX 伪代码（不动点迭代）：

$$
\begin{array}{ll}
\hline
\textbf{算法 1} \;\; \mathrm{CLOSURE}(I)\\[2pt]
\hline
\mathbf{输入:} & \text{项目集 } I\\
\mathbf{输出:} & \text{闭包 } J\\
& J \leftarrow I\\
& \mathbf{repeat}\\
& \qquad changed \leftarrow \mathbf{false}\\
& \qquad \mathbf{for}\ \text{每个 } [A \to \alpha \cdot B\beta] \in J,\ B \in V_N:\\
& \qquad\qquad \mathbf{for}\ \text{每条产生式}\ (B \to \gamma) \in P:\\
& \qquad\qquad\qquad \mathbf{if}\ [B \to \cdot \gamma] \notin J:\\
& \qquad\qquad\qquad\qquad J \leftarrow J \cup \{[B \to \cdot \gamma]\};\quad changed \leftarrow \mathbf{true}\\
& \mathbf{until}\ \neg changed\\
& \mathbf{return}\ J\\
\hline
\end{array}
$$

> 为什么用 `repeat-until`（不动点）而不是单层 `for`？因为新加入的 $[B \to \cdot \gamma]$ 圆点后可能又是非终结符（如 $[S' \to \cdot E]$ 展开出 $[E \to \cdot aA]$；若 $\gamma$ 以非终结符开头则需继续）。**直到不再有新项目加入为止**，等价于数学上的最小不动点。

### 4.5 GO(I, X) 转向函数

**定义 4（转向函数）** 对项目集 $I$ 与文法符号 $X$：

$$
\mathrm{GO}(I, X) = \mathrm{CLOSURE}\Bigl(\ \{[A \to \alpha X \cdot \beta] \mid [A \to \alpha \cdot X\beta] \in I\}\ \Bigr)
$$

**两步执行**：① 把 $I$ 中“圆点恰好在 $X$ 之前”的项目圆点右移一位（消费一个符号 $X$）；② 对结果再求闭包，补全该状态下所有待识别项。

$$
\begin{array}{ll}
\hline
\textbf{算法 2} \;\; \mathrm{GO}(I, X)\\[2pt]
\hline
\mathbf{输入:} & \text{项目集 } I,\ \text{文法符号 } X\\
\mathbf{输出:} & \text{目标项目集}\\
& M \leftarrow \varnothing\\
& \mathbf{for}\ \text{每个 } [A \to \alpha \cdot X\beta] \in I:\\
& \qquad M \leftarrow M \cup \{[A \to \alpha X \cdot \beta]\}\\
& \mathbf{return}\ \mathrm{CLOSURE}(M)\\
\hline
\end{array}
$$

> 例：取 $I_2=\{[E \to a\cdot A],\ [A \to \cdot cA],\ [A \to \cdot d]\}$，则
> $\mathrm{GO}(I_2, c)$：圆点右移得 $\{[A \to c\cdot A]\}$，闭包后得 $\mathrm{GO}(I_2,c)=I_5$。见下文 4.6。

### 4.6 项目集规范族 C（识别活前缀的 DFA）

**定义 5（规范族）** 从初始项目集 $I_0=\mathrm{CLOSURE}(\{[S' \to \cdot S]\})$ 出发，反复应用 GO 函数得到的全部项目集，记为 $\{I_0,I_1,\ldots,I_n\}$。把项目集看作状态、符号转移看作边，**规范族正是一台识别所有活前缀的 DFA**。

$$
\begin{array}{ll}
\hline
\textbf{算法 3} \;\; \text{构造规范族 } C\\[2pt]
\hline
\mathbf{输入:} & \text{增广文法 } G'\\
\mathbf{输出:} & C = \{I_0,I_1,\ldots,I_n\}\\
& I_0 \leftarrow \mathrm{CLOSURE}(\{[S' \to \cdot S]\});\quad C \leftarrow \{I_0\}\\
& \text{队列 } Q \leftarrow \{I_0\}\\
& \mathbf{while}\ Q \neq \varnothing:\\
& \qquad I \leftarrow Q.\mathrm{dequeue}()\\
& \qquad \mathbf{for}\ \text{每个出现在圆点后的符号 } X:\\
& \qquad\qquad J \leftarrow \mathrm{GO}(I, X)\\
& \qquad\qquad \mathbf{if}\ J \notin C:\\
& \qquad\qquad\qquad C \leftarrow C \cup \{J\};\quad Q.\mathrm{enqueue}(J)\ \ \text{// 新状态还需扩展}\\
& \mathbf{return}\ C\\
\hline
\end{array}
$$

本实验文法得到 **12 个状态**（与程序输出完全一致）。完整项目集如下：

| 状态 | 项目集 | 状态 | 项目集 |
| ---- | ------ | ---- | ------ |
| $I_0$ | $\{[S'\to\cdot E],\ [E\to\cdot aA],\ [E\to\cdot bB]\}$ | $I_6$ | $\{[A\to d\cdot]\}$ |
| $I_1$ | $\{[S'\to E\cdot]\}$ | $I_7$ | $\{[E\to bB\cdot]\}$ |
| $I_2$ | $\{[E\to a\cdot A],\ [A\to\cdot cA],\ [A\to\cdot d]\}$ | $I_8$ | $\{[B\to\cdot cB],\ [B\to c\cdot B],\ [B\to\cdot d]\}$ |
| $I_3$ | $\{[E\to b\cdot B],\ [B\to\cdot cB],\ [B\to\cdot d]\}$ | $I_9$ | $\{[B\to d\cdot]\}$ |
| $I_4$ | $\{[E\to aA\cdot]\}$ | $I_{10}$ | $\{[A\to cA\cdot]\}$ |
| $I_5$ | $\{[A\to\cdot cA],\ [A\to c\cdot A],\ [A\to\cdot d]\}$ | $I_{11}$ | $\{[B\to cB\cdot]\}$ |

对应的识别活前缀 DFA（12 个状态，双圈为完整项目/归约状态，$I_1$ 为接受状态）：

<svg viewBox="0 0 980 400" xmlns="http://www.w3.org/2000/svg" font-family="sans-serif">
  <!-- 起始箭头 -->
  <path d="M 8 70 L 60 70" stroke="#444" stroke-width="2" fill="none" marker-end="url(#d0)"/>

  <!-- 第一行：I0 I2 I3 -->
  <g>
    <circle cx="90" cy="70" r="26" fill="#e8f0fe" stroke="#1a73e8" stroke-width="2"/>
    <text x="90" y="75" text-anchor="middle" font-size="14" fill="#174ea6">I0</text>
  </g>
  <g>
    <circle cx="360" cy="70" r="26" fill="#f1f3f4" stroke="#5f6368" stroke-width="2"/>
    <text x="360" y="75" text-anchor="middle" font-size="14" fill="#3c4043">I2</text>
  </g>
  <g>
    <circle cx="680" cy="70" r="26" fill="#f1f3f4" stroke="#5f6368" stroke-width="2"/>
    <text x="680" y="75" text-anchor="middle" font-size="14" fill="#3c4043">I3</text>
  </g>

  <!-- I0 -> a -> I2 ; I0 -> b -> I3（弧线） -->
  <path d="M 116 70 L 330 70" stroke="#444" stroke-width="2" fill="none" marker-end="url(#d0)"/>
  <text x="220" y="58" text-anchor="middle" font-size="12" fill="#a24b00">a</text>
  <path d="M 110 60 Q 420 14 652 58" stroke="#444" stroke-width="2" fill="none" marker-end="url(#d0)"/>
  <text x="420" y="26" text-anchor="middle" font-size="12" fill="#a24b00">b</text>

  <!-- I0 -> E -> I1 -->
  <path d="M 90 96 L 90 172" stroke="#444" stroke-width="2" fill="none" marker-end="url(#d0)"/>
  <text x="103" y="135" text-anchor="middle" font-size="12" fill="#188038">E</text>
  <g>
    <circle cx="90" cy="202" r="26" fill="#e4f7ef" stroke="#188038" stroke-width="2"/>
    <circle cx="90" cy="202" r="20" fill="none" stroke="#188038" stroke-width="2"/>
    <text x="90" y="207" text-anchor="middle" font-size="14" fill="#137333">I1</text>
  </g>
  <text x="58" y="246" text-anchor="middle" font-size="11" fill="#137333">acc</text>

  <!-- 第二行：I5 I8 -->
  <g>
    <circle cx="360" cy="200" r="26" fill="#f1f3f4" stroke="#5f6368" stroke-width="2"/>
    <text x="360" y="205" text-anchor="middle" font-size="14" fill="#3c4043">I5</text>
  </g>
  <g>
    <circle cx="680" cy="200" r="26" fill="#f1f3f4" stroke="#5f6368" stroke-width="2"/>
    <text x="680" y="205" text-anchor="middle" font-size="14" fill="#3c4043">I8</text>
  </g>

  <!-- I2 -> c -> I5 ; I3 -> c -> I8 -->
  <path d="M 360 96 L 360 170" stroke="#444" stroke-width="2" fill="none" marker-end="url(#d0)"/>
  <text x="373" y="135" text-anchor="middle" font-size="12" fill="#a24b00">c</text>
  <path d="M 680 96 L 680 170" stroke="#444" stroke-width="2" fill="none" marker-end="url(#d0)"/>
  <text x="693" y="135" text-anchor="middle" font-size="12" fill="#a24b00">c</text>

  <!-- 自环 c（I5 I8） -->
  <path d="M 336 192 C 296 162 296 238 342 208" stroke="#444" stroke-width="2" fill="none" marker-end="url(#d0)"/>
  <text x="316" y="192" text-anchor="middle" font-size="11" fill="#a24b00">c</text>
  <path d="M 658 194 C 618 164 618 238 664 208" stroke="#444" stroke-width="2" fill="none" marker-end="url(#d0)"/>
  <text x="638" y="194" text-anchor="middle" font-size="11" fill="#a24b00">c</text>

  <!-- I2 -> A -> I4 ；I5 -> A -> I10 -->
  <g>
    <circle cx="300" cy="340" r="26" fill="#e4f7ef" stroke="#188038" stroke-width="2"/>
    <circle cx="300" cy="340" r="20" fill="none" stroke="#188038" stroke-width="2"/>
    <text x="300" y="345" text-anchor="middle" font-size="14" fill="#137333">I4</text>
  </g>
  <path d="M 340 88 C 320 170 310 290 305 312" stroke="#444" stroke-width="2" fill="none" marker-end="url(#d0)"/>
  <text x="316" y="200" text-anchor="middle" font-size="12" fill="#188038">A</text>

  <g>
    <circle cx="160" cy="340" r="26" fill="#e4f7ef" stroke="#188038" stroke-width="2"/>
    <circle cx="160" cy="340" r="20" fill="none" stroke="#188038" stroke-width="2"/>
    <text x="160" y="345" text-anchor="middle" font-size="14" fill="#137333">I10</text>
  </g>
  <path d="M 336 206 C 270 260 200 305 172 320" stroke="#444" stroke-width="2" fill="none" marker-end="url(#d0)"/>
  <text x="240" y="285" text-anchor="middle" font-size="12" fill="#188038">A</text>

  <!-- I2 -> d -> I6 ；I5 -> d -> I6 -->
  <g>
    <circle cx="430" cy="340" r="26" fill="#e4f7ef" stroke="#188038" stroke-width="2"/>
    <circle cx="430" cy="340" r="20" fill="none" stroke="#188038" stroke-width="2"/>
    <text x="430" y="345" text-anchor="middle" font-size="14" fill="#137333">I6</text>
  </g>
  <path d="M 384 82 C 425 160 428 280 427 312" stroke="#444" stroke-width="2" fill="none" marker-end="url(#d0)"/>
  <text x="443" y="200" text-anchor="middle" font-size="12" fill="#a24b00">d</text>
  <path d="M 382 208 C 396 260 414 300 421 316" stroke="#444" stroke-width="2" fill="none" marker-end="url(#d0)"/>
  <text x="400" y="262" text-anchor="middle" font-size="11" fill="#a24b00">d</text>

  <!-- I3 -> B -> I7 ；I8 -> B -> I11 -->
  <g>
    <circle cx="650" cy="340" r="26" fill="#e4f7ef" stroke="#188038" stroke-width="2"/>
    <circle cx="650" cy="340" r="20" fill="none" stroke="#188038" stroke-width="2"/>
    <text x="650" y="345" text-anchor="middle" font-size="14" fill="#137333">I7</text>
  </g>
  <path d="M 660 88 C 648 170 646 290 648 312" stroke="#444" stroke-width="2" fill="none" marker-end="url(#d0)"/>
  <text x="626" y="200" text-anchor="middle" font-size="12" fill="#188038">B</text>

  <g>
    <circle cx="790" cy="340" r="26" fill="#e4f7ef" stroke="#188038" stroke-width="2"/>
    <circle cx="790" cy="340" r="20" fill="none" stroke="#188038" stroke-width="2"/>
    <text x="790" y="345" text-anchor="middle" font-size="14" fill="#137333">I11</text>
  </g>
  <path d="M 698 208 C 742 260 766 300 780 318" stroke="#444" stroke-width="2" fill="none" marker-end="url(#d0)"/>
  <text x="726" y="262" text-anchor="middle" font-size="12" fill="#188038">B</text>

  <!-- I3 -> d -> I9 ；I8 -> d -> I9 -->
  <g>
    <circle cx="910" cy="340" r="26" fill="#e4f7ef" stroke="#188038" stroke-width="2"/>
    <circle cx="910" cy="340" r="20" fill="none" stroke="#188038" stroke-width="2"/>
    <text x="910" y="345" text-anchor="middle" font-size="14" fill="#137333">I9</text>
  </g>
  <path d="M 703 78 C 790 170 870 280 898 322" stroke="#444" stroke-width="2" fill="none" marker-end="url(#d0)"/>
  <text x="800" y="170" text-anchor="middle" font-size="12" fill="#a24b00">d</text>
  <path d="M 706 212 C 770 270 850 302 890 320" stroke="#444" stroke-width="2" fill="none" marker-end="url(#d0)"/>
  <text x="812" y="270" text-anchor="middle" font-size="11" fill="#a24b00">d</text>

  <defs>
    <marker id="d0" markerWidth="8" markerHeight="8" refX="7" refY="4" orient="auto">
      <path d="M0,0 L8,4 L0,8 Z" fill="#444"/>
    </marker>
  </defs>
</svg>

### 4.7 ACTION 子表与 GOTO 子表的构造算法

**定义 6（分析表）** LR 分析表由两个子表组成：

- **ACTION[i, a]**：状态 $i$ 遇到终结符 $a$ 时应执行的动作（**s**=移进、**r**=归约、**acc**=接受）；
- **GOTO[i, X]**：状态 $i$ 归约出非终结符 $X$ 后应压入的状态号。

构造规则（遍历规范族中每个状态、状态的每个项目）：

$$
\begin{array}{|l|l|}
\hline
\text{项目形式} & \text{填写动作} \\ \hline
[ S' \to \alpha\cdot] \in I_i & \mathrm{ACTION}[i,\#]=\mathbf{acc} \\[2pt]
[A \to \alpha\cdot] \in I_i,\ A\neq S' & \mathrm{ACTION}[i,a]=\mathbf{r}P,\quad \forall a \in V_T\cup\{\#\} \\[2pt]
[A \to \alpha\cdot X\beta] \in I_i,\ \mathrm{GO}(I_i,X)=I_j, & X\in V_T:\ \mathrm{ACTION}[i,X]=\mathbf{s}j \\[2pt]
& X\in V_N:\ \mathrm{GOTO}[i,X]=j \\ \hline
\end{array}
$$

> **关键点（LR(0) 与 SLR(1) 的本质区别）**：LR(0) 归约规则对**全部终结符** $a\in V_T\cup\{\#\}$ 一律归约 rP，从不查看“下一个输入符号”。而 SLR(1) 只对该非终结符的 **FOLLOW 集** 中的终结符归约。生产实践常用 SLR(1)/LR(1) 减少冲突，但 LR(0) 规则正是理解表构造算法的基础。

$$
\begin{array}{ll}
\hline
\textbf{算法 4} \;\; \text{构造 ACTION 与 GOTO 子表}\\[2pt]
\hline
\mathbf{输入:} & \text{规范族 } C=\{(I_i)_{i=0}^{n}\}\\[2pt]
\mathbf{for}\ \text{每个状态 } I_i \in C,\ \text{每个项目 } p \in I_i,\ p=[A \to \alpha\cdot\beta]:\\
& \mathbf{if}\ \beta = \varepsilon\ \ \text{（完整项目）:}\\
& \qquad \mathbf{if}\ A = S':\quad \mathrm{ACTION}[i,\#] \leftarrow \mathbf{acc}\\
& \qquad \mathbf{else}: \quad P \leftarrow A\text{ 对应产生式编号};\ \ \forall a\in V_T\cup\{\#\}:\ \mathrm{ACTION}[i,a]\leftarrow\mathbf{r}P\\
& \mathbf{else}\ \text{（非完整项目）:}\\
& \qquad X \leftarrow \beta \text{ 的首符号};\quad j \leftarrow \mathrm{GO}(I_i,X)\ \text{的状态号}\\
& \qquad \mathbf{if}\ X \in V_T:\ \mathrm{ACTION}[i,X]\leftarrow\mathbf{s}j \qquad \mathbf{else}:\ \mathrm{GOTO}[i,X]\leftarrow j\\
\hline
\end{array}
$$

## 五、程序设计

### 5.1 总体设计

程序采用“**输入文法 → 动态构造规范族 → 填两个子表 → 表格输出**”的线性流水线。核心数据统一封装在 `LR0` 类中，方法与算法一一对应：

<svg viewBox="0 0 800 260" xmlns="http://www.w3.org/2000/svg" font-family="sans-serif">
  <!-- main 入口 -->
  <rect x="280" y="10" width="240" height="42" rx="8" fill="#e8f0fe" stroke="#1a73e8"/>
  <text x="400" y="36" text-anchor="middle" font-size="13" fill="#174ea6">main（交互输入文法）</text>

  <!-- 主数据流 -->
  <rect x="30" y="80" width="170" height="50" rx="8" fill="#fef7e0" stroke="#f9ab00"/>
  <text x="115" y="101" text-anchor="middle" font-size="12" fill="#a24b00">createDFA()</text>
  <text x="115" y="118" text-anchor="middle" font-size="11" fill="#5f6368">闭包+GO 构造规范族</text>

  <rect x="235" y="80" width="170" height="50" rx="8" fill="#e4f7ef" stroke="#188038"/>
  <text x="320" y="101" text-anchor="middle" font-size="12" fill="#137333">buildGoto()</text>
  <text x="320" y="118" text-anchor="middle" font-size="11" fill="#5f6368">GOTO 子表</text>

  <rect x="440" y="80" width="170" height="50" rx="8" fill="#f3e8fd" stroke="#9334e6"/>
  <text x="525" y="101" text-anchor="middle" font-size="12" fill="#681da8">buildAction()</text>
  <text x="525" y="118" text-anchor="middle" font-size="11" fill="#5f6368">ACTION 子表</text>

  <rect x="645" y="80" width="150" height="50" rx="8" fill="#fce8e6" stroke="#d93025"/>
  <text x="720" y="101" text-anchor="middle" font-size="12" fill="#a50e0e">show() / output()</text>
  <text x="720" y="118" text-anchor="middle" font-size="11" fill="#5f6368">项目集/分析表</text>

  <path d="M400 52 L400 80" stroke="#444" stroke-width="2" fill="none" marker-end="url(#m1)"/>
  <path d="M200 105 L235 105" stroke="#444" stroke-width="2" fill="none" marker-end="url(#m1)"/>
  <path d="M405 105 L440 105" stroke="#444" stroke-width="2" fill="none" marker-end="url(#m1)"/>
  <path d="M610 105 L645 105" stroke="#444" stroke-width="2" fill="none" marker-end="url(#m1)"/>

  <!-- 支撑模块 -->
  <rect x="30" y="170" width="765" height="60" rx="10" fill="none" stroke="#bbb" stroke-dasharray="4 4"/>
  <text x="410" y="165" text-anchor="middle" font-size="12" fill="#888">LR0 类内部支撑</text>

  <rect x="42" y="182" width="180" height="40" rx="6" fill="#e8f0fe" stroke="#1a73e8"/>
  <text x="132" y="200" text-anchor="middle" font-size="11" fill="#174ea6">closure(闭包)</text>
  <text x="132" y="214" text-anchor="middle" font-size="10" fill="#5f6368">不动点迭代</text>

  <rect x="240" y="182" width="180" height="40" rx="6" fill="#e8f0fe" stroke="#1a73e8"/>
  <text x="330" y="200" text-anchor="middle" font-size="11" fill="#174ea6">goSet / findState</text>
  <text x="330" y="214" text-anchor="middle" font-size="10" fill="#5f6368">转向与状态查重</text>

  <rect x="438" y="182" width="185" height="40" rx="6" fill="#e8f0fe" stroke="#1a73e8"/>
  <text x="530" y="200" text-anchor="middle" font-size="11" fill="#174ea6">isTerminal / isNonterminal</text>
  <text x="530" y="214" text-anchor="middle" font-size="10" fill="#5f6368">符号分类</text>

  <rect x="641" y="182" width="141" height="40" rx="6" fill="#e8f0fe" stroke="#1a73e8"/>
  <text x="711" y="200" text-anchor="middle" font-size="11" fill="#174ea6">getAct / getGoto / showItem</text>
  <text x="711" y="214" text-anchor="middle" font-size="10" fill="#5f6368">表查询与渲染</text>

  <defs>
    <marker id="m1" markerWidth="8" markerHeight="8" refX="7" refY="4" orient="auto">
      <path d="M0,0 L8,4 L0,8 Z" fill="#444"/>
    </marker>
  </defs>
</svg>

### 5.2 关键数据结构

项目用**结构体对**表示（产生式下标 + 圆点位置），相比 Python 原版的“字符串项目 + `list.index`”更安全、天然支持 `std::set` 去重：

```cpp
/**
 * @brief LR(0) 项目：prods[prod] 上圆点位于第 dot 个符号之后
 */
struct Item {
  int prod;        ///< 产生式下标（0 起）
  int dot;         ///< 圆点位置（0..rhs.size()）
};
// operator< 使 Item 可放入 std::set 自动去重
bool operator<(const Item& a, const Item& b) {
  return a.prod != b.prod ? a.prod < b.prod : a.dot < b.dot;
}
```

核心数据全部集中在 `LR0` 类。关键成员与作用对应：

```cpp
class LR0 {
 public:
  vector<char> Vn;                        ///< 非终结符（输入顺序）
  vector<char> Vt;                        ///< 终结符（输入顺序）
  char start = '\0';                      ///< 开始符号
  vector<Production> prods;               ///< 产生式表（末尾追加增广产生式 S'->start）
  int augId = -1;                         ///< 增广产生式下标
  vector<set<Item>> status;               ///< 状态编号 -> LR(0) 项目集（即规范族 C）
  vector<map<char, set<Item>>> dgo;       ///< 每个状态预计算一次的 GO 结果缓存
  map<pair<int, char>, int> gotoMap;      ///< GOTO[i][X] = j；-1 表示 error
  map<pair<int, char>, string> act;       ///< ACTION[i][a] = "s2"/"r3"/"acc"/"error"
  // ...
};
```

> 设计说明：`dgo` 缓存使 `createDFA`、`buildGoto`、`buildAction` 三方共享各状态的 $\mathrm{GO}(I,X)$ 结果，避免对同一项目集反复求闭包（每状态只求一次），体现“低耦合、单一职责”的原则。

### 5.3 核心算法实现

**① 闭包算法 CLOSURE** —— 对应 [closure](file:///e:/wudu/Documents/Compilation-Principles-experiment/syntax-analysis/LR0-rewrite.c++#L90-L111)：

```cpp
set<Item> closure(set<Item> items) const {
  bool changed = true;
  while (changed) {                              // 不动点迭代，直到无新项目加入
    changed = false;
    for (const Item& it : items) {
      const string& rhs = prods[it.prod].rhs;
      if (it.dot < static_cast<int>(rhs.size()) && isNonterminal(rhs[it.dot])) {
        for (int q = 0; q < static_cast<int>(prods.size()); ++q) {
          if (prods[q].lhs == rhs[it.dot]) {     // 圆点后是非终结符，展开其所有产生式
            const Item add{q, 0};
            if (items.insert(add).second) changed = true;   // 插入成功表示有新项目
          }
        }
      }
    }
  }
  return items;
}
```

**② 转向函数 GO** —— 对应 [goSet](file:///e:/wudu/Documents/Compilation-Principles-experiment/syntax-analysis/LR0-rewrite.c++#L114-L128)（一次返回全部符号的结果，等价于对每个 X 逐一调用 GO）：

```cpp
map<char, set<Item>> goSet(const set<Item>& items) const {
  map<char, set<Item>> go;
  for (const Item& it : items) {
    const string& rhs = prods[it.prod].rhs;
    if (it.dot >= static_cast<int>(rhs.size())) continue;   // 完整项目无转向
    go[rhs[it.dot]].insert({it.prod, it.dot + 1});          // 提取点后符号，圆点右移
  }
  for (auto& kv : go) kv.second = closure(kv.second);       // 关键：转向后必须闭包
  return go;
}
```

**③ 规范族构造（createDFA）** —— 对应 [createDFA](file:///e:/wudu/Documents/Compilation-Principles-experiment/syntax-analysis/LR0-rewrite.c++#L141-L170)。与原版同构：初始状态取增广项目闭包，队列 BFS 保证每个状态都被扩展一次：

```cpp
void createDFA() {
  prods.push_back({kAugLhs, string(1, start)});  // 增广产生式 S' -> start
  augId = static_cast<int>(prods.size()) - 1;
  set<Item> init{{augId, 0}};
  init = closure(init);                          // I0 = CLOSURE({S'->.E})
  status.push_back(init);

  queue<int> qu;                                 // 待扩展状态队列
  qu.push(0);
  while (!qu.empty()) {
    const int id = qu.front();
    qu.pop();
    const map<char, set<Item>> go = goSet(status[id]);
    for (const auto& kv : go) {
      if (findState(kv.second) == -1) {          // 项目集去重：不存在才新增
        status.push_back(kv.second);
        qu.push(static_cast<int>(status.size()) - 1);
      }
    }
  }
  // 每个状态预计算一次 GO 缓存，供 GOTO/ACTION 复用
  dgo.assign(status.size(), {});
  for (int i = 0; i < static_cast<int>(status.size()); ++i) {
    dgo[i] = goSet(status[i]);
  }
}
```

**④ ACTION 子表与 GOTO 子表** —— 对应 [buildGoto](file:///e:/wudu/Documents/Compilation-Principles-experiment/syntax-analysis/LR0-rewrite.c++#L175-L186) 与 [buildAction](file:///e:/wudu/Documents/Compilation-Principles-experiment/syntax-analysis/LR0-rewrite.c++#L191-L216)：

```cpp
// GOTO 子表：对每个状态、每个非终结符登记 GO 的目标状态
void buildGoto() {
  for (int i = 0; i < static_cast<int>(status.size()); ++i) {
    for (char vn : Vn) {
      const auto it = dgo[i].find(vn);
      gotoMap[{i, vn}] = (it != dgo[i].end()) ? findState(it->second) : -1;
    }
  }
}

// ACTION 子表：完整项目->归约/接受；非完整项目->移进
void buildAction() {
  vector<char> allTerm = Vt;
  allTerm.push_back(kEnd);                       // 列符号集 Vt ∪ {#}
  for (int i = 0; i < static_cast<int>(status.size()); ++i) {
    for (const Item& it : status[i]) {
      const string& rhs = prods[it.prod].rhs;
      if (it.dot == static_cast<int>(rhs.size())) {          // 完整项目
        if (it.prod == augId) {
          act[{i, kEnd}] = "acc";                 // 仅#号处接受
        } else {
          const string r = "r" + to_string(it.prod + 1);     // 产生式按 1 起编号
          for (char s : allTerm) act[{i, s}] = r; // LR(0): 对所有终结符归约
        }
      } else if (isTerminal(rhs[it.dot])) {       // 点后终结符：移进
        const char x = rhs[it.dot];
        const auto it2 = dgo[i].find(x);
        act[{i, x}] = "s" + to_string(findState(it2->second));
      }
    }
  }
}
```

> **归约编号说明**：产生式在内存中从 $0$ 起存（`prods` 下标），而归约动作按教材习惯对用户从 $1$ 起计数（`r1..r6`），故 `it.prod + 1`。

## 六、实验步骤与测试

### 6.1 实验步骤

1. 交互式输入非终结符、终结符、开始符号与产生式（程序校验产生式格式，失败快速给出错误提示并重输）；
2. `createDFA()` 构造项目集规范族：先求增广产生式闭包得到 $I_0$，队列 BFS 遍历所有状态；
3. `buildGoto()` + `buildAction()` 填写 GOTO 子表与 ACTION 子表；
4. `show()` 输出 12 个状态的项目集，`output()` 以表格形式输出完整 LR(0) 分析表。

### 6.2 测试用例设计

| 输入串 | 期望结果 | 程序输出 | 是否通过 |
| ------ | -------- | -------- | -------- |
| `ad`   | 接受：A→d 归约后 E→aA 归约，acc | 接受 | ✅ |
| `acd`  | 接受：A→d 与 A→cA 两次归约 | 接受 | ✅ |
| `accd` | 接受：两级递归 cA | 接受 | ✅ |
| `bd`   | 接受：B→d 归约后 E→bB 归约 | 接受 | ✅ |
| `bcd`  | 接受：B→d 与 B→cB 两次归约 | 接受 | ✅ |
| `a`    | 拒绝：状态 2 处遇 # 无动作 | 拒绝 | ✅ |
| `ab`   | 拒绝：状态 2 处遇 b 无动作 | 拒绝 | ✅ |

三种输入方式均验证可行（交互、管道、读取文件）。

### 6.3 运行结果

> **符号说明**：程序内以单字符 `S` 表示增广产生式左部 $S'$（C++ 字符类型限制，靠产生式下标 `augId` 识别，见 5.2），故运行输出中 `S->.E` 即理论上的 $[S'\to \cdot E]$，`S->E.` 即 $[S'\to E\cdot]$。

```text
学号 姓名
输入非终结符(以空格区分, 回车结束): 输入终结符(以空格区分, 回车结束): 输入开始符号(以回车结束): 输入产生式数目: 输入产生式(以回车区分):
所有状态及对应的项目集:
  状态0: [ E->.aA; E->.bB; S->.E; ]
  状态1: [ S->E.; ]
  状态2: [ E->a.A; A->.cA; A->.d; ]
  状态3: [ E->b.B; B->.cB; B->.d; ]
  状态4: [ E->aA.; ]
  状态5: [ A->.cA; A->c.A; A->.d; ]
  状态6: [ A->d.; ]
  状态7: [ E->bB.; ]
  状态8: [ B->.cB; B->c.B; B->.d; ]
  状态9: [ B->d.; ]
  状态10: [ A->cA.; ]
  状态11: [ B->cB.; ]

LR(0) 分析表
状态 a      b      c      d      #      E      A      B
---------------------------------------------------------------
0      s2     s3     -      -      -      1      -      -
1      -      -      -      -      acc    -      -      -
2      -      -      s5     s6     -      -      4      -
3      -      -      s8     s9     -      -      -      7
4      r1     r1     r1     r1     r1     -      -      -
5      -      -      s5     s6     -      -      10     -
6      r4     r4     r4     r4     r4     -      -      -
7      r2     r2     r2     r2     r2     -      -      -
8      -      -      s8     s9     -      -      -      11
9      r6     r6     r6     r6     r6     -      -      -
10     r3     r3     r3     r3     r3     -      -      -
11     r5     r5     r5     r5     r5     -      -      -
```

> 与 4.6 的规范族表、4.7 的构造规则一一核对，12 个状态的 ACTION/GOTO 完全正确，**无任何移进-归约 / 归约-归约冲突**，证明该文法为 LR(0) 文法。

### 6.4 分析过程核验（以 ad 为例）

用分析表驱动移进-归约，验证整条下山路径：

```text
状态0 读入 a => s2    压状态 2
状态2 读入 d => s6    压状态 6
状态6 => r4  按 A -> d 归约
状态4 => r1  按 E -> aA 归约
状态1 遇 $ => acc，接受!
```

> ⚠️ **最容易算错的点**：归约后不是简单地回到原状态，而是**先弹出右部长度个状态**，再对**新的栈顶状态**查 GOTO。如 `A -> d` 归约弹出 1 个状态后栈顶是状态 2，查 GOTO[2, A] = 4。

## 七、问题与解决

- **问题 1：项目去重与唯一性**
  - **现象**：闭包展开与 GO 计算中，同一项目可能被多次加入，若用 `vector` 会造成重复且规范族状态难以比较去重。
  - **解决**：项目采用 `Item{prod, dot}` 结构体并重载 `operator<`，放入 `std::set` 自动去重；`findState` 用 $\mathrm{set}$ 相等性比较实现状态查重，与规范族"项目集相等即同一状态"的语义一致。
- **问题 2：增广文法的接受判定**
  - **现象**：Python 原版用 `startswith('S')` 判断接受状态，若文法中还有别的以 S 开头的产生式左部会误判。
  - **解决**：采用标准增广文法范式，显式用 `augId` 标识增广产生式，完整项目且 `it.prod == augId` 才填 `acc`（且仅在 `#` 列）。
- **问题 3：ACTION 表"单项目即归约"的启发式不可靠**
  - **现象**：原版 `if len(status[i])==1` 对所有单项目状态一律按归约/接受处理，但单项目**非完整**状态（如 `E->a.A`）会被误判。
  - **解决**：改为逐项目判断"圆点是否在右部末尾"，完整项目才归约，非完整项目按点后符号填移进/转向，对任意 LR(0) 文法都正确。
- **问题 4：终端控制台下的圆点字符**
  - **现象**：原版用 Unicode 字符 `·` 作圆点，在部分 Windows 控制台（GBK 代码页）显示乱码且长度计算混乱。
  - **解决**：改用 ASCII 的 `.` 作为圆点记号，避免编码问题，语义不变。

## 八、实验总结

- 通过本实验完整走通了 **LR(0) 分析表构造** 的六步链：项目生成 → 闭包 → 转向 → 规范族（DFA）→ ACTION 子表 → GOTO 子表，并验证了分析表对 `a(c)*d`、`b(c)*d` 两类句型的接受行为；
- 深刻理解了三个算法之间的关系：**CLOSURE 是 GO 的子过程，GO 是规范族构造的原语，规范族又是 ACTION/GOTO 填表的输入**——三者构成一条从"文法"到"分析表"的流水线；
- 通过对照 Python 原版代码改写，实践了"结构体项目代替字符串项目"、"不动点迭代代替递归展开"等更稳健的实现方式，并修复了原版接受判断与归约启发式两处缺陷；
- 不足与改进：本实验按 LR(0) 规则填表（归约不看前瞻符号）；后续可扩展 FOLLOW 集计算将其升级为 **SLR(1)**，或在 ACTION 冲突时输出冲突类型以便诊断非 LR 文法。

---