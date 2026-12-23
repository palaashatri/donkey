// requested: calc_file_crc32
// resolved: calc_file_crc32 @ 1003cbcc0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void calc_file_crc32(undefined8 param_1)

{
  undefined4 uVar1;
  longlong lVar2;
  ulonglong uVar3;
  ulonglong uVar4;
  ulonglong uVar5;
  undefined8 uStack_10;
  
                    /* 0x3cbcc0  128  calc_file_crc32 */
  uStack_10 = &UNK_1003cbcda;
  lVar2 = FUN_1015f0350();
  lVar2 = -lVar2;
  *(ulonglong *)((longlong)register0x00000020 + lVar2 + 0x1018) =
       _DAT_101fb7140 ^ (longlong)register0x00000020 + lVar2 + -8;
  *(undefined **)((longlong)&uStack_10 + lVar2) = &UNK_1003cbcfc;
  qlseek();
  *(undefined **)((longlong)&uStack_10 + lVar2) = &UNK_1003cbd04;
  uVar3 = func_0x0001003bf630(param_1);
  uVar1 = 0;
  for (; 0 < (longlong)uVar3; uVar3 = uVar3 - uVar5) {
    uVar5 = 0x1000;
    if (uVar3 < 0x1000) {
      uVar5 = uVar3;
    }
    *(undefined **)((longlong)&uStack_10 + lVar2) = &UNK_1003cbd2c;
    uVar4 = func_0x0001003bf590(param_1,(longlong)register0x00000020 + lVar2 + 0x18,uVar5);
    if (uVar4 != uVar5) break;
    *(undefined **)((longlong)&uStack_10 + lVar2) = &UNK_1003cbd40;
    uVar1 = func_0x00010161a290(uVar1,(longlong)register0x00000020 + lVar2 + 0x18,uVar5 & 0xffffffff
                               );
  }
  uVar3 = *(ulonglong *)((longlong)register0x00000020 + lVar2 + 0x1018);
  *(undefined **)((longlong)&uStack_10 + lVar2) = &UNK_1003cbd5c;
  FUN_1015efaf0(uVar3 ^ (longlong)register0x00000020 + lVar2 + -8);
  return;
}

