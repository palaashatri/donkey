// MSVC-ABI RTTI fixture probe for virtual inheritance (G10-T3): a virtual base is shared by two
// paths, so its descriptor is reached through the virtual base table (pdisp/vdisp), not a plain
// offset. No globals with constructors and no CRT: linked with /entry:main /nodefaultlib.
void* operator new(unsigned long long size);
void operator delete(void* p) noexcept;
void operator delete(void* p, unsigned long long) noexcept;

struct Base {
  virtual ~Base() {}
  virtual int value() const { return 1; }
  int base_field = 0;
};
struct Left : virtual Base {
  virtual int left() const { return 2; }
  int left_field = 1;
};
struct Right : virtual Base {
  virtual int right() const { return 3; }
  int right_field = 2;
};
struct Diamond : Left, Right {
  int value() const override { return 4; }
  int diamond_field = 3;
};

extern "C" int main() {
  Diamond d;
  Left l;
  Right r;
  Left* left = &d;
  Right* right = &d;
  Base* base = &d;
  return left->left() + right->right() + base->value() + l.left() + r.right() +
         d.diamond_field - 10;
}

void* operator new(unsigned long long size) {
  (void)size;
  return nullptr;
}
void operator delete(void*) noexcept {}
void operator delete(void*, unsigned long long) noexcept {}
