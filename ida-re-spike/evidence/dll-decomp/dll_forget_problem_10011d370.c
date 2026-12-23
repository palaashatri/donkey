// requested: forget_problem
// resolved: forget_problem @ 10011d370


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

ulonglong forget_problem(byte param_1,ulonglong param_2)

{
  char cVar1;
  longlong *plVar2;
  longlong lVar3;
  longlong *plVar4;
  byte bVar5;
  longlong *plVar6;
  undefined8 uVar7;
  ulonglong uVar8;
  undefined *puVar9;
  longlong *plVar10;
  undefined1 auStackX_18 [8];
  
                    /* 0x11d370  485  forget_problem */
  uVar8 = (ulonglong)param_1;
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  lVar3 = *(longlong *)(*plVar2 + 0x6b8);
  if ((_debug & 0x800) != 0) {
    if ((byte)(param_1 - 1) < 0x10) {
      puVar9 = *(undefined **)(&UNK_101998dc0 + uVar8 * 0x18);
    }
    else {
      puVar9 = &UNK_101999390;
    }
    FUN_10004bc80(&UNK_1019993b0,param_2,puVar9);
  }
  if (param_1 == 0xe) {
    plVar4 = *(longlong **)(lVar3 + 8);
    plVar6 = (longlong *)plVar4[1];
    cVar1 = *(char *)((longlong)plVar6 + 0x19);
    plVar10 = plVar4;
    while (cVar1 == '\0') {
      if ((ulonglong)plVar6[4] < param_2) {
        plVar6 = plVar6 + 2;
      }
      else {
        plVar10 = plVar6;
      }
      plVar6 = (longlong *)*plVar6;
      cVar1 = *(char *)((longlong)plVar6 + 0x19);
    }
    if (((*(char *)((longlong)plVar10 + 0x19) != '\0') || (param_2 < (ulonglong)plVar10[4])) ||
       (plVar10 == plVar4)) {
      return (ulonglong)plVar6 & 0xffffffffffffff00;
    }
    FUN_100061bb0(auStackX_18,lVar3 + 8,plVar10,0xb6);
  }
  uVar7 = FUN_10006ac40(plVar2,param_2);
  bVar5 = func_0x000100363930(plVar2 + uVar8 + 0x108,*plVar2,uVar7,0x41);
  func_0x000100363930(plVar2 + uVar8 + 0x108,*plVar2,uVar7,0x53);
  return (ulonglong)bVar5;
}

