// requested: del_idasgn
// resolved: del_idasgn @ 100229aa0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void del_idasgn(int param_1)

{
  longlong *plVar1;
  undefined8 *puVar2;
  longlong *plVar3;
  int iVar4;
  int iVar5;
  longlong lVar6;
  ulonglong uVar7;
  longlong lVar8;
  longlong lVar9;
  undefined1 auStack_488 [32];
  undefined8 uStack_468;
  undefined4 uStack_460;
  longlong alStack_458 [2];
  undefined1 auStack_448 [1024];
  ulonglong uStack_48;
  
                    /* 0x229aa0  286  del_idasgn */
  plVar3 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)auStack_488;
  lVar9 = (longlong)param_1;
  plVar1 = plVar3 + 0x119;
  puVar2 = *(undefined8 **)(*plVar3 + 0x6d0);
  iVar4 = func_0x000100363820(plVar1,*plVar3,0xfffffffffffffffe,0x41);
  if ((param_1 < iVar4) && (iVar5 = FUN_100226a80(plVar3,param_1), iVar5 != 2)) {
    if (iVar5 == 3) {
      free_idasgn(*puVar2);
      *puVar2 = 0;
      alStack_458[0] = func_0x000100363820(plVar1,*plVar3,0xffffffffffffffff,0x41);
      alStack_458[0] = alStack_458[0] + -1;
      uStack_460 = 0x41;
      uStack_468 = 8;
      func_0x0001003639d0(plVar1,*plVar3,0xffffffffffffffff,alStack_458);
    }
    iVar4 = iVar4 + -1;
    uStack_460 = 0x41;
    alStack_458[0] = (longlong)iVar4;
    uStack_468 = 8;
    func_0x0001003639d0(plVar1,*plVar3,0xfffffffffffffffe,alStack_458);
    if (param_1 < iVar4) {
      lVar8 = (longlong)(param_1 + 1);
      uVar7 = (ulonglong)(uint)(iVar4 - param_1);
      do {
        uStack_460 = 0x53;
        uStack_468 = 0x400;
        lVar6 = func_0x000100363a10(plVar1,*plVar3,lVar8,auStack_448);
        if (-1 < lVar6) {
          uStack_460 = 0x53;
          uStack_468 = 0;
          func_0x0001003639d0(plVar1,*plVar3,lVar9,auStack_448);
        }
        lVar8 = lVar8 + 1;
        lVar9 = lVar9 + 1;
        uVar7 = uVar7 - 1;
        param_1 = iVar4;
      } while (uVar7 != 0);
    }
    lVar9 = (longlong)param_1;
    func_0x000100363930(plVar1,*plVar3,lVar9,0x53);
    func_0x000100363930(plVar1,*plVar3,lVar9,0x41);
    func_0x000100363930(plVar1,*plVar3,lVar9,0x50);
  }
  FUN_1015efaf0(uStack_48 ^ (ulonglong)auStack_488);
  return;
}

