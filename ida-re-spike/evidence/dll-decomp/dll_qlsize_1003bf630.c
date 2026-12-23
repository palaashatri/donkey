// requested: qlsize
// resolved: qlsize @ 1003bf630


undefined8 qlsize(int *param_1)

{
  longlong lVar1;
  code *pcVar2;
  undefined8 uVar3;
  undefined8 uVar4;
  
                    /* 0x3bf630  1391  qlsize */
  if (param_1 == (int *)0x0) {
    return 0xffffffffffffffff;
  }
  if (1 < *param_1) {
    return *(undefined8 *)(param_1 + 4);
  }
  lVar1 = *(longlong *)(param_1 + 2);
  if (lVar1 != 0) {
    uVar3 = qftell();
    qfseek(lVar1,0,2);
    uVar4 = qftell(lVar1);
    qfseek(lVar1,uVar3,0);
    return uVar4;
  }
  if (under_debugger == '\0') {
    interr(0x228);
    pcVar2 = (code *)swi(3);
    uVar3 = (*pcVar2)();
    return uVar3;
  }
  pcVar2 = (code *)swi(3);
  uVar3 = (*pcVar2)();
  return uVar3;
}

