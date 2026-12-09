// A C++ class hierarchy for the PDB reader (G06). Written for this repository: a class with
// data members, virtual and non-virtual member functions, a struct deriving from it, a second
// polymorphic struct, and a struct deriving from both (multiple inheritance). It makes the type
// stream hold LF_CLASS and LF_STRUCTURE records whose field lists have LF_BCLASS, LF_VFUNCTAB
// and method entries. A second group covers a polymorphic class with a non-polymorphic base, an
// abstract class, and a class with virtual bases (whose layout is not fixed).

class Shape {
 public:
  int sides;
  virtual int area() const;
  virtual int perimeter() const;
  int doubled() const;
};

int Shape::area() const {
  return sides;
}
int Shape::perimeter() const {
  return sides * 2;
}
int Shape::doubled() const {
  return area() * 2;
}

struct Square : Shape {
  int edge;
  int area() const override;
  int perimeter() const override;
  int diagonal_squared() const;
};

int Square::area() const {
  return edge * edge;
}
int Square::perimeter() const {
  return edge * 4;
}
int Square::diagonal_squared() const {
  return 2 * edge * edge;
}

struct Colored {
  int rgb;
  virtual int brightness() const;
};

int Colored::brightness() const {
  return rgb & 0xff;
}

struct ColoredSquare : Square, Colored {
  int alpha;
  int area() const override;
  int brightness() const override;
};

int ColoredSquare::area() const {
  return edge * edge + alpha;
}
int ColoredSquare::brightness() const {
  return rgb + alpha;
}

int cxx_entry(ColoredSquare* square) {
  return square->area() + square->perimeter() + square->diagonal_squared() + square->brightness() +
         square->doubled();
}

// A polymorphic class whose first base is not polymorphic: where does its vfptr go?
struct Plain {
  int plain;
};

struct PolyAfterPlain : Plain {
  int extra;
  virtual int value() const;
};

int PolyAfterPlain::value() const {
  return plain + extra;
}

// An abstract class: a pure introducing virtual method.
struct Abstract {
  virtual int pure() = 0;
  virtual ~Abstract() = default;
};

int abstract_value(Abstract* object) {
  return object->pure();
}

// Virtual bases: their offsets are not fixed, so their layouts cannot be a plain field list.
struct Left {
  int left;
};

struct Right {
  int right;
};

struct Diamond : virtual Left, virtual Right {
  int bottom;
};

int diamond_value(Diamond* diamond) {
  return diamond->left + diamond->right + diamond->bottom;
}

// A variadic member function: its argument list ends with T_NOTYPE.
struct Variadic {
  int count;
  int sum(const char* text, ...) const;
};

int Variadic::sum(const char* text, ...) const {
  (void)text;
  return count;
}

int main() {
  ColoredSquare square;
  square.sides = 4;
  square.edge = 3;
  square.rgb = 0x102030;
  square.alpha = 5;
  PolyAfterPlain poly;
  poly.plain = 1;
  poly.extra = 2;
  Diamond diamond;
  diamond.left = 6;
  diamond.right = 7;
  diamond.bottom = 8;
  Variadic variadic;
  variadic.count = 1;
  return cxx_entry(&square) + poly.value() + diamond_value(&diamond) +
         variadic.sum("x", 2, 3);
}
