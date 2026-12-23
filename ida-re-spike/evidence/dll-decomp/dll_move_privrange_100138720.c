// requested: move_privrange
// resolved: move_privrange @ 100138720


/* WARNING: Removing unreachable block (ram,0x000100137a81) */
/* WARNING: Removing unreachable block (ram,0x000100137ab2) */
/* WARNING: Removing unreachable block (ram,0x000100137abc) */
/* WARNING: Removing unreachable block (ram,0x000100137ac0) */
/* WARNING: Removing unreachable block (ram,0x000100137ac9) */
/* WARNING: Removing unreachable block (ram,0x000100137ae1) */
/* WARNING: Removing unreachable block (ram,0x000100137aeb) */
/* WARNING: Removing unreachable block (ram,0x000100137b02) */
/* WARNING: Removing unreachable block (ram,0x000100137b0c) */
/* WARNING: Removing unreachable block (ram,0x000100137b17) */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void move_privrange(longlong param_1)

{
  char cVar1;
  int iVar2;
  undefined8 uVar3;
  longlong lVar4;
  longlong *plVar5;
  longlong lVar6;
  undefined *puVar7;
  undefined *puVar8;
  undefined8 *puVar9;
  undefined8 *puVar10;
  undefined *puVar11;
  undefined1 auStack_1a8 [32];
  ulonglong uStack_188;
  ulonglong uStack_180;
  undefined *puStack_178;
  longlong lStack_170;
  undefined8 uStack_168;
  longlong lStack_160;
  longlong lStack_158;
  undefined *puStack_138;
  longlong lStack_130;
  undefined8 uStack_128;
  undefined8 *puStack_120;
  longlong lStack_118;
  undefined8 uStack_110;
  undefined8 uStack_108;
  undefined8 *puStack_100;
  undefined8 uStack_f8;
  undefined8 uStack_f0;
  undefined1 auStack_e8 [24];
  longlong lStack_d0;
  undefined8 uStack_c8;
  undefined8 uStack_c0;
  undefined1 auStack_a8 [32];
  undefined *puStack_88;
  undefined8 *puStack_80;
  undefined8 **ppuStack_78;
  undefined **ppuStack_50;
  ulonglong uStack_48;
  
  lVar6 = lRam0000000101fddb40;
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)auStack_1a8;
  puVar9 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  lStack_160 = 0;
  lStack_158 = 0;
  puStack_100 = puVar9;
  FUN_1001da150(*puVar9,0x1a,&lStack_160,0x10);
  if (param_1 != lStack_160) {
    param_1 = param_1 - lStack_160;
    uStack_188 = param_1 + lStack_160;
    uStack_180 = lStack_158 + param_1;
    if ((((*(int *)(puVar9[3] + 0x18) != 4) ||
         (cVar1 = func_0x0001003c4b80(puVar9 + 0x6b,&uStack_188,0), cVar1 == '\0')) &&
        (uStack_188 < uStack_180)) &&
       (cVar1 = func_0x0001003c4b80(puVar9 + 0x66,&uStack_188,0), cVar1 == '\0')) {
      uVar3 = FUN_1001d9600(lVar6);
      uStack_f8 = FUN_1001d9660(lVar6);
      puStack_120 = (undefined8 *)0x0;
      lStack_118 = 0;
      uStack_110 = 0;
      puStack_88 = &UNK_10199c810;
      puStack_80 = &uStack_f8;
      ppuStack_78 = &puStack_120;
      ppuStack_50 = &puStack_88;
      uStack_f0 = uVar3;
      func_0x00010036a2b0(lVar6,&UNK_10198f3cf,&puStack_88);
      if (ppuStack_50 != (undefined **)0x0) {
        (**(code **)(*ppuStack_50 + 0x20))(ppuStack_50,ppuStack_50 != &puStack_88);
      }
      puVar10 = puStack_120 + lStack_118 * 4;
      for (puVar9 = puStack_120; puVar9 != puVar10; puVar9 = puVar9 + 4) {
        puStack_178 = (undefined *)0x0;
        lStack_170 = 0;
        uStack_168 = 0;
        uStack_108 = *puVar9;
        lVar4 = func_0x000100363b30(&uStack_108,lVar6,&puStack_178);
        puVar11 = puStack_178;
        if (lVar4 < 1) {
code_r0x000100137a4f:
          FUN_10004bc80(&UNK_10199c3a0);
          if (puStack_178 != (undefined *)0x0) {
            lStack_170 = 0;
            func_0x0001003afc60();
          }
          goto code_r0x000100137bec;
        }
        puVar8 = &UNK_10198c24b;
        if (puVar9[2] != 0) {
          puVar8 = (undefined *)puVar9[1];
        }
        puVar7 = &UNK_10198c24b;
        if (lStack_170 != 0) {
          puVar7 = puStack_178;
        }
        iVar2 = func_0x0001015f0e32(puVar7,puVar8);
        if (iVar2 != 0) goto code_r0x000100137a4f;
        if (puVar11 != (undefined *)0x0) {
          lStack_170 = 0;
          func_0x0001003afc60(puVar11);
        }
      }
      puVar9 = (undefined8 *)&UNK_10199bc30;
      puVar11 = &UNK_10199bc30;
      do {
        if (*(code **)(puVar11 + 8) != (code *)0x0) {
          plVar5 = (longlong *)(**(code **)(puVar11 + 8))();
          (**(code **)(*plVar5 + 0x18))(plVar5,lVar6);
        }
        puVar10 = puStack_100;
        puVar11 = puVar11 + 0x10;
      } while (puVar11 != &UNK_10199bfd0);
      FUN_100133270(auStack_e8,puStack_100,param_1);
      FUN_1001373b0(auStack_e8,&uStack_188);
      FUN_1001deac0(*puVar10,0x1a,&uStack_188,0x10);
      *(undefined1 *)(puVar10 + 0x133) = 1;
      do {
        if (puVar9[1] == 0) {
          func_0x0001001373a0(&UNK_10199c3e8,*puVar9);
        }
        else {
          func_0x0001001373a0(&UNK_10199c408,*puVar9);
          plVar5 = (longlong *)(*(code *)puVar9[1])();
          (**(code **)(*plVar5 + 0x10))(plVar5,lVar6,&lStack_160,param_1);
        }
        puVar9 = puVar9 + 2;
      } while (puVar9 != (undefined8 *)&UNK_10199bfd0);
      switch_dbctx((longlong)*(int *)(lVar6 + 0x58));
      puStack_138 = (undefined *)0x0;
      lStack_130 = 0;
      uStack_128 = 0;
      lVar6 = FUN_10004bce0(0x5f,&lStack_160,param_1,&puStack_138);
      *(undefined1 *)(puVar10 + 0x133) = 0;
      if (lVar6 == -1) {
        puVar11 = &UNK_10198c24b;
        if (lStack_130 != 0) {
          puVar11 = puStack_138;
        }
        func_0x0001001373a0(&UNK_10199c428,puVar11);
      }
      if (puStack_138 != (undefined *)0x0) {
        lStack_130 = 0;
        func_0x0001003afc60();
        puStack_138 = (undefined *)0x0;
        uStack_128 = 0;
      }
      FUN_100064250(auStack_a8);
      if (lStack_d0 != 0) {
        uStack_c8 = 0;
        func_0x0001003afc60();
        lStack_d0 = 0;
        uStack_c0 = 0;
      }
code_r0x000100137bec:
      if (puStack_120 != (undefined8 *)0x0) {
        puVar9 = puStack_120;
        if (lStack_118 != 0) {
          lVar4 = 0;
          lVar6 = lStack_118;
          do {
            if (*(longlong *)((longlong)puVar9 + lVar4 + 8) != 0) {
              *(undefined8 *)((longlong)puVar9 + lVar4 + 0x10) = 0;
              func_0x0001003afc60();
              *(undefined8 *)((longlong)puVar9 + lVar4 + 8) = 0;
              *(undefined8 *)((longlong)puVar9 + lVar4 + 0x18) = 0;
              puVar9 = puStack_120;
            }
            lVar4 = lVar4 + 0x20;
            lVar6 = lVar6 + -1;
          } while (lVar6 != 0);
        }
        lStack_118 = 0;
        func_0x0001003afc60(puVar9);
      }
    }
  }
  FUN_1015efaf0(uStack_48 ^ (ulonglong)auStack_1a8);
  return;
}

