// requested: load_til_header
// resolved: load_til_header @ 1002857f0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void load_til_header(undefined8 param_1,undefined8 param_2,undefined8 param_3)

{
  longlong lVar1;
  longlong lVar2;
  longlong *plVar3;
  longlong *plVar4;
  ulonglong uVar5;
  undefined1 auStack_588 [32];
  undefined1 *puStack_568;
  undefined1 *puStack_560;
  undefined8 uStack_558;
  undefined8 *puStack_550;
  undefined1 *puStack_548;
  undefined1 auStack_538 [8];
  undefined8 uStack_530;
  undefined1 auStack_528 [272];
  undefined1 auStack_418 [1024];
  ulonglong uStack_18;
  
                    /* 0x2857f0  1077  load_til_header */
  uStack_18 = _DAT_101fb7140 ^ (ulonglong)auStack_588;
  lVar1 = *(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x688);
  puStack_548 = auStack_538;
  puStack_550 = &uStack_530;
  puStack_560 = auStack_528;
  uStack_558 = 0x104;
  puStack_568 = auStack_418;
  lVar2 = FUN_1002756b0(lVar1,param_1,param_2,param_3);
  if (lVar2 != 0) {
    plVar3 = *(longlong **)(lVar1 + 8);
    for (plVar4 = plVar3; plVar4 != plVar3 + *(longlong *)(lVar1 + 0x10); plVar4 = plVar4 + 1) {
      if (lVar2 == *plVar4) goto code_r0x0001002858c1;
    }
    uVar5 = *(longlong *)(lVar1 + 0x10) + 1;
    if (*(ulonglong *)(lVar1 + 0x18) < uVar5) {
      plVar3 = (longlong *)qvector_reserve(lVar1 + 8,plVar3,uVar5,8);
      *(longlong **)(lVar1 + 8) = plVar3;
    }
    plVar3[*(longlong *)(lVar1 + 0x10)] = lVar2;
    *(longlong *)(lVar1 + 0x10) = *(longlong *)(lVar1 + 0x10) + 1;
code_r0x0001002858c1:
    *(int *)(lVar2 + 0x50) = *(int *)(lVar2 + 0x50) + 1;
  }
  qfclose(uStack_530);
  FUN_1015efaf0(uStack_18 ^ (ulonglong)auStack_588);
  return;
}

