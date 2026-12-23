// requested: 0x130007d40
// resolved: FUN_130007d40 @ 130007d40


void FUN_130007d40(longlong *param_1)

{
  if (*param_1 != 0) {
    FUN_130008ba0(param_1,0);
    qfree(*param_1);
    *param_1 = 0;
    param_1[2] = 0;
  }
  return;
}

