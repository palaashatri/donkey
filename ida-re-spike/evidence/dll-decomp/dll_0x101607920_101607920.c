// requested: 0x101607920
// resolved: FUN_101607920 @ 101607920


void FUN_101607920(longlong param_1)

{
  int iVar1;
  undefined4 *puVar2;
  
  iVar1 = 0;
  if (0 < *(short *)(param_1 + 0x662)) {
    puVar2 = (undefined4 *)(param_1 + 0x668);
    do {
      FUN_10160c560(param_1,(longlong)iVar1 * 0x20 + 0x668 + param_1,*puVar2);
      puVar2 = puVar2 + 8;
      iVar1 = iVar1 + 1;
    } while (iVar1 < *(short *)(param_1 + 0x662));
  }
  return;
}

