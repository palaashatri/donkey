// requested: cancel_undo_point
// resolved: cancel_undo_point @ 10010ea10


ulonglong cancel_undo_point(int param_1)

{
  longlong *plVar1;
  longlong lVar2;
  longlong *plVar3;
  code *pcVar4;
  undefined1 uVar5;
  ulonglong uVar6;
  undefined8 *puVar7;
  longlong lVar8;
  ulonglong uVar9;
  ulonglong uVar10;
  bool bVar11;
  longlong lStackX_10;
  undefined1 auStackX_18 [8];
  ulonglong uStack_28;
  ulonglong uStack_20;
  
                    /* 0x10ea10  153  cancel_undo_point */
  lVar2 = *(longlong *)(uRam0000000101fddb40 + 0x718);
  plVar1 = (longlong *)(lVar2 + 8);
  uVar6 = uRam0000000101fddb40;
  if ((*(longlong *)(lVar2 + 0x18) == 0) || (*(longlong **)(lVar2 + 0x20) != plVar1)) {
code_r0x00010010ea3d:
    uVar6 = uVar6 & 0xffffffffffffff00;
  }
  else {
    lVar8 = (*(longlong **)(lVar2 + 0x20))[1];
    uStack_28 = *(ulonglong *)(lVar8 + 0x10);
    uVar10 = *(ulonglong *)(lVar8 + 0x18);
    uStack_20 = *(longlong *)(lVar8 + 0x18) + *(longlong *)(lVar8 + 0x10);
    unpack_dd(&uStack_28);
    uVar6 = unpack_dd(&uStack_28,uStack_20);
    if (((int)uVar6 != 0) &&
       (((uVar9 = (uVar6 & 0xffffffff) + uStack_28, uVar9 < uStack_28 || (uStack_20 < uVar9)) ||
        (bVar11 = uStack_28 == 0, uStack_28 = uVar9, bVar11)))) {
      if (under_debugger == '\0') {
        interr(0x68d);
        pcVar4 = (code *)swi(3);
        uVar6 = (*pcVar4)();
        return uVar6;
      }
      pcVar4 = (code *)swi(3);
      uVar6 = (*pcVar4)();
      return uVar6;
    }
    if (uStack_28 < uStack_20) {
      if (param_1 == 1) {
        if (lVar8 != *plVar1) {
          plVar3 = *(longlong **)(lVar8 + 8);
          FUN_1000497a0(plVar3 + 2,uStack_28,uStack_20 - uStack_28);
          lVar8 = *plVar3;
          uVar10 = uVar10 + (uStack_28 - uStack_20);
        }
      }
      else {
        if (param_1 != 2) goto code_r0x00010010ea3d;
        FUN_10010df20(lVar2);
      }
    }
    lStackX_10 = lVar8;
    puVar7 = (undefined8 *)FUN_10010d840(plVar1,auStackX_18,&lStackX_10);
    *(undefined8 *)(lVar2 + 0x20) = *puVar7;
    if (*(ulonglong *)(lVar2 + 0x68) < uVar10) {
      if (under_debugger == '\0') {
        interr(0x6df);
        pcVar4 = (code *)swi(3);
        uVar6 = (*pcVar4)();
        return uVar6;
      }
      pcVar4 = (code *)swi(3);
      uVar6 = (*pcVar4)();
      return uVar6;
    }
    lVar8 = *(ulonglong *)(lVar2 + 0x68) - uVar10;
    *(longlong *)(lVar2 + 0x68) = lVar8;
    if ((*(longlong *)(lVar2 + 0x18) == 0) || (*(int *)(lVar2 + 0x74) != 0)) {
      uVar5 = 0;
    }
    else {
      uVar5 = 1;
    }
    *(undefined1 *)(lVar2 + 0x78) = uVar5;
    uVar6 = CONCAT71((int7)((ulonglong)lVar8 >> 8),1);
  }
  return uVar6;
}

