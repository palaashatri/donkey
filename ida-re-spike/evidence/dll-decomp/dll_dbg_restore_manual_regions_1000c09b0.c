// requested: dbg_restore_manual_regions
// resolved: dbg_restore_manual_regions @ 1000c09b0


void dbg_restore_manual_regions(longlong *param_1)

{
  undefined8 *puVar1;
  char cVar2;
  uint uVar3;
  int iVar4;
  longlong lVar5;
  longlong lVar6;
  undefined1 uVar7;
  ulonglong *puVar8;
  ulonglong uVar9;
  ulonglong uVar10;
  undefined1 auStackX_8 [8];
  undefined1 *puStack_58;
  undefined1 *puStack_50;
  undefined1 *puStack_48;
  longlong lStack_40;
  undefined8 uStack_38;
  
                    /* 0xc09b0  257  dbg_restore_manual_regions */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  netnode_check(auStackX_8,&UNK_101996278,0,0);
  cVar2 = func_0x000100363880(*puVar1,auStackX_8);
  if (cVar2 != '\0') {
    puStack_48 = (undefined1 *)0x0;
    lStack_40 = 0;
    uStack_38 = 0;
    lVar5 = FUN_1003638b0(auStackX_8,*puVar1,&puStack_48,1,0,0x52);
    if (0 < lVar5) {
      puStack_58 = puStack_48;
      puStack_50 = puStack_48 + lStack_40;
      uVar3 = unpack_dd(&puStack_58);
      if (0 < (int)uVar3) {
        FUN_1000c0320(param_1,(longlong)(int)uVar3);
        lVar5 = 0;
        uVar10 = (ulonglong)uVar3;
        do {
          puVar8 = (ulonglong *)(*param_1 + lVar5);
          cVar2 = func_0x0001003b6bc0();
          if (cVar2 == '\0') {
            uVar9 = unpack_dq(&puStack_58,puStack_50);
          }
          else {
            uVar3 = unpack_dd();
            uVar9 = (ulonglong)uVar3;
            if (uVar3 == 0xffffffff) {
              uVar9 = 0xffffffffffffffff;
            }
          }
          *puVar8 = uVar9;
          cVar2 = func_0x0001003b6bc0();
          if (cVar2 == '\0') {
            lVar6 = unpack_dq(&puStack_58,puStack_50);
            uVar9 = lVar6 + uVar9;
          }
          else {
            iVar4 = unpack_dd();
            uVar9 = (ulonglong)(uint)(iVar4 + (int)uVar9);
            if (uVar9 == 0xffffffff) {
              uVar9 = 0xffffffffffffffff;
            }
          }
          puVar8[1] = uVar9;
          cVar2 = func_0x0001003b6bc0();
          if (cVar2 == '\0') {
            uVar9 = unpack_dq(&puStack_58,puStack_50);
          }
          else {
            uVar3 = unpack_dd();
            uVar9 = (ulonglong)uVar3;
            if (uVar3 == 0xffffffff) {
              uVar9 = 0xffffffffffffffff;
            }
          }
          puVar8[8] = uVar9;
          uVar9 = unpack_ds(&puStack_58,puStack_50,1);
          if (uVar9 != 0) {
            lVar6 = func_0x0001015f0e20(uVar9);
            puVar8[2] = uVar9;
            puVar8[4] = lVar6 + 1U;
            puVar8[3] = lVar6 + 1U;
          }
          uVar9 = unpack_ds(&puStack_58,puStack_50,1);
          if (uVar9 != 0) {
            lVar6 = func_0x0001015f0e20();
            puVar8[5] = uVar9;
            puVar8[7] = lVar6 + 1U;
            puVar8[6] = lVar6 + 1U;
          }
          uVar7 = 0;
          if (puStack_58 < puStack_50) {
            uVar7 = *puStack_58;
            puStack_58 = puStack_58 + 1;
          }
          *(undefined1 *)((longlong)puVar8 + 0x49) = uVar7;
          uVar7 = 0;
          if (puStack_58 < puStack_50) {
            uVar7 = *puStack_58;
            puStack_58 = puStack_58 + 1;
          }
          *(undefined1 *)(puVar8 + 9) = uVar7;
          lVar5 = lVar5 + 0x50;
          uVar10 = uVar10 - 1;
        } while (uVar10 != 0);
      }
    }
    if (puStack_48 != (undefined1 *)0x0) {
      lStack_40 = 0;
      func_0x0001003afc60();
    }
  }
  return;
}

