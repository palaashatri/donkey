// requested: qvprintf
// resolved: qvprintf @ 1003b0620


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void qvprintf(undefined8 param_1,undefined8 param_2)

{
  undefined8 uVar1;
  undefined4 *puVar2;
  longlong lVar3;
  undefined8 uVar4;
  undefined8 *puVar5;
  longlong lVar6;
  ulonglong uVar7;
  undefined1 *puVar8;
  undefined *puStack_50;
  undefined1 auStack_48 [24];
  undefined *puStack_30;
  undefined8 auStack_28 [2];
  ulonglong auStack_18 [2];
  
                    /* 0x3b0620  1466  qvprintf */
  puStack_30 = &UNK_1003b063b;
  lVar6 = __acrt_iob_func(1);
  auStack_18[0] = _DAT_101fb7140 ^ (ulonglong)auStack_18;
  if (lVar6 == 0) {
    puStack_50 = &UNK_1003b04dd;
    func_0x0001003b4090(1);
    puStack_50 = &UNK_1003b04e3;
    puVar2 = (undefined4 *)_errno();
    *puVar2 = 9;
    puStack_50 = &UNK_1003b04f3;
    func_0x0001003b4090(1);
    puVar8 = auStack_48;
  }
  else {
    puStack_50 = &UNK_1003b0502;
    func_0x0001015f0e20(param_1);
    puStack_50 = &UNK_1003b0522;
    lVar3 = FUN_1015f0350();
    lVar3 = -lVar3;
    puVar8 = auStack_48 + lVar3;
    *(undefined **)(auStack_48 + lVar3 + -8) = &UNK_1003b0532;
    uVar4 = FUN_1003affe0(param_1,(longlong)auStack_18 + lVar3);
    *(undefined **)(auStack_48 + lVar3 + -8) = &UNK_1003b053a;
    puVar5 = (undefined8 *)func_0x0001003b03c0();
    *(undefined8 *)((longlong)auStack_28 + lVar3) = param_2;
    uVar1 = *puVar5;
    *(undefined **)(auStack_48 + lVar3 + -8) = &UNK_1003b0551;
    __stdio_common_vfprintf(uVar1,lVar6,uVar4,0);
  }
  uVar7 = auStack_18[0] ^ (ulonglong)auStack_18;
  *(undefined **)(puVar8 + -8) = &UNK_1003b055d;
  FUN_1015efaf0(uVar7);
  return;
}

