// requested: lread
// resolved: lread @ 10025e5f0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void lread(undefined8 param_1,longlong param_2,longlong param_3)

{
  longlong *plVar1;
  code *pcVar2;
  char cVar3;
  int iVar4;
  undefined4 *puVar5;
  longlong lVar6;
  int *piVar7;
  undefined8 uVar8;
  longlong lVar9;
  
                    /* 0x25e5f0  1102  lread */
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x680);
  if (((*(char *)((longlong)plVar1 + 9) == '\0') &&
      (*(char *)(*(longlong *)(*plVar1 + 0x680) + 10) != '\0')) &&
     (cVar3 = (*_callui)(0x1b), cVar3 != '\0')) {
    FUN_1000a3330(&UNK_1019b2bc0);
    pcVar2 = (code *)swi(3);
    (*pcVar2)();
    return;
  }
  puVar5 = (undefined4 *)_errno();
  *puVar5 = 0;
  lVar6 = func_0x0001003bf590(param_1,param_2,param_3);
  if ((lVar6 == param_3) && (piVar7 = (int *)_errno(), *piVar7 == 0)) {
    return;
  }
  if (*(char *)((longlong)plVar1 + 0xb) == '\0') {
    uVar8 = qlseek(param_1,0,1);
    iVar4 = FUN_100049950(1,&UNK_1019b28a0,uVar8);
    if (iVar4 < 1) {
      FUN_1000a3330(&UNK_1019b28f0);
      pcVar2 = (code *)swi(3);
      (*pcVar2)();
      return;
    }
  }
  *(undefined1 *)((longlong)plVar1 + 0xb) = 1;
  lVar9 = 0;
  if (-1 < lVar6) {
    lVar9 = lVar6;
  }
  func_0x0001015f0dcc(lVar9 + param_2,0,param_3 - lVar9);
  return;
}

