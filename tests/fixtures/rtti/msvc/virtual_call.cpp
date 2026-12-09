struct Base {
  virtual ~Base() {}
  virtual int value() const { return 1; }
  virtual int other() const { return 2; }
};
struct Derived : Base {
  int value() const override { return 3; }
};
extern "C" int use() {
  Derived d;
  Base* volatile p = &d;
  return p->value();
}
extern "C" int main() {
  return use();
}
