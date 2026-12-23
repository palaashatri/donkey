// requested: get_idp_descs
// resolved: get_idp_descs @ 1000a4e90


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void get_idp_descs(void)

{
  longlong lVar1;
  longlong *plVar2;
  undefined8 uVar3;
  longlong lVar4;
  undefined8 uVar5;
  undefined *puVar6;
  undefined *puVar7;
  undefined8 *puVar8;
  undefined8 *puVar9;
  undefined8 *puVar10;
  undefined8 *puVar11;
  undefined1 auStack_1a8 [32];
  undefined *puStack_188;
  undefined *puStack_178;
  longlong lStack_170;
  undefined *puStack_168;
  longlong lStack_160;
  undefined8 uStack_158;
  undefined1 auStack_148 [272];
  ulonglong uStack_38;
  
                    /* 0xa4e90  659  get_idp_descs */
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  uStack_38 = _DAT_101fb7140 ^ (ulonglong)auStack_1a8;
  lVar1 = *(longlong *)(*plVar2 + 0x5d8);
  if (*(longlong *)(lVar1 + 0x10) == 0) {
    FUN_1000a20a0(lVar1);
    *(undefined1 *)(lVar1 + 0x44) = 0;
    puStack_168 = &UNK_101994ce8;
    lStack_160 = *plVar2;
    uStack_158 = 0;
    puStack_188 = (undefined *)((ulonglong)puStack_188 & 0xffffffffffffff00);
    FUN_100259a10(0,0,&UNK_101994d80,&puStack_168);
    puStack_178 = &UNK_101994d70;
    lStack_170 = *plVar2;
    for_all_extlangs(&puStack_178,1);
    lVar4 = *(longlong *)(lVar1 + 8);
    if (lVar4 != *(longlong *)(lVar1 + 0x10) * 0x58 + lVar4) {
      do {
        if (*(char *)(lVar4 + 0x51) == '\0') {
          FUN_1000a04d0(lVar4);
          func_0x0001015f0dc6(lVar4,lVar4 + 0x58,
                              (((*(longlong *)(lVar1 + 0x10) * 0x58 - lVar4) +
                               *(longlong *)(lVar1 + 8)) / 0x58 + -1) * 0x58);
          *(longlong *)(lVar1 + 0x10) = *(longlong *)(lVar1 + 0x10) + -1;
          *(undefined1 *)(lVar1 + 0x44) = 1;
        }
        else {
          lVar4 = lVar4 + 0x58;
        }
      } while (lVar4 != *(longlong *)(lVar1 + 0x10) * 0x58 + *(longlong *)(lVar1 + 8));
    }
    if (*(char *)(lVar1 + 0x44) != '\0') {
      uVar3 = get_user_idadir();
      puStack_188 = (undefined *)0x0;
      qmakepath(auStack_148,0x104,uVar3,&UNK_101994d30);
      lVar4 = fopenWT(auStack_148);
      if (lVar4 != 0) {
        puVar10 = *(undefined8 **)(lVar1 + 8);
        puVar11 = puVar10 + *(longlong *)(lVar1 + 0x10) * 0xb;
        for (; puVar10 != puVar11; puVar10 = puVar10 + 0xb) {
          puVar7 = &UNK_10198c24b;
          if (puVar10[5] != 0) {
            puVar7 = (undefined *)puVar10[4];
          }
          uVar3 = puVar10[3];
          puVar6 = &UNK_10198c24b;
          if (puVar10[1] != 0) {
            puVar6 = (undefined *)*puVar10;
          }
          uVar5 = func_0x0001003b49f0(puVar6);
          puStack_188 = puVar7;
          FUN_10005cc40(lVar4,&UNK_101994d40,uVar5,uVar3);
          FUN_10005cc40(lVar4,&UNK_101994d4c,puVar10[8]);
          puVar8 = (undefined8 *)puVar10[7];
          puVar9 = puVar8 + puVar10[8] * 7;
          for (; puVar8 != puVar9; puVar8 = puVar8 + 7) {
            puStack_188 = &UNK_10198c24b;
            if (puVar8[4] != 0) {
              puStack_188 = (undefined *)puVar8[3];
            }
            puVar7 = &UNK_10198f3cf;
            if (*(char *)(puVar8 + 6) != '\0') {
              puVar7 = &UNK_101993e38;
            }
            puVar6 = &UNK_10198c24b;
            if (puVar8[1] != 0) {
              puVar6 = (undefined *)*puVar8;
            }
            FUN_10005cc40(lVar4,&UNK_101994d58,puVar6,puVar7);
          }
          FUN_10005cc40(lVar4,&UNK_101991958);
        }
        qfclose(lVar4);
      }
    }
  }
  FUN_1015efaf0(uStack_38 ^ (ulonglong)auStack_1a8);
  return;
}

