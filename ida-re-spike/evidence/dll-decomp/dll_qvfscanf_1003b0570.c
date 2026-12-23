// requested: qvfscanf
// resolved: qvfscanf @ 1003b0570


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void qvfscanf(undefined8 param_1,undefined8 param_2,undefined8 param_3)

{
  undefined8 uVar1;
  longlong lVar2;
  undefined8 uVar3;
  undefined8 *puVar4;
  ulonglong uVar5;
  undefined *apuStack_50 [5];
  undefined8 auStack_28 [2];
  ulonglong auStack_18 [2];
  
                    /* 0x3b0570  1465  qvfscanf */
  auStack_18[0] = _DAT_101fb7140 ^ (ulonglong)auStack_18;
  apuStack_50[0] = &UNK_1003b05a6;
  func_0x0001015f0e20(param_2);
  apuStack_50[0] = &UNK_1003b05c6;
  lVar2 = FUN_1015f0350();
  lVar2 = -lVar2;
  *(undefined **)((longlong)apuStack_50 + lVar2) = &UNK_1003b05d6;
  uVar3 = FUN_1003affe0(param_2,(longlong)auStack_18 + lVar2);
  *(undefined **)((longlong)apuStack_50 + lVar2) = &UNK_1003b05de;
  puVar4 = (undefined8 *)func_0x0001003b03d0();
  *(undefined8 *)((longlong)auStack_28 + lVar2) = param_3;
  uVar1 = *puVar4;
  *(undefined **)((longlong)apuStack_50 + lVar2) = &UNK_1003b05f5;
  __stdio_common_vfscanf(uVar1,param_1,uVar3,0);
  uVar5 = auStack_18[0] ^ (ulonglong)auStack_18;
  *(undefined **)((longlong)apuStack_50 + lVar2) = &UNK_1003b0601;
  FUN_1015efaf0(uVar5);
  return;
}

