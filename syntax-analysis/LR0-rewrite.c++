/**
 * @file LR0-rewrite.c++
 *   - setVn / setVt / setS / setf  ->  main() 输入部分
 *   - Project（项目生成）          ->  Item 结构表示（生成可见于推导，无需物化列表）
 *   - closure                      ->  closure()（不动点迭代版等价实现）
 *   - GO                           ->  goSet()（ORIGINAL）
 *   - createDFA                    ->  createDFA()（队列 BFS，同原版）
 *   - GOTO / ACTION / output / show ->  buildGoto() / buildAction() / output() / show()
 */
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <map>
#include <queue>
#include <set>
#include <sstream>
#include <string>
#include <vector>
using namespace std;

/// 项目中的圆点记号（原 Python 用 '·'，此处用 '.' 避免控制台编码问题）
const char kDot = '.';
/// 输入结束符（与原版 '#' 一致）
const char kEnd = '#';
/// 增广产生式左部 S'（C++ 中可用单个字符 'S'，靠产生式下标识别）
const char kAugLhs = 'S';

/**
 * @brief 产生式结构：LHS -> RHS
 */
struct Production {
  char lhs;        ///< 左部（本实验文法左部均为单个非终结符）
  string rhs;      ///< 右部符号串
};

/**
 * @brief LR(0) 项目：prods[prod] 上圆点位于第 dot 个符号之后
 *        相比原版字符串项目，结构体项目天然支持 set 去重，无需模板拷贝
 */
struct Item {
  int prod;        ///< 产生式下标（0 起）
  int dot;         ///< 圆点位置（0..rhs.size()）
};
bool operator<(const Item& a, const Item& b) {
  return a.prod != b.prod ? a.prod < b.prod : a.dot < b.dot;
}
bool operator==(const Item& a, const Item& b) {
  return a.prod == b.prod && a.dot == b.dot;
}

/**
 * @brief LR(0) 分析表构造器（对应 Python class LR）
 */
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

  /**
   * @brief 判断符号是否为终结符
   * @param c 待判断符号
   * @return 终结符返回 true
   */
  bool isTerminal(char c) const {
    return find(Vt.begin(), Vt.end(), c) != Vt.end();
  }

  /**
   * @brief 判断符号是否为非终结符
   * @param c 待判断符号
   * @return 非终结符返回 true
   */
  bool isNonterminal(char c) const {
    return find(Vn.begin(), Vn.end(), c) != Vn.end();
  }

  /**
   * @brief CLOSURE(I)：把点后非终结符的所有产生式初始项目反复加入
   *        相对 Python 递归实现，这里用最小不动点迭代，效果完全等价且天然去重
   * @param items 初始项目集
   * @return I 的闭包
   */
  set<Item> closure(set<Item> items) const {
    bool changed = true;
    while (changed) {
      changed = false;
      for (const Item& it : items) {
        const string& rhs = prods[it.prod].rhs;
        if (it.dot < static_cast<int>(rhs.size()) && isNonterminal(rhs[it.dot])) {
          for (int q = 0; q < static_cast<int>(prods.size()); ++q) {
            if (prods[q].lhs == rhs[it.dot]) {
              const Item add{q, 0};
              if (items.insert(add).second) changed = true;
            }
          }
        }
      }
    }
    return items;
  }

  /**
   * @brief GO(I, X)：圆点右移一位后再闭包，返回 {X : 目标项目集}（与原版一致）
   * @param items 项目集 I
   * @return 字典形式 {符号: GO(I, 符号) 的项目集}
   */
  map<char, set<Item>> goSet(const set<Item>& items) const {
    map<char, set<Item>> go;
    for (const Item& it : items) {
      const string& rhs = prods[it.prod].rhs;
      if (it.dot >= static_cast<int>(rhs.size())) continue;   // 完整项目无转向
      go[rhs[it.dot]].insert({it.prod, it.dot + 1});
    }
    for (auto& kv : go) kv.second = closure(kv.second);
    return go;
  }

  /**
   * @brief 在现有状态中查找与 items 相等的项目集
   * @param items 待查找项目集
   * @return 状态编号；不存在返回 -1
   */
  int findState(const set<Item>& items) const {
    for (int k = 0; k < static_cast<int>(status.size()); ++k) {
      if (status[k] == items) return k;
    }
    return -1;
  }

  /**
   * @brief 建立识别活前缀的 DFA（项目集规范族 C），与原版 createDFA 同构：
   *        初始状态含增广项目闭包，队列 BFS 逐状态求 GO，新项目集编号入队
   */
  void createDFA() {
    // 1) 增广产生式 S' -> start 追加到产生式表末尾（解决原版硬编码 'S->·start' 的隐患）
    prods.push_back({kAugLhs, string(1, start)});
    augId = static_cast<int>(prods.size()) - 1;

    // 2) 初始状态 I0 = CLOSURE({S' -> ·E})
    set<Item> init{{augId, 0}};
    init = closure(init);
    status.push_back(init);

    queue<int> qu;                          // 待扩展状态队列
    qu.push(0);
    while (!qu.empty()) {
      const int id = qu.front();
      qu.pop();
      const map<char, set<Item>> go = goSet(status[id]);
      for (const auto& kv : go) {
        if (findState(kv.second) == -1) {   // 新状态 -> 加入规范族并入队
          status.push_back(kv.second);
          qu.push(static_cast<int>(status.size()) - 1);
        }
      }
    }

    // 3) 一次计算所有状态的 GO 缓存，供 GOTO / ACTION 子表复用
    dgo.assign(status.size(), {});
    for (int i = 0; i < static_cast<int>(status.size()); ++i) {
      dgo[i] = goSet(status[i]);
    }
  }

  /**
   * @brief 构造 GOTO 子表：GOTO[i][X] = j（X 为非终结符）
   */
  void buildGoto() {
    for (int i = 0; i < static_cast<int>(status.size()); ++i) {
      for (char vn : Vn) {
        const auto it = dgo[i].find(vn);
        gotoMap[{i, vn}] = (it != dgo[i].end()) ? findState(it->second) : -1;
      }
    }
  }

  /**
   * @brief 构造 ACTION 子表：
   *          完整项目      -> 归约 rP；增广项目 S'->E· 记 acc（仅 #）
   *          非完整项目    -> 对点后终结符移进 sJ
   *        相比原版“单个项目->归约”的启发式，这里按项目完整与否判断，
   *        对任意 LR(0) 文法都正确，且不影响本例结果
   */
  void buildAction() {
    vector<char> allTerm = Vt;
    allTerm.push_back(kEnd);                 // 列符号集 Vt ∪ {#}
    for (int i = 0; i < static_cast<int>(status.size()); ++i) {
      for (const Item& it : status[i]) {
        const string& rhs = prods[it.prod].rhs;
        if (it.dot == static_cast<int>(rhs.size())) {         // 完整项目
          if (it.prod == augId) {
            act[{i, kEnd}] = "acc";                          // 增广项目：仅 # 处接受
          } else {
            const string r = "r" + to_string(it.prod + 1);   // 产生式按 1 起编号
            for (char s : allTerm) act[{i, s}] = r;
          }
        } else if (isTerminal(rhs[it.dot])) {                // 点后终结符：移进
          const char x = rhs[it.dot];
          const auto it2 = dgo[i].find(x);
          act[{i, x}] = "s" + to_string(findState(it2->second));
        }
      }
    }
  }

  /**
   * @brief 将项目渲染为字符串，如 "A->c.A"
   * @param it LR(0) 项目
   * @return 字符串形式
   */
  string showItem(const Item& it) const {
    string s = string(1, prods[it.prod].lhs) + "->";
    const string& rhs = prods[it.prod].rhs;
    for (int k = 0; k < static_cast<int>(rhs.size()); ++k) {
      if (k == it.dot) s += kDot;
      s += rhs[k];
    }
    if (it.dot == static_cast<int>(rhs.size())) s += kDot;
    return s;
  }

  /**
   * @brief 显示所有状态及其项目集（对应原版 show()）
   */
  void show() const {
    cout << "\n所有状态及对应的项目集:\n";
    for (int i = 0; i < static_cast<int>(status.size()); ++i) {
      cout << "  状态" << i << ": [ ";
      for (const Item& it : status[i]) cout << showItem(it) << "; ";
      cout << "]\n";
    }
  }

  /**
   * @brief 查询 ACTION 单元，未知/error 时输出 "-"
   * @param i 状态编号
   * @param s 终结符
   * @return 动作字符串
   */
  string getAct(int i, char s) const {
    const auto it = act.find({i, s});
    if (it == act.end() || it->second == "error") return "-";
    return it->second;
  }

  /**
   * @brief 查询 GOTO 单元，未定义时输出 "-"
   * @param i 状态编号
   * @param v 非终结符
   * @return 目标状态号字符串
   */
  string getGoto(int i, char v) const {
    const auto it = gotoMap.find({i, v});
    return (it == gotoMap.end() || it->second < 0) ? "-" : to_string(it->second);
  }

  /**
   * @brief 以表格形式输出 LR(0) 分析表（对应原版 output()）
   */
  void output() const {
    const int w = 7;
    cout << "\nLR(0) 分析表\n";
    cout << left << setw(w) << "状态";
    for (char vt : Vt) cout << setw(w) << vt;
    cout << setw(w) << kEnd;
    for (char vn : Vn) cout << setw(w) << vn;
    cout << '\n' << string(static_cast<size_t>(w) * (Vt.size() + Vn.size() + 2), '-') << '\n';
    for (int i = 0; i < static_cast<int>(status.size()); ++i) {
      cout << left << setw(w) << i;
      for (char vt : Vt) cout << setw(w) << getAct(i, vt);
      cout << setw(w) << getAct(i, kEnd);
      for (char vn : Vn) cout << setw(w) << getGoto(i, vn);
      cout << '\n';
    }
  }
};

/**
 * @brief 拆分一行输入为符号列表
 * @param line 空格分隔的一行
 * @return 符号向量
 */
vector<char> parseSymbols(const string& line) {
  stringstream ss(line);
  vector<char> v;
  char c;
  while (ss >> c) v.push_back(c);
  return v;
}

/**
 * @brief 读取一行输入
 * @return 该行字符串
 */
string readLine() {
  string s;
  getline(cin, s);
  return s;
}

/**
 * @brief 程序入口：交互式输入文法，构造并输出 LR(0) 分析表
 */
int main() {
  cout << "学号 姓名\n";
  LR0 lr;

  cout << "输入非终结符(以空格区分, 回车结束): " << flush;
  lr.Vn = parseSymbols(readLine());
  cout << "输入终结符(以空格区分, 回车结束): " << flush;
  lr.Vt = parseSymbols(readLine());
  cout << "输入开始符号(以回车结束): " << flush;
  const string s = readLine();
  lr.start = s.empty() ? '\0' : s[0];

  cout << "输入产生式数目: " << flush;
  int n = 0;
  stringstream(readLine()) >> n;
  cout << "输入产生式(以回车区分):\n";
  for (int i = 0; i < n; ++i) {
    const string f = readLine();
    const size_t arrow = f.find("->");
    if (arrow == string::npos || arrow == 0) {   // 失败快速：格式校验
      cerr << "[输入错误] 产生式应为 左部->右部 形式: " << f << "  请重输\n";
      --i;
      continue;
    }
    lr.prods.push_back({f[0], f.substr(arrow + 2)});
  }

  lr.createDFA();   // 原版：a.createDFA()
  lr.buildGoto();   // 原版：a.GOTO()
  lr.buildAction(); // 原版：a.ACTION()，顺序无关但先建 GOTO 表更直观
  lr.show();        // 原版：a.show()
  lr.output();      // 原版：a.output()
  return 0;
}