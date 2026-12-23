// requested: perform_redo
// resolved: perform_redo @ 10010ed30


ulonglong perform_redo(void)

{
  undefined8 *puVar1;
  undefined8 *puVar2;
  longlong lVar3;
  undefined8 *puVar4;
  code *pcVar5;
  uint uVar6;
  ulonglong uVar7;
  undefined *puVar8;
  undefined8 uVar9;
  undefined7 uVar10;
  undefined7 extraout_var;
  longlong lVar11;
  undefined *puVar12;
  undefined *puVar13;
  bool bVar14;
  ulonglong uStack_68;
  ulonglong uStack_60;
  ulonglong uStack_58;
  longlong lStack_50;
  undefined *puStack_48;
  longlong lStack_40;
  longlong lStack_38;
  
                    /* 0x10ed30  1292  perform_redo */
  puVar4 = *(undefined8 **)(lRam0000000101fddb40 + 0x718);
  uVar7 = FUN_10021a2c0(*puVar4);
  puVar1 = puVar4 + 1;
  puVar2 = (undefined8 *)puVar4[4];
  if (puVar2 == puVar1) {
    uVar7 = uVar7 & 0xffffffffffffff00;
  }
  else {
    *(undefined4 *)((longlong)puVar4 + 0x74) = 2;
    *(undefined1 *)(puVar4 + 0xf) = 0;
    if (puVar2[6] != 0) {
      FUN_10010e610(puVar4,puVar2 + 5,0,0);
      if ((ulonglong)puVar4[0xd] < (ulonglong)puVar2[6]) goto code_r0x00010010defc;
      puVar4[0xd] = puVar4[0xd] - puVar2[6];
      if (puVar2[5] != 0) {
        puVar2[6] = 0;
        func_0x0001003afc60();
        puVar2[5] = 0;
        puVar2[7] = 0;
      }
    }
    lVar3 = puVar4[4];
    puStack_48 = (undefined *)0x0;
    lVar11 = 0;
    lStack_40 = 0;
    lStack_38 = 0;
    uStack_68 = *(ulonglong *)(lVar3 + 0x10);
    uStack_60 = *(longlong *)(lVar3 + 0x18) + uStack_68;
    unpack_dd(&uStack_68);
    uVar6 = unpack_dd(&uStack_68,uStack_60);
    uStack_58 = 0;
    if (uVar6 != 0) {
      uVar7 = uStack_68 + uVar6;
      if (((uVar7 < uStack_68) || (uStack_60 < uVar7)) ||
         (bVar14 = uStack_68 == 0, uStack_58 = uStack_68, uStack_68 = uVar7, bVar14)) {
        if (under_debugger != '\0') {
          pcVar5 = (code *)swi(3);
          uVar7 = (*pcVar5)();
          return uVar7;
        }
        interr(0x68d);
code_r0x00010010defc:
        if (under_debugger == '\0') {
          interr(0x6df);
          pcVar5 = (code *)swi(3);
          uVar7 = (*pcVar5)();
          return uVar7;
        }
        pcVar5 = (code *)swi(3);
        uVar7 = (*pcVar5)();
        return uVar7;
      }
    }
    lStack_50 = uVar6 + uStack_58;
    puVar8 = (undefined *)unpack_ds(&uStack_58,lStack_50,1);
    puVar12 = (undefined *)0x0;
    if (puVar8 != (undefined *)0x0) {
      lVar11 = func_0x0001015f0e20(puVar8);
      lVar11 = lVar11 + 1;
      puVar12 = puVar8;
      puStack_48 = puVar8;
      lStack_40 = lVar11;
      lStack_38 = lVar11;
    }
    puVar2 = *(undefined8 **)puVar4[4];
    puVar4[4] = puVar2;
    puVar8 = &UNK_10198c24b;
    if (lVar11 != 0) {
      puVar8 = puVar12;
    }
    puVar13 = puVar8;
    if (puVar2 != puVar1) {
      puVar13 = (undefined *)0x0;
    }
    uVar9 = FUN_10010e610(puVar4,lVar3 + 0x10,1,puVar13);
    if (puVar2 != puVar1) {
      uVar9 = FUN_10010e610(puVar4,puVar4[4] + 0x28,1,puVar8);
    }
    *(undefined4 *)((longlong)puVar4 + 0x74) = 0;
    uVar10 = (undefined7)((ulonglong)uVar9 >> 8);
    *(bool *)(puVar4 + 0xf) = puVar4[3] != 0;
    if (puVar12 != (undefined *)0x0) {
      func_0x0001003afc60(puVar12);
      uVar10 = extraout_var;
    }
    uVar7 = CONCAT71(uVar10,1);
  }
  return uVar7;
}

