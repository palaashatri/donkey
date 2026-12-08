// 32-bit MSVC RTTI fixture probe (G10-T3): the same shape as hierarchy.cpp, built for x86 so the
// complete object locators, type descriptors and vtables have 4-byte pointers. No CRT and no
// heap: linked with /entry:main /nodefaultlib.
struct Shape {
  virtual ~Shape() {}
  virtual int area() const { return 0; }
  virtual const char* label() const { return "shape"; }
  int id = 0;
};
struct Named {
  virtual const char* name() const { return "named"; }
  virtual int rank() const { return 0; }
};
struct Square : Shape {
  int side = 1;
  int area() const override { return side * side; }
  const char* label() const override { return "square"; }
};
struct Cube : Square {
  int area() const override { return 1; }
};
struct Tagged : Shape, Named {
  int area() const override { return 2; }
  const char* name() const override { return "tagged"; }
};

extern "C" int main() {
  Square s;
  Tagged t;
  Cube c;
  Shape* a = &s;
  Shape* b = &t;
  Shape* c_as_shape = &c;
  return a->area() + b->area() + c_as_shape->area() - 5;
}
