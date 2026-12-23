// requested: std_out_segm_footer
// resolved: std_out_segm_footer @ 100084a20


void std_out_segm_footer(undefined8 param_1,undefined8 *param_2)

{
  longlong *plVar1;
  ulonglong uVar2;
  code *pcVar3;
  undefined4 uVar4;
  longlong lVar5;
  undefined **ppuVar6;
  undefined *puVar7;
  undefined *puStack_28;
  longlong lStack_20;
  undefined8 uStack_18;
  
                    /* 0x84a20  1743  std_out_segm_footer */
  puStack_28 = (undefined *)0x0;
  lStack_20 = 0;
  uStack_18 = 0;
  puVar7 = &UNK_10198c268;
  if (param_2 != (undefined8 *)0x0) {
    plVar1 = *(longlong **)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x6c0);
    uVar2 = param_2[2];
    if ((uVar2 == 0) || ((ulonglong)plVar1[0xf] <= uVar2)) {
      uVar4 = FUN_10013ae20(*(longlong *)(*plVar1 + 0x668) + 0x538,*param_2);
      FUN_10002cc20(&puStack_28,&UNK_1019933f8,uVar4);
    }
    else {
      ppuVar6 = (undefined **)((longlong)(int)uVar2 * 0x38 + plVar1[0xe]);
      if ((*(char *)((longlong)ppuVar6 + 0x34) != '\0') || (ppuVar6[1] < (undefined *)0x2)) {
        if (under_debugger == '\0') {
          interr(0x4ed);
          pcVar3 = (code *)swi(3);
          (*pcVar3)();
          return;
        }
        pcVar3 = (code *)swi(3);
        (*pcVar3)();
        return;
      }
      if (&puStack_28 != ppuVar6) {
        if (ppuVar6[1] == (undefined *)0x1) {
          lStack_20 = 0;
        }
        else {
          FUN_10002b4d0(&puStack_28,*ppuVar6);
        }
      }
    }
    lVar5 = lStack_20 + -1;
    if (lStack_20 == 0) {
      lVar5 = 0;
    }
    if (0 < lVar5) {
      puVar7 = puStack_28;
    }
  }
  FUN_10004ef30(param_1,&UNK_101993598,puVar7);
  if (puStack_28 != (undefined *)0x0) {
    lStack_20 = 0;
    qfree();
  }
  return;
}

