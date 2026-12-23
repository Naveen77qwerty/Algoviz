#pragma once
#include <string>
#include <vector>

namespace algoviz {

// The text being edited and where the cursor is. Only plain ASCII is typed, so a column is a byte.
class Editor {
 public:
  void Set(const std::string& text);  // the cursor goes to the end
  std::string Text() const;
  const std::vector<std::string>& Lines() const { return lines_; }
  int Row() const { return row_; }
  int Column() const { return column_; }

  bool Type(char c);  // false for what cannot be typed (not printable ASCII)
  void Enter();       // splits the line at the cursor
  void Backspace();   // at the start of a line, joins it to the one above
  void Delete();      // at the end of a line, joins the one below to it
  void Left();
  void Right();
  void Up();
  void Down();
  void Home();
  void End();

 private:
  std::vector<std::string> lines_{""};
  int row_ = 0, column_ = 0;
};

}  // namespace algoviz
