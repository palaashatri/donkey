// requested: del_encoding
// resolved: del_encoding @ 1001d51c0


undefined8 del_encoding(int param_1)

{
  undefined1 **ppuVar1;
  longlong lVar2;
  int iVar3;
  longlong lVar4;
  undefined *puVar5;
  ulonglong uVar6;
  longlong lVar7;
  undefined1 *puStack_38;
  longlong lStack_30;
  undefined8 uStack_28;
  
                    /* 0x1d51c0  280  del_encoding */
  lVar7 = *(longlong *)(lRam0000000101fddb40 + 0x618);
  uVar6 = (ulonglong)param_1;
  if (param_1 < 1) {
    return 0;
  }
  if (*(ulonglong *)(lVar7 + 0x10) <= uVar6) {
    return 0;
  }
  lVar2 = uVar6 * 0x18;
  if (*(longlong *)(*(longlong *)(lVar7 + 8) + 8 + lVar2) == 0) {
    puVar5 = &UNK_10198c24b;
code_r0x0001001d1e0a:
    iVar3 = _strnicmp(puVar5,&UNK_1019a4eb0,4);
    if (iVar3 == 0) {
      if (puVar5[4] == '1') {
        if (puVar5[5] == '6') {
          lVar4 = 0x24;
          goto code_r0x0001001d1e4d;
        }
      }
      else if ((puVar5[4] == '3') && (lVar4 = 0x28, puVar5[5] == '2')) goto code_r0x0001001d1e4d;
    }
  }
  else {
    puVar5 = *(undefined **)(*(longlong *)(lVar7 + 8) + lVar2);
    if (puVar5 != (undefined *)0x0) goto code_r0x0001001d1e0a;
  }
  lVar4 = 0x20;
code_r0x0001001d1e4d:
  if (param_1 == *(int *)(lVar4 + lVar7)) {
    return 0;
  }
  puStack_38 = (undefined1 *)0x0;
  lStack_30 = 0;
  uStack_28 = 0;
  puStack_38 = (undefined1 *)qvector_reserve(&puStack_38,0,1);
  lStack_30 = 1;
  *puStack_38 = 0;
  FUN_1001d00d0(lVar7 + 8,uVar6,*(longlong *)(lVar7 + 8) + lVar2,&puStack_38,0xb2);
  ppuVar1 = (undefined1 **)(*(longlong *)(lVar7 + 8) + uVar6 * 0x18);
  if (ppuVar1 != &puStack_38) {
    lVar7 = lStack_30 + -1;
    if (lStack_30 == 0) {
      lVar7 = 0;
    }
    if (lVar7 == 0) {
      ppuVar1[1] = (undefined1 *)0x0;
    }
    else {
      FUN_10002b4d0(ppuVar1,puStack_38);
    }
  }
  if (puStack_38 != (undefined1 *)0x0) {
    lStack_30 = 0;
    func_0x0001003afc60();
  }
  return 1;
}

