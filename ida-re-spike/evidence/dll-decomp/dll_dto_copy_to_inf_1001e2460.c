// requested: dto_copy_to_inf
// resolved: dto_copy_to_inf @ 1001e2460


/* WARNING: Removing unreachable block (ram,0x0001001debf6) */
/* WARNING: Removing unreachable block (ram,0x0001001debff) */
/* WARNING: Removing unreachable block (ram,0x0001001dec00) */

ulonglong dto_copy_to_inf(longlong param_1)

{
  byte bVar1;
  longlong *plVar2;
  uint uVar3;
  ulonglong uVar4;
  uint uVar5;
  undefined8 uVar6;
  longlong lStack_28;
  undefined8 uStack_20;
  longlong lStack_18;
  
                    /* 0x1e2460  375  dto_copy_to_inf */
  uVar4 = func_0x00010009ef90();
  if ((char)uVar4 == '\0') {
    return uVar4;
  }
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  FUN_1001deb30(*plVar2,2,0x80,*(undefined1 *)(param_1 + 4));
  lStack_28 = *plVar2;
  uVar6 = 0xffffffffffffffff;
  uStack_20 = 0xffffffffffffffff;
  if (lStack_28 != 0) {
    uStack_20 = *(undefined8 *)(lStack_28 + 0x5d0);
  }
  lStack_18 = lStack_28 + 0x260;
  FUN_1001e1c60(&lStack_28,&UNK_1019a6040,*(undefined1 *)(param_1 + 5),0x1e,1);
  FUN_1001deb30(*plVar2,0x2c,0x20,*(undefined1 *)(param_1 + 6));
  lStack_28 = *plVar2;
  uStack_20 = 0xffffffffffffffff;
  if (lStack_28 != 0) {
    uStack_20 = *(undefined8 *)(lStack_28 + 0x5d0);
  }
  lStack_18 = lStack_28 + 0x260;
  FUN_1001e1c60(&lStack_28,&UNK_1019a6300,*(undefined1 *)(param_1 + 7),0x29,1);
  lStack_28 = *plVar2;
  uStack_20 = 0xffffffffffffffff;
  if (lStack_28 != 0) {
    uStack_20 = *(undefined8 *)(lStack_28 + 0x5d0);
  }
  lStack_18 = lStack_28 + 0x260;
  FUN_1001e1c60(&lStack_28,&UNK_1019a62c0,*(undefined1 *)(param_1 + 8),0x28,1);
  lStack_28 = *plVar2;
  uStack_20 = 0xffffffffffffffff;
  if (lStack_28 != 0) {
    uStack_20 = *(undefined8 *)(lStack_28 + 0x5d0);
  }
  lStack_18 = lStack_28 + 0x260;
  FUN_1001e1c60(&lStack_28,&UNK_1019a6440,*(undefined1 *)(param_1 + 9),0x2e,1);
  lStack_28 = *plVar2;
  uStack_20 = 0xffffffffffffffff;
  if (lStack_28 != 0) {
    uStack_20 = *(undefined8 *)(lStack_28 + 0x5d0);
  }
  lStack_18 = lStack_28 + 0x260;
  FUN_1001e1c60(&lStack_28,&UNK_1019a6340,*(undefined2 *)(param_1 + 10),0x2a,1);
  lStack_28 = *plVar2;
  if (lStack_28 != 0) {
    uVar6 = *(undefined8 *)(lStack_28 + 0x5d0);
  }
  lStack_18 = lStack_28 + 0x260;
  uStack_20 = uVar6;
  FUN_1001e1c60(&lStack_28,&UNK_1019a6480,(longlong)*(short *)(param_1 + 0xc),0x2f,1);
  bVar1 = *(byte *)(param_1 + 0xe);
  lStack_28 = *plVar2;
  uStack_20 = 0xffffffffffffffff;
  if (lStack_28 != 0) {
    uStack_20 = *(undefined8 *)(lStack_28 + 0x5d0);
  }
  lStack_18 = lStack_28 + 0x260;
  uVar3 = FUN_1001d9730(&lStack_28,&UNK_1019a64c0,0);
  if ((bVar1 >> 3 & 1) == 0) {
    uVar5 = uVar3 & 0xfffffff7;
  }
  else {
    uVar5 = uVar3 | 8;
  }
  FUN_1001e1c60(&lStack_28,&UNK_1019a64c0,uVar5,0x30,0);
  return (ulonglong)((uVar3 & 8) == 8);
}

