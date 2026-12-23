// requested: qveprintf
// resolved: qveprintf @ 1003b0460


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void qveprintf(undefined8 param_1,undefined8 param_2)

{
  undefined8 uVar1;
  longlong lVar2;
  undefined4 *puVar3;
  longlong lVar4;
  undefined8 uVar5;
  undefined8 *puVar6;
  ulonglong uVar7;
  undefined1 *puVar8;
  undefined *puStack_50;
  undefined1 auStack_48 [24];
  undefined *puStack_30;
  undefined8 auStack_28 [2];
  ulonglong auStack_18 [2];
  
                    /* 0x3b0460  1463  qveprintf */
  puStack_30 = &UNK_1003b047b;
  lVar2 = __acrt_iob_func(2);
  auStack_18[0] = _DAT_101fb7140 ^ (ulonglong)auStack_18;
  if (lVar2 == 0) {
    puStack_50 = &UNK_1003b04dd;
    func_0x0001003b4090(1);
    puStack_50 = &UNK_1003b04e3;
    puVar3 = (undefined4 *)_errno();
    *puVar3 = 9;
    puStack_50 = &UNK_1003b04f3;
    func_0x0001003b4090(1);
    puVar8 = auStack_48;
  }
  else {
    puStack_50 = &UNK_1003b0502;
    func_0x0001015f0e20(param_1);
    puStack_50 = &UNK_1003b0522;
    lVar4 = FUN_1015f0350();
    lVar4 = -lVar4;
    *(undefined **)(auStack_48 + lVar4 + -8) = &UNK_1003b0532;
    uVar5 = FUN_1003affe0(param_1,(longlong)auStack_18 + lVar4);
    *(undefined **)(auStack_48 + lVar4 + -8) = &UNK_1003b053a;
    puVar6 = (undefined8 *)func_0x0001003b03c0();
    *(undefined8 *)((longlong)auStack_28 + lVar4) = param_2;
    uVar1 = *puVar6;
    *(undefined **)(auStack_48 + lVar4 + -8) = &UNK_1003b0551;
    __stdio_common_vfprintf(uVar1,lVar2,uVar5,0);
    puVar8 = auStack_48 + lVar4;
  }
  uVar7 = auStack_18[0] ^ (ulonglong)auStack_18;
  *(undefined **)(puVar8 + -8) = &UNK_1003b055d;
  FUN_1015efaf0(uVar7);
  return;
}

