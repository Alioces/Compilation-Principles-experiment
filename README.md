# 编译原理实验

本仓库用于存放**编译原理**课程的系列实验。每个实验独立成章，涵盖从词法分析到目标代码生成的完整编译流程，并配套**实验报告**（Markdown + SVG 图表）作为课程文档交付物。

## 目录结构

```
compilation-principles-experiment/
├── README.md                  # 仓库自述文件（本文件）
├── template/
│   └── 实验报告模板.md         # 实验报告 Markdown 模板（含代码与 SVG 图表）
├── lexical-analysis/          # 实验一：词法分析
│   ├── src/                   # 源码（建议按语言组织：lexer.py / lexer.ts 等）
│   └── report.md              # 实验报告
├── syntax-analysis/           # 实验二：语法分析
│   └── ...
├── semantic-analysis/         # 实验三：语义分析
│   └── ...
├── ir-generation/             # 实验四：中间代码生成
│   └── ...
├── optimization/              # 实验五：代码优化
│   └── ...
└── code-generation/           # 实验六：目标代码生成
    └── ...
```

## 实验清单

| 实验 | 主题 | 核心知识点 | 状态 |
| ---- | ---- | ---------- | ---- |
| 实验一 | 词法分析 | 正规式、NFA/DFA、最小化 DFA | ⬜ 未开始 |
| 实验二 | 语法分析 | LL(1)、递归下降、LR(0)/SLR(1) | ⬜ 未开始 |
| 实验三 | 语义分析 | 符号表、类型检查、属性文法 | ⬜ 未开始 |
| 实验四 | 中间代码生成 | 三地址码、LR 语法制导翻译 | ⬜ 未开始 |
| 实验五 | 代码优化 | 常量折叠、死代码删除、循环优化 | ⬜ 未开始 |
| 实验六 | 目标代码生成 | 栈式计算机/寄存器分配、指令选择 | ⬜ 未开始 |

## 快速开始

```bash
# 克隆仓库
git clone <your-repository-url>
cd compilation-principles-experiment

# 以实验一为例
cd lexical-analysis
# 按各实验 README 指引运行测试与示例
```

## 实验报告格式约定

- 实验报告统一使用本仓库 `template/` 中的 **Markdown 模板**。
- 架构涉及流程图、结构图时，优先使用 **SVG 内联图表**（可缩放、可打印、支持着色），其次使用 mermaid 语法。
- 代码使用带语言标注的代码块，需要与实验产物（源码文件名、运行结果）一一对应。

## 文档与规范

- 每个实验目录必须包含 `report.md` 作为该实验的交付报告。
- 提交前请自检：代码可编译运行、报告附图清晰、术语准确。

## 许可证

MIT License，详见 `LICENSE`。