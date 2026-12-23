// requested: zip_deflate
// resolved: zip_deflate @ 1003cb620


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void zip_deflate(undefined8 param_1,code *param_2,code *param_3)

{
  int iVar1;
  longlong lVar2;
  longlong lVar3;
  undefined8 uVar4;
  longlong lVar5;
  undefined8 auStackX_8 [3];
  undefined1 auStack_10048 [32768];
  undefined1 auStack_8048 [32768];
  ulonglong uStack_48;
  undefined8 uStack_40;
  
                    /* 0x3cb620  1894  zip_deflate */
  uStack_40 = &UNK_1003cb642;
  lVar2 = FUN_1015f0350();
  lVar2 = -lVar2;
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)(auStack_8048 + lVar2 + 0x8010);
  *(undefined8 *)(auStack_8048 + lVar2 + 0x8040) = 0;
  *(undefined8 *)((longlong)auStackX_8 + lVar2 + -8) = 0;
  *(undefined8 *)(auStack_10048 + lVar2 + 0x10080) = 0;
  *(undefined1 **)(auStack_8048 + lVar2 + 0x8040) = auStack_10048;
  lVar5 = 0x8000;
  *(undefined4 *)((longlong)auStackX_8 + lVar2 + -8) = 0x8000;
  *(undefined8 *)(auStack_8048 + lVar2 + 0x8030) = 0;
  *(undefined8 *)(auStack_8048 + lVar2 + 0x8038) = 0;
  *(undefined8 *)((longlong)auStackX_8 + lVar2) = 0;
  *(undefined8 *)((longlong)auStackX_8 + lVar2 + 8) = 0;
  *(undefined8 *)((longlong)auStackX_8 + lVar2 + 0x10) = 0;
  *(undefined8 *)(auStack_10048 + lVar2 + 0x10068) = 0;
  *(undefined8 *)(auStack_10048 + lVar2 + 0x10070) = 0;
  *(undefined8 *)(auStack_10048 + lVar2 + 0x10078) = 0;
  *(undefined **)((longlong)&uStack_40 + lVar2) = &UNK_1003cb6b0;
  iVar1 = FUN_101614e60(auStack_8048 + lVar2 + 0x8030,0xffffffff,&UNK_1019c8ac0,0x58);
  while (iVar1 == 0) {
    iVar1 = *(int *)(auStack_8048 + lVar2 + 0x8038);
    if ((iVar1 == 0) && (0 < lVar5)) {
      *(undefined **)((longlong)&uStack_40 + lVar2) = &UNK_1003cb6e3;
      lVar5 = (*param_2)(param_1,auStack_8048,0x8000);
      if (lVar5 < 0) break;
      *(undefined1 **)(auStack_8048 + lVar2 + 0x8030) = auStack_8048;
      iVar1 = (int)lVar5;
      *(int *)(auStack_8048 + lVar2 + 0x8038) = iVar1;
    }
    if (*(int *)((longlong)auStackX_8 + lVar2 + -8) == 0) {
      *(undefined **)((longlong)&uStack_40 + lVar2) = &UNK_1003cb714;
      lVar3 = (*param_3)(param_1,auStack_10048,0x8000);
      if (lVar3 != 0x8000) break;
      *(undefined4 *)((longlong)auStackX_8 + lVar2 + -8) = 0x8000;
      *(undefined1 **)(auStack_8048 + lVar2 + 0x8040) = auStack_10048;
      iVar1 = *(int *)(auStack_8048 + lVar2 + 0x8038);
    }
    uVar4 = 4;
    if (iVar1 != 0) {
      uVar4 = 0;
    }
    *(undefined **)((longlong)&uStack_40 + lVar2) = &UNK_1003cb746;
    iVar1 = FUN_101614010(auStack_8048 + lVar2 + 0x8030,uVar4);
  }
  *(undefined **)((longlong)&uStack_40 + lVar2) = &UNK_1003cb766;
  FUN_101614aa0(auStack_8048 + lVar2 + 0x8030);
  lVar5 = *(longlong *)(auStack_8048 + lVar2 + 0x8040);
  if (lVar5 - (longlong)auStack_10048 != 0) {
    *(undefined **)((longlong)&uStack_40 + lVar2) = &UNK_1003cb784;
    (*param_3)(param_1,auStack_10048,lVar5 - (longlong)auStack_10048);
  }
  *(undefined **)((longlong)&uStack_40 + lVar2) = &UNK_1003cb7ad;
  FUN_1015efaf0(uStack_48 ^ (ulonglong)(auStack_8048 + lVar2 + 0x8010));
  return;
}

