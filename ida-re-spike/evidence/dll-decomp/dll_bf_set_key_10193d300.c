// requested: bf_set_key
// resolved: bf_set_key @ 10193d300


void bf_set_key(uint *param_1,longlong param_2,uint param_3)

{
  undefined1 *puVar1;
  uint uVar2;
  uint uVar3;
  uint *puVar4;
  uint uVar5;
  longlong lVar6;
  ulonglong uVar7;
  longlong lVar8;
  longlong lVar9;
  uint auStackX_20 [2];
  uint auStack_28 [4];
  
                    /* 0x193d300  93  bf_set_key */
  lVar8 = 4;
  puVar4 = param_1 + 0x13;
  lVar9 = 4;
  do {
    lVar6 = 0x80;
    do {
      puVar4[-1] = *(uint *)((longlong)puVar4 + ((longlong)&UNK_101e27954 - (longlong)param_1));
      *puVar4 = *(uint *)((longlong)puVar4 + ((longlong)&UNK_101e27958 - (longlong)param_1));
      puVar4 = puVar4 + 2;
      lVar6 = lVar6 + -1;
    } while (lVar6 != 0);
    lVar9 = lVar9 + -1;
  } while (lVar9 != 0);
  uVar7 = 0;
  lVar9 = 0x12;
  puVar4 = param_1;
  do {
    puVar1 = (undefined1 *)(uVar7 + param_2);
    uVar5 = (int)uVar7 + 1;
    uVar2 = 0;
    if (uVar5 < param_3) {
      uVar2 = uVar5;
    }
    uVar5 = 0;
    if (uVar2 + 1 < param_3) {
      uVar5 = uVar2 + 1;
    }
    uVar3 = 0;
    if (uVar5 + 1 < param_3) {
      uVar3 = uVar5 + 1;
    }
    uVar7 = 0;
    if (uVar3 + 1 < param_3) {
      uVar7 = (ulonglong)(uVar3 + 1);
    }
    *puVar4 = CONCAT31(CONCAT21(CONCAT11(*puVar1,*(undefined1 *)((ulonglong)uVar2 + param_2)),
                                *(undefined1 *)((ulonglong)uVar5 + param_2)),
                       *(undefined1 *)((ulonglong)uVar3 + param_2)) ^
              *(uint *)((longlong)puVar4 + ((longlong)&UNK_101e27950 - (longlong)param_1));
    lVar9 = lVar9 + -1;
    puVar4 = puVar4 + 1;
  } while (lVar9 != 0);
  auStackX_20[0] = 0;
  auStack_28[0] = 0;
  lVar9 = 9;
  puVar4 = param_1;
  do {
    FUN_10193ce20(auStackX_20,auStack_28,param_1);
    puVar4[1] = auStack_28[0];
    *puVar4 = auStackX_20[0];
    puVar4 = puVar4 + 2;
    lVar9 = lVar9 + -1;
  } while (lVar9 != 0);
  puVar4 = param_1 + 0x12;
  do {
    lVar9 = 0x80;
    do {
      FUN_10193ce20(auStackX_20,auStack_28,param_1);
      puVar4[1] = auStack_28[0];
      *puVar4 = auStackX_20[0];
      puVar4 = puVar4 + 2;
      lVar9 = lVar9 + -1;
    } while (lVar9 != 0);
    lVar8 = lVar8 + -1;
  } while (lVar8 != 0);
  return;
}

