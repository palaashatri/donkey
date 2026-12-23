// requested: perform_undo
// resolved: perform_undo @ 10010ed50


ulonglong perform_undo(void)

{
  undefined8 *puVar1;
  longlong lVar2;
  undefined8 *puVar3;
  code *pcVar4;
  uint uVar5;
  undefined *puVar6;
  longlong lVar7;
  undefined8 uVar8;
  undefined7 uVar10;
  undefined7 extraout_var;
  ulonglong uVar9;
  undefined *puVar11;
  bool bVar12;
  ulonglong uStack_48;
  ulonglong uStack_40;
  ulonglong uStack_38;
  longlong lStack_30;
  undefined *puStack_28;
  longlong lStack_20;
  longlong lStack_18;
  
                    /* 0x10ed50  1293  perform_undo */
  puVar3 = *(undefined8 **)(lRam0000000101fddb40 + 0x718);
  FUN_10021a2c0(*puVar3);
  puVar1 = (undefined8 *)puVar3[4];
  if (puVar1 == (undefined8 *)puVar3[1]) {
    uVar9 = (ulonglong)puVar1 & 0xffffffffffffff00;
  }
  else {
    *(undefined4 *)((longlong)puVar3 + 0x74) = 2;
    *(undefined1 *)(puVar3 + 0xf) = 0;
    if ((puVar1 != puVar3 + 1) && (puVar1[6] != 0)) {
      FUN_10010e610(puVar3,puVar1 + 5,0,0);
    }
    lVar2 = *(longlong *)(puVar3[4] + 8);
    puVar3[4] = lVar2;
    puStack_28 = (undefined *)0x0;
    lVar7 = 0;
    lStack_20 = 0;
    lStack_18 = 0;
    uStack_48 = *(ulonglong *)(lVar2 + 0x10);
    uStack_40 = *(longlong *)(lVar2 + 0x18) + uStack_48;
    unpack_dd(&uStack_48);
    uVar5 = unpack_dd(&uStack_48,uStack_40);
    uStack_38 = 0;
    if (uVar5 != 0) {
      uVar9 = uVar5 + uStack_48;
      if (((uVar9 < uStack_48) || (uStack_40 < uVar9)) ||
         (bVar12 = uStack_48 == 0, uStack_38 = uStack_48, uStack_48 = uVar9, bVar12)) {
        if (under_debugger == '\0') {
          interr(0x68d);
          pcVar4 = (code *)swi(3);
          uVar9 = (*pcVar4)();
          return uVar9;
        }
        pcVar4 = (code *)swi(3);
        uVar9 = (*pcVar4)();
        return uVar9;
      }
    }
    lStack_30 = uVar5 + uStack_38;
    puVar6 = (undefined *)unpack_ds(&uStack_38,lStack_30,1);
    puVar11 = (undefined *)0x0;
    if (puVar6 != (undefined *)0x0) {
      lVar7 = func_0x0001015f0e20(puVar6);
      lVar7 = lVar7 + 1;
      puVar11 = puVar6;
      puStack_28 = puVar6;
      lStack_20 = lVar7;
      lStack_18 = lVar7;
    }
    puVar6 = &UNK_10198c24b;
    if (lVar7 != 0) {
      puVar6 = puVar11;
    }
    uVar8 = FUN_10010e610(puVar3,puVar3[4] + 0x10,0,puVar6);
    *(undefined4 *)((longlong)puVar3 + 0x74) = 0;
    uVar10 = (undefined7)((ulonglong)uVar8 >> 8);
    *(bool *)(puVar3 + 0xf) = puVar3[3] != 0;
    if (puVar11 != (undefined *)0x0) {
      func_0x0001003afc60(puVar11);
      uVar10 = extraout_var;
    }
    uVar9 = CONCAT71(uVar10,1);
  }
  return uVar9;
}

