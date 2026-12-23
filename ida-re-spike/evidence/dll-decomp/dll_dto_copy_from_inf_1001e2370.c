// requested: dto_copy_from_inf
// resolved: dto_copy_from_inf @ 1001e2370


void dto_copy_from_inf(undefined4 *param_1)

{
  longlong *plVar1;
  char cVar2;
  byte bVar3;
  longlong lStack_28;
  undefined8 uStack_20;
  longlong lStack_18;
  
                    /* 0x1e2370  374  dto_copy_from_inf */
  cVar2 = func_0x00010009ef90();
  if (cVar2 != '\0') {
    plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x668);
    *param_1 = 0x10;
    *(byte *)(param_1 + 1) = *(byte *)(*plVar1 + 0x276) >> 7;
    *(undefined1 *)((longlong)param_1 + 5) = *(undefined1 *)(*plVar1 + 0x318);
    lStack_28 = *plVar1;
    uStack_20 = 0xffffffffffffffff;
    if (lStack_28 != 0) {
      uStack_20 = *(undefined8 *)(lStack_28 + 0x5d0);
    }
    lStack_18 = lStack_28 + 0x260;
    bVar3 = FUN_1001d9be0(&lStack_28,&UNK_1019a63c0);
    *(byte *)((longlong)param_1 + 6) = bVar3 >> 5 & 1;
    *(undefined1 *)((longlong)param_1 + 7) = *(undefined1 *)(*plVar1 + 0x32b);
    *(undefined1 *)(param_1 + 2) = *(undefined1 *)(*plVar1 + 0x32a);
    *(undefined1 *)((longlong)param_1 + 9) = *(undefined1 *)(*plVar1 + 0x335);
    *(undefined2 *)((longlong)param_1 + 10) = *(undefined2 *)(*plVar1 + 0x32c);
    *(undefined2 *)(param_1 + 3) = *(undefined2 *)(*plVar1 + 0x336);
    *(undefined1 *)((longlong)param_1 + 0xe) = *(undefined1 *)(*plVar1 + 0x338);
  }
  return;
}

