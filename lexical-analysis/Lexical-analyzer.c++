#include <iostream>
#include <unordered_set>
#include <vector>
#include <fstream>
#include <sstream>

using namespace std;

// ================= 分类代号常量（具名，避免魔法数字） =================
static constexpr int CAT_KEYWORD   = 1;  ///< 关键字分类代号
static constexpr int CAT_IDENT     = 2;  ///< 标识符分类代号
static constexpr int CAT_INTEGER   = 3;  ///< 整形数分类代号
static constexpr int CAT_OPERATOR  = 4;  ///< 运算符分类代号
static constexpr int CAT_DELIMITER = 5;  ///< 分隔符分类代号

// ================= 词素集合（符合要求的分类准则） =================
static const unordered_set<string> kKeywords = {
    "if",   "else", "void", "return", "do",   "while", "for",
    "int",  "char", "double", "float", "case", "cin",   "cout"};

static const unordered_set<char> kOperators = {
    '+', '-', '*', '/', '>', '<', '=', '!'};

static const unordered_set<char> kDelimiters = {
    ';', ',', '{', '}', '[', ']', '(', ')'};

/**
 * @brief 词法单元：由分类代号与词文本组成
 */
struct Token {
  int category;       // 分类代号（见 CAT_*）
  string text;   // 词文本
};

/**
 * @brief 判断字符是否为单词字符（字母、数字、下划线）
 * @param ch 待判断字符
 * @return true 表示属于单词字符
 */
bool isWordChar(char ch);

/**
 * @brief 判断单词是否命中关键字表
 * @param word 单词文本
 * @return true 表示是关键字
 */
bool isKeyword(const string& word);

/**
 * @brief 对源程序执行词法分析，输出 Token 序列
 * @param source 源程序文本
 * @return 词法单元向量
 */
vector<Token> tokenize(const string& source);

/**
 * @brief 从文件读取全部内容
 * @param path 文件路径
 * @return 文件文本；读取失败时返回空串
 */
string readFile(const string& path);

int main(int argc, char *argv[]){
    string input = 
    "void main()\n"
    "{\n"
    "int a,b;\n"
    "a = 10;\n"
    "b = a + 20;\n"
    "}\n";   

    // 输入来源：优先读取命令行指定的文件，否则用内置示例
    const string source = (argc > 1) ? readFile(argv[1]) : input;

    const vector<Token> tokens = tokenize(source);

    for (const Token& tok : tokens) {
        cout << "(" << tok.category << ", '" << tok.text << "')" << endl;
    }

    return 0; 
}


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

/**
 * @brief 从文件读取全部内容
 * @param path 文件路径
 * @return 文件文本；读取失败时返回空串
 */
string readFile(const string& path) {
  ifstream file(path);
  ostringstream buffer;
  buffer << file.rdbuf();
  return buffer.str();
}

/**
 * @brief 对源程序执行词法分析，输出 Token 序列
 * @param source 源程序文本
 * @return 词法单元向量
 */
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