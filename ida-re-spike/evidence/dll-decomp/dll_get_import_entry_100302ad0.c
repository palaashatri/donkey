// requested: get_import_entry
// resolved: get_import_entry @ 100302ad0


undefined8 get_import_entry(longlong *param_1,ulonglong param_2)

{
  undefined8 *puVar1;
  int iVar2;
  undefined8 uVar3;
  char cVar4;
  undefined8 uVar5;
  longlong lVar6;
  ulonglong uVar7;
  longlong *plVar8;
  longlong lVar9;
  int iVar10;
  undefined8 uStackX_8;
  ulonglong uStackX_18;
  undefined8 uStackX_20;
  undefined8 auStack_98 [2];
  undefined8 uStack_88;
  undefined8 *puStack_80;
  longlong lStack_78;
  longlong lStack_70;
  undefined8 uStack_68;
  longlong lStack_60;
  longlong lStack_58;
  ulonglong uStack_50;
  int iStack_48;
  
                    /* 0x302ad0  663  get_import_entry */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  puStack_80 = puVar1 + 0xe8;
  plVar8 = (longlong *)
           ((((param_2 >> 0x30 & 0xff ^
              ((((((param_2 & 0xff ^ 0xcbf29ce484222325) * 0x100000001b3 ^ param_2 >> 8 & 0xff) *
                  0x100000001b3 ^ param_2 >> 0x10 & 0xff) * 0x100000001b3 ^ param_2 >> 0x18 & 0xff)
                * 0x100000001b3 ^ param_2 >> 0x20 & 0xff) * 0x100000001b3 ^ param_2 >> 0x28 & 0xff)
              * 0x100000001b3) * 0x100000001b3 ^ param_2 >> 0x38) * 0x100000001b3 & puVar1[0xee]) *
            0x10 + puVar1[0xeb]);
  lVar6 = plVar8[1];
  lVar9 = puVar1[0xe9];
  if (lVar6 == lVar9) {
code_r0x0001002ff538:
    lVar6 = 0;
  }
  else {
    uVar7 = *(ulonglong *)(lVar6 + 0x10);
    while (param_2 != uVar7) {
      if (lVar6 == *plVar8) goto code_r0x0001002ff538;
      lVar6 = *(longlong *)(lVar6 + 8);
      uVar7 = *(ulonglong *)(lVar6 + 0x10);
    }
  }
  if (lVar6 == 0) {
    lVar6 = lVar9;
  }
  uStackX_18 = param_2;
  if (lVar6 == lVar9) {
    uVar5 = FUN_10006ac40(puVar1,param_2);
    iVar10 = *(int *)(puVar1 + 0xf0);
    if (0 < iVar10) {
      iVar2 = iVar10;
      uStackX_20 = uVar5;
      do {
        iVar2 = iVar2 + -1;
        lStack_78 = 0;
        lStack_70 = 0;
        uStack_68 = 0;
        lStack_60 = 0;
        lStack_58 = 0;
        uStack_50 = 0;
        iStack_48 = iVar2;
        cVar4 = func_0x000100363b10(puVar1 + 0xe7,*puVar1,auStack_98,(longlong)iVar2,0x41);
        uStackX_8 = 0xffffffffffffffff;
        if (cVar4 != '\0') {
          uStackX_8 = auStack_98[0];
        }
        lVar9 = func_0x0001003638f0(&uStackX_8,*puVar1,&lStack_78,uVar5,0x53);
        lVar6 = func_0x000100363970(&uStackX_8,*puVar1,0x41);
        uVar5 = uStackX_20;
        while (uStackX_20 = uVar5, lVar6 != -1) {
          uVar5 = func_0x000100363820(&uStackX_8,*puVar1,lVar6,0x41);
          uVar7 = FUN_100074370(puVar1,uVar5);
          if (param_2 == uVar7) {
            if (uStack_50 < lStack_58 + 1U) {
              lStack_60 = qvector_reserve(&lStack_60,lStack_60,lStack_58 + 1U,8);
            }
            *(longlong *)(lStack_60 + lStack_58 * 8) = lVar6;
            lStack_58 = lStack_58 + 1;
          }
          lVar6 = func_0x000100363990(&uStackX_8,*puVar1,lVar6,0x41);
          uVar5 = uStackX_20;
        }
        cVar4 = func_0x000100363b10(&uStackX_8,*puVar1,&uStack_88,uVar5,0x4f);
        uVar3 = uStack_88;
        if (cVar4 != '\0') {
          if (uStack_50 < lStack_58 + 1U) {
            lStack_60 = qvector_reserve(&lStack_60,lStack_60,lStack_58 + 1U,8);
          }
          *(undefined8 *)(lStack_60 + lStack_58 * 8) = uVar3;
          lStack_58 = lStack_58 + 1;
          uVar5 = uStackX_20;
        }
        if ((0 < lVar9) || (lStack_58 != 0)) {
          if (param_1 != &lStack_78) {
            lVar6 = lStack_70 + -1;
            if (lStack_70 == 0) {
              lVar6 = 0;
            }
            if (lVar6 == 0) {
              param_1[1] = 0;
            }
            else {
              FUN_10002b4d0(param_1,lStack_78);
            }
          }
          FUN_1001afd50(param_1 + 3,&lStack_60);
          *(int *)(param_1 + 6) = iStack_48;
          FUN_1002fcfb0(puStack_80,auStack_98,&uStackX_18,&lStack_78);
          if (lStack_60 != 0) {
            lStack_58 = 0;
            func_0x0001003afc60();
            lStack_60 = 0;
            uStack_50 = 0;
          }
          if (lStack_78 != 0) {
            lStack_70 = 0;
            func_0x0001003afc60();
          }
          return 1;
        }
        if (lStack_60 != 0) {
          lStack_58 = 0;
          func_0x0001003afc60();
          lStack_60 = 0;
          uStack_50 = 0;
        }
        if (lStack_78 != 0) {
          lStack_70 = 0;
          func_0x0001003afc60();
        }
        iVar10 = iVar10 + -1;
      } while (0 < iVar10);
    }
    uVar5 = 0;
  }
  else {
    if (param_1 != (longlong *)(lVar6 + 0x18)) {
      lVar9 = *(longlong *)(lVar6 + 0x20) + -1;
      if (*(longlong *)(lVar6 + 0x20) == 0) {
        lVar9 = 0;
      }
      if (lVar9 == 0) {
        param_1[1] = 0;
      }
      else {
        FUN_10002b4d0(param_1,*(longlong *)(lVar6 + 0x18));
      }
    }
    FUN_1001afd50(param_1 + 3,lVar6 + 0x30);
    *(undefined4 *)(param_1 + 6) = *(undefined4 *)(lVar6 + 0x48);
    uVar5 = 1;
  }
  return uVar5;
}

