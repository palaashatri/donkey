#include <cstdio>
struct Shape {
  virtual ~Shape() {}
  virtual double area() const = 0;
  virtual const char* name() const = 0;
};
struct Rect : Shape {
  double w, h;
  Rect(double a, double b) : w(a), h(b) {}
  double area() const override { return w * h; }
  const char* name() const override { return "rect"; }
};
struct Circle : Shape {
  double r;
  Circle(double a) : r(a) {}
  double area() const override { return 3.14159 * r * r; }
  const char* name() const override { return "circle"; }
};
int main() {
  Shape* s[2] = {new Rect(2, 3), new Circle(1.5)};
  for (Shape* p : s) std::printf("%s %.2f\n", p->name(), p->area());
  for (Shape* p : s) delete p;
  return 0;
}
