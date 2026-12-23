// requested: destroy_lexer
// resolved: destroy_lexer @ 10035c180


void destroy_lexer(longlong param_1)

{
                    /* 0x35c180  329  destroy_lexer */
  if (param_1 != 0) {
    FUN_100359900(param_1,1);
    FUN_10035c080(param_1);
    FUN_1000640a0(param_1 + 0x2a8);
    FUN_100354e60(param_1 + 0x298);
    if (*(longlong *)(param_1 + 0x140) != 0) {
      *(undefined8 *)(param_1 + 0x148) = 0;
      func_0x0001003afc60();
      *(undefined8 *)(param_1 + 0x140) = 0;
      *(undefined8 *)(param_1 + 0x150) = 0;
    }
    if (*(longlong *)(param_1 + 0x110) != 0) {
      *(undefined8 *)(param_1 + 0x118) = 0;
      func_0x0001003afc60();
      *(undefined8 *)(param_1 + 0x110) = 0;
      *(undefined8 *)(param_1 + 0x120) = 0;
    }
    if (*(longlong *)(param_1 + 0xf8) != 0) {
      FUN_100036860(param_1 + 0xf8,0);
      func_0x0001003afc60(*(undefined8 *)(param_1 + 0xf8));
      *(undefined8 *)(param_1 + 0xf8) = 0;
      *(undefined8 *)(param_1 + 0x108) = 0;
    }
    FUN_1000640a0(param_1 + 0x70);
    FUN_100354db0(param_1 + 0x60);
    FUN_100354ee0(param_1 + 0x38);
    if (*(longlong *)(param_1 + 0x20) != 0) {
      *(undefined8 *)(param_1 + 0x28) = 0;
      func_0x0001003afc60();
      *(undefined8 *)(param_1 + 0x20) = 0;
      *(undefined8 *)(param_1 + 0x30) = 0;
    }
    func_0x0001015ef9d4(param_1,0x2e0);
  }
  return;
}

