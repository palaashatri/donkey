// requested: qvfprintf
// resolved: qvfprintf @ 1003b04a0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void qvfprintf(longlong param_1,undefined8 param_2,undefined8 param_3)

{
  undefined8 uVar1;
  undefined4 *puVar2;
  longlong lVar3;
  undefined8 uVar4;
  undefined8 *puVar5;
  ulonglong uVar6;
  undefined1 *puVar7;
  undefined *puStack_50;
  undefined1 auStack_48 [32];
  undefined8 auStack_28 [2];
  ulonglong auStack_18 [2];
  
                    /* 0x3b04a0  1464  qvfprintf */
  auStack_18[0] = _DAT_101fb7140 ^ (ulonglong)auStack_18;
  if (param_1 == 0) {
    puStack_50 = &UNK_1003b04dd;
    func_0x0001003b4090(1);
    puStack_50 = &UNK_1003b04e3;
    puVar2 = (undefined4 *)_errno();
    *puVar2 = 9;
    puStack_50 = &UNK_1003b04f3;
    func_0x0001003b4090(1);
    puVar7 = auStack_48;
  }
  else {
    puStack_50 = &UNK_1003b0502;
    func_0x0001015f0e20(param_2);
    puStack_50 = &UNK_1003b0522;
    lVar3 = FUN_1015f0350();
    lVar3 = -lVar3;
    *(undefined **)(auStack_48 + lVar3 + -8) = &UNK_1003b0532;
    uVar4 = FUN_1003affe0(param_2,(longlong)auStack_18 + lVar3);
    *(undefined **)(auStack_48 + lVar3 + -8) = &UNK_1003b053a;
    puVar5 = (undefined8 *)func_0x0001003b03c0();
    *(undefined8 *)((longlong)auStack_28 + lVar3) = param_3;
    uVar1 = *puVar5;
    *(undefined **)(auStack_48 + lVar3 + -8) = &UNK_1003b0551;
    __stdio_common_vfprintf(uVar1,param_1,uVar4,0);
    puVar7 = auStack_48 + lVar3;
  }
  uVar6 = auStack_18[0] ^ (ulonglong)auStack_18;
  *(undefined **)(puVar7 + -8) = &UNK_1003b055d;
  FUN_1015efaf0(uVar6);
  return;
}

