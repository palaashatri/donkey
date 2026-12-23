// requested: zip_inflate
// resolved: zip_inflate @ 1003cbac0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void zip_inflate(undefined8 param_1,code *param_2,code *param_3)

{
  bool bVar1;
  int iVar2;
  longlong lVar3;
  longlong lVar4;
  undefined8 uVar5;
  longlong lVar6;
  undefined8 auStackX_8 [3];
  undefined1 auStack_10048 [32768];
  undefined1 auStack_8048 [32768];
  ulonglong uStack_48;
  undefined8 uStack_40;
  
                    /* 0x3cbac0  1897  zip_inflate */
  uStack_40 = &UNK_1003cbae2;
  lVar3 = FUN_1015f0350();
  lVar3 = -lVar3;
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)(auStack_8048 + lVar3 + 0x8010);
  *(undefined8 *)(auStack_8048 + lVar3 + 0x8040) = 0;
  *(undefined8 *)((longlong)auStackX_8 + lVar3 + -8) = 0;
  *(undefined8 *)(auStack_10048 + lVar3 + 0x10080) = 0;
  *(undefined1 **)(auStack_8048 + lVar3 + 0x8040) = auStack_10048;
  lVar6 = 0x8000;
  *(undefined4 *)((longlong)auStackX_8 + lVar3 + -8) = 0x8000;
  *(undefined8 *)(auStack_8048 + lVar3 + 0x8030) = 0;
  *(undefined8 *)(auStack_8048 + lVar3 + 0x8038) = 0;
  *(undefined8 *)((longlong)auStackX_8 + lVar3) = 0;
  *(undefined8 *)((longlong)auStackX_8 + lVar3 + 8) = 0;
  *(undefined8 *)((longlong)auStackX_8 + lVar3 + 0x10) = 0;
  *(undefined8 *)(auStack_10048 + lVar3 + 0x10068) = 0;
  *(undefined8 *)(auStack_10048 + lVar3 + 0x10070) = 0;
  *(undefined8 *)(auStack_10048 + lVar3 + 0x10078) = 0;
  *(undefined **)((longlong)&uStack_40 + lVar3) = &UNK_1003cbb4b;
  iVar2 = func_0x000101617770(auStack_8048 + lVar3 + 0x8030,&UNK_1019c8ac0,0x58);
  bVar1 = true;
  while (iVar2 == 0) {
    if ((*(int *)(auStack_8048 + lVar3 + 0x8038) == 0) && (0 < lVar6)) {
      *(undefined **)((longlong)&uStack_40 + lVar3) = &UNK_1003cbb7f;
      lVar6 = (*param_2)(param_1,auStack_8048,0x8000);
      if (lVar6 < 0) break;
      *(int *)(auStack_8048 + lVar3 + 0x8038) = (int)lVar6;
      *(undefined1 **)(auStack_8048 + lVar3 + 0x8030) = auStack_8048;
      if ((bVar1) && (bVar1 = false, cRam0000000101fe6590 != '\0')) {
        *(undefined **)((longlong)&uStack_40 + lVar3) = &UNK_1003cbbb6;
        func_0x000101617780(auStack_8048 + lVar3 + 0x8030);
      }
    }
    if (*(int *)((longlong)auStackX_8 + lVar3 + -8) == 0) {
      *(undefined **)((longlong)&uStack_40 + lVar3) = &UNK_1003cbbcd;
      lVar4 = (*param_3)(param_1,auStack_10048,0x8000);
      if (lVar4 != 0x8000) break;
      *(undefined4 *)((longlong)auStackX_8 + lVar3 + -8) = 0x8000;
      *(undefined1 **)(auStack_8048 + lVar3 + 0x8040) = auStack_10048;
    }
    uVar5 = 4;
    if (*(int *)(auStack_8048 + lVar3 + 0x8038) != 0) {
      uVar5 = 0;
    }
    *(undefined **)((longlong)&uStack_40 + lVar3) = &UNK_1003cbc02;
    iVar2 = FUN_101615bc0(auStack_8048 + lVar3 + 0x8030,uVar5);
  }
  *(undefined **)((longlong)&uStack_40 + lVar3) = &UNK_1003cbc30;
  FUN_101617460(auStack_8048 + lVar3 + 0x8030);
  lVar6 = *(longlong *)(auStack_8048 + lVar3 + 0x8040);
  if (lVar6 - (longlong)auStack_10048 != 0) {
    *(undefined **)((longlong)&uStack_40 + lVar3) = &UNK_1003cbc4d;
    (*param_3)(param_1,auStack_10048,lVar6 - (longlong)auStack_10048);
  }
  *(undefined **)((longlong)&uStack_40 + lVar3) = &UNK_1003cbc75;
  FUN_1015efaf0(uStack_48 ^ (ulonglong)(auStack_8048 + lVar3 + 0x8010));
  return;
}

