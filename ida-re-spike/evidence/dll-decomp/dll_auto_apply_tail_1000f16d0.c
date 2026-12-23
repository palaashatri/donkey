// requested: auto_apply_tail
// resolved: auto_apply_tail @ 1000f16d0


void auto_apply_tail(longlong param_1,longlong param_2)

{
  longlong lVar1;
  longlong *plVar2;
  code *pcVar3;
  uint uVar4;
  int iVar5;
  int *piVar6;
  longlong lVar7;
  undefined8 uVar8;
  int iVar9;
  undefined8 uStackX_8;
  
                    /* 0xf16d0  69  auto_apply_tail */
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  iVar9 = 0;
  lVar1 = *(longlong *)(*plVar2 + 0x5e0);
  piVar6 = (int *)&UNK_1019972e0;
  do {
    if (*piVar6 == 0x23) {
      uVar4 = getinf(10);
      if ((*(uint *)(&UNK_101997370 + (longlong)iVar9 * 4) & uVar4) != 0) {
        if (param_2 == -1) {
          lVar7 = FUN_10013ab00(plVar2 + 0xb1,param_1);
        }
        else {
          lVar7 = FUN_10021b5c0(plVar2,param_2);
        }
        if ((lVar7 == 0) ||
           ((param_2 != -1 && (iVar5 = FUN_10021b630(plVar2,lVar7,param_1), iVar5 < 0)))) {
          uVar8 = FUN_10006ac40(plVar2,param_1);
          lVar7 = func_0x000100363820(lVar1 + 0x50,*plVar2,uVar8,0x41);
          if ((lVar7 == 0) || ((lVar7 == -1 && (param_2 != -1)))) {
            uStackX_8 = FUN_10006ac40(plVar2,param_2);
            func_0x0001003639d0(lVar1 + 0x50,*plVar2,uVar8,&uStackX_8,8,0x41);
          }
          FUN_1000ef140(lVar1,iVar9,param_1,param_1 + 1);
        }
      }
      return;
    }
    iVar9 = iVar9 + 1;
    piVar6 = piVar6 + 1;
  } while ((longlong)piVar6 < 0x101997318);
  if (under_debugger == '\0') {
    interr(0x2c);
    pcVar3 = (code *)swi(3);
    (*pcVar3)();
    return;
  }
  pcVar3 = (code *)swi(3);
  (*pcVar3)();
  return;
}

