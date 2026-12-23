// requested: 0x130004be0
// resolved: FUN_130004be0 @ 130004be0


void FUN_130004be0(longlong *param_1)

{
  if (*param_1 != 0) {
    FUN_130005ec0(param_1,0);
    qfree(*param_1);
    *param_1 = 0;
    param_1[2] = 0;
  }
  return;
}

