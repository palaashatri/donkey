// requested: qvsscanf
// resolved: qvsscanf @ 1003b0800


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void qvsscanf(undefined8 param_1,undefined8 param_2,undefined8 param_3)

{
  undefined8 uVar1;
  longlong lVar2;
  undefined8 uVar3;
  undefined8 *puVar4;
  ulonglong uVar5;
  undefined *apuStack_50 [5];
  undefined8 auStack_28 [2];
  ulonglong auStack_18 [2];
  
                    /* 0x3b0800  1468  qvsscanf */
  auStack_18[0] = _DAT_101fb7140 ^ (ulonglong)auStack_18;
  apuStack_50[0] = &UNK_1003b0836;
  func_0x0001015f0e20(param_2);
  apuStack_50[0] = &UNK_1003b0856;
  lVar2 = FUN_1015f0350();
  lVar2 = -lVar2;
  *(undefined **)((longlong)apuStack_50 + lVar2) = &UNK_1003b0866;
  uVar3 = FUN_1003affe0(param_2,(longlong)auStack_18 + lVar2);
  *(undefined **)((longlong)apuStack_50 + lVar2) = &UNK_1003b086e;
  puVar4 = (undefined8 *)func_0x0001003b03d0();
  *(undefined8 *)((longlong)auStack_28 + lVar2 + 8) = param_3;
  *(undefined8 *)((longlong)auStack_28 + lVar2) = 0;
  uVar1 = *puVar4;
  *(undefined **)((longlong)apuStack_50 + lVar2) = &UNK_1003b0892;
  __stdio_common_vsscanf(uVar1,param_1,0xffffffffffffffff,uVar3);
  uVar5 = auStack_18[0] ^ (ulonglong)auStack_18;
  *(undefined **)((longlong)apuStack_50 + lVar2) = &UNK_1003b089e;
  FUN_1015efaf0(uVar5);
  return;
}

