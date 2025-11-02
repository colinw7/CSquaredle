#ifndef CQSquaredle_H
#define CQSquaredle_H

#include <QFrame>
#include <vector>
#include <set>
#include <string>

class CQSquaredleCanvas;
class CSpellTrie;

class CQSquaredle : public QFrame {
  Q_OBJECT

 public:
  using Used = std::vector<int>;

 public:
  CQSquaredle();
 ~CQSquaredle();

  bool isTrace() const { return trace_; }
  void setTrace(bool b) { trace_ = b; }

  void load(const std::string &fileName);

  void solve(int max_length=-1);

  uint rows() const { return rows_; }
  uint cols() const { return cols_; }

  char gridChar(uint r, uint c) const;

  void addWidgets();

 private:
  void solveChar(uint r, uint c);

  void solveChar1(const std::string &word, const Used &used, int r, int c);

  bool isPossibleWord(const std::string &word) const;
  bool isGoodWord(const std::string &word) const;
  bool isBadWord(const std::string &word) const;
  bool isSolveWord(const std::string &word) const;

  bool isUsed(int r, int c, const Used &used) const;

 private:
  using Grid = std::vector<char>;

  CQSquaredleCanvas *canvas_ { nullptr };
  uint              rows_   { 0 };
  uint              cols_   { 0 };
  Grid              grid_;

  int                   max_length_ { -1 };
  std::set<std::string> solveWords_;
  std::set<std::string> badWords_;

  CSpellTrie *trie_ { nullptr };

  bool trace_ { false };
};

class CQSquaredleCanvas : public QFrame {
  Q_OBJECT

 public:
  CQSquaredleCanvas(CQSquaredle *squardle);

  void mousePressEvent(QMouseEvent *) override;
  void mouseMoveEvent(QMouseEvent *) override;
  void mouseReleaseEvent(QMouseEvent *) override;

  void paintEvent(QPaintEvent *) override;

 private:
  CQSquaredle*        squardle_   { nullptr };
  double              squareSize_ { 1 };
  QPoint              pressPoint_;
  QPoint              movePoint_;
  std::vector<QPoint> path_;
};

#endif
