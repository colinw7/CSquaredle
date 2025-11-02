#include <CQSquaredle.h>

#include <CSpell.h>
#include <CSpellTrie.h>
#include <CFile.h>

#include <QApplication>
#include <QHBoxLayout>
#include <QPainter>
#include <QMouseEvent>

#include <iostream>

int
main(int argc, char **argv)
{
#ifdef USE_CSPELL
  if (! CSpellInit())
    exit(1);
#endif

  QApplication app(argc, argv);

  auto *squardle = new CQSquaredle;

  std::string puzzle = "puzzle1.txt";

  bool solve = false;
  bool trace = false;
  int  max_length = -1;

  for (int i = 1; i < argc; ++i) {
    if (argv[i][0] == '-') {
      auto arg = std::string(argv[i]);

      if      (arg == "-h" || arg == "-help") {
        std::cerr << "CQSquaredle [-solve] [-max_length <len>]\n";
        return 0;
      }
      else if (arg == "-solve")
        solve = true;
      else if (arg == "-trace")
        trace = true;
      else if (arg == "-max_length") {
        ++i;

        max_length = std::atoi(argv[i]);
      }
    }
    else
      puzzle = argv[i];
  }

  squardle->setTrace(trace);

  squardle->load(puzzle);

  if (solve) {
    squardle->solve(max_length);
    exit(0);
  }

  squardle->addWidgets();

  squardle->resize(1024, 1024);

  squardle->show();

#ifdef USE_CSPELL
  CSpellTerm();
#endif

  return app.exec();
}

//---

CQSquaredle::
CQSquaredle()
{
  trie_ = new CSpellTrie;
  trie_->load();
}

CQSquaredle::
~CQSquaredle()
{
  delete trie_;
}

void
CQSquaredle::
addWidgets()
{
  auto *layout = new QHBoxLayout(this);

  canvas_ = new CQSquaredleCanvas(this);

  layout->addWidget(canvas_);
}

void
CQSquaredle::
load(const std::string &filename)
{
  CFile file(filename);

  if (! file.exists())
    return;

  std::vector<std::string> lines;
  file.toLines(lines);

  rows_ = uint(lines.size());

  cols_ = 0;

  for (uint i = 0; i < rows_; ++i) {
    const auto &line = lines[i];

    cols_ = std::max(cols_, uint(line.size()));
  }

  int size = rows_*cols_;

  grid_.resize(size);

  for (uint i = 0; i < rows_; ++i) {
    const auto &line = lines[i];

    auto len = uint(line.size());

    for (uint j = 0; j < cols_; ++j) {
      if (j < len) {
#ifdef USE_CSPELL
        grid_[i*cols_ + j] = line[j];
#else
        grid_[i*cols_ + j] = std::tolower(line[j]);
#endif
      }
      else
        grid_[i*cols_ + j] = ' ';
    }
  }
}

void
CQSquaredle::
solve(int max_length)
{
  max_length_ = max_length;

  solveWords_.clear();
  badWords_  .clear();

  for (uint r = 0; r < rows_; ++r) {
    for (uint c = 0; c < cols_; ++c) {
      if (isTrace())
        std::cout << "solve at " << r << " " << c << " ... ";

      solveChar(r, c);

      if (isTrace())
        std::cout << "(" << solveWords_.size() << ") words\n";
    }
  }

  for (const auto &word : solveWords_) {
    for (const auto &c : word)
      std::cout << char(std::toupper(c));
    std::cout << "\n";
  }
}

void
CQSquaredle::
solveChar(uint r, uint c)
{
  auto ch = gridChar(r, c);
  if (ch == ' ') return;

  int size = rows_*cols_;

  Used used;

  used.resize(size);

  for (int i = 0; i < size; ++i)
    used[i] = 0;

  std::string word;
  word += ch;

  used[r*cols_ + c] = 1;

  solveChar1(word, used, r, c);
}

void
CQSquaredle::
solveChar1(const std::string &word, const Used &used, int r, int c)
{
  for (int r1 = r - 1; r1 <= r + 1; ++r1) {
    for (int c1 = c - 1; c1 <= c + 1; ++c1) {
      auto ch = gridChar(r1, c1);
      if (ch == ' ') continue;

      if (isUsed(r1, c1, used)) continue;

      auto used1 = used;
      auto word1 = word + ch;

      used1[r1*cols_ + c1] = 1;

      if (! isPossibleWord(word1))
        continue;

      auto len1 = word1.size();

      if (len1 >= 4) {
        if (max_length_ > 4 && len1 > size_t(max_length_))
          continue;

        if (! isBadWord(word1) && ! isSolveWord(word1)) {
          if (isGoodWord(word1)) {
            //std::cout << word1 << "\n";

            solveWords_.insert(word1);
          }
          else
            badWords_.insert(word1);
        }
      }

      solveChar1(word1, used1, r1, c1);
    }
  }
}

bool
CQSquaredle::
isPossibleWord(const std::string &word) const
{
#ifdef USE_CSPELL
  return true;
#else
  return trie_->checkStartWord(word);
#endif
}

bool
CQSquaredle::
isGoodWord(const std::string &word) const
{
#ifdef USE_CSPELL
  return (CSpellCheckWord(word) == 1);
#else
  return trie_->checkWord(word);
#endif
}

bool
CQSquaredle::
isBadWord(const std::string &word) const
{
  auto p = badWords_.find(word);
  return (p != badWords_.end());
}

bool
CQSquaredle::
isSolveWord(const std::string &word) const
{
  auto p = solveWords_.find(word);
  return (p != solveWords_.end());
}

char
CQSquaredle::
gridChar(uint r, uint c) const
{
  if (r < rows_ && c < cols_)
    return grid_[r*cols_ + c];

  return ' ';
}

bool
CQSquaredle::
isUsed(int r, int c, const Used &used) const
{
  if (r < 0 || c < 0 || r >= int(rows_) || c >= int(cols_))
    return true;

  return used[r*cols_ + c];
}

//---

CQSquaredleCanvas::
CQSquaredleCanvas(CQSquaredle *squardle) :
 squardle_(squardle)
{
}

void
CQSquaredleCanvas::
mousePressEvent(QMouseEvent *e)
{
  auto p = e->pos();

  int c = p.x()/squareSize_;
  int r = p.y()/squareSize_;

  pressPoint_ = QPoint(c, r);

  path_.clear();

  path_.push_back(pressPoint_);
}

void
CQSquaredleCanvas::
mouseMoveEvent(QMouseEvent *e)
{
  auto p = e->pos();

  int c = p.x()/squareSize_;
  int r = p.y()/squareSize_;

  movePoint_ = QPoint(c, r);

  if (movePoint_ != pressPoint_) {
    path_.push_back(movePoint_);

    pressPoint_ = movePoint_;

    update();
  }
}

void
CQSquaredleCanvas::
mouseReleaseEvent(QMouseEvent *)
{
}

void
CQSquaredleCanvas::
paintEvent(QPaintEvent *)
{
  QPainter p(this);

  p.fillRect(rect(), Qt::white);

  auto rows = squardle_->rows();
  auto cols = squardle_->cols();

  int w = width ()/std::max(cols, 1U);
  int h = height()/std::max(rows, 1U);

  squareSize_ = std::min(w, h);

  auto f = squardle_->font();
  f.setPixelSize(squareSize_);

  p.setPen(Qt::black);
  p.setFont(f);

  QFontMetrics fm(f);

  auto fh = fm.height();
  auto fa = fm.ascent();

  for (uint r = 0; r < rows; ++r) {
    for (uint c = 0; c < cols; ++c) {
      auto rect = QRect(c*squareSize_, r*squareSize_, squareSize_, squareSize_);

      p.drawRect(rect);

      auto gc = squardle_->gridChar(r, c);

      auto s = QString(std::toupper(gc));

      auto fw = fm.horizontalAdvance(s);

      p.drawText(rect.left() + (rect.width() - fw)/2,
                 rect.top() + (rect.height() - fh)/2 + fa, s);
    }
  }

  int np = path_.size();

  for (int i1 = 0, i2 = 1; i2 < np; i1 = i2++) {
    int x1 = path_[i1].x()*squareSize_ + squareSize_/2.0;
    int y1 = path_[i1].y()*squareSize_ + squareSize_/2.0;
    int x2 = path_[i2].x()*squareSize_ + squareSize_/2.0;
    int y2 = path_[i2].y()*squareSize_ + squareSize_/2.0;

    p.drawLine(x1, y1, x2, y2);
  }
}
