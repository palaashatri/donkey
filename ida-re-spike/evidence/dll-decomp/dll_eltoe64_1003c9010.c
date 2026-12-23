// requested: eltoe64
// resolved: eltoe @ 1003c9010


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void eltoe(longlong param_1,undefined2 *param_2)

{
  short sVar1;
  ushort uVar2;
  undefined1 auStack_48 [32];
  undefined8 uStack_28;
  undefined8 uStack_20;
  undefined4 uStack_18;
  undefined2 uStack_14;
  ulonglong uStack_10;
  
  uStack_10 = _DAT_101fb7140 ^ (ulonglong)auStack_48;
  uStack_18 = 0;
  uStack_14 = 0;
  uStack_28 = 0;
  uStack_20 = 0;
  if (param_1 < 0) {
    param_1 = -param_1;
    uStack_28 = 0xffff;
  }
  else if (param_1 == 0) {
    uStack_28._2_2_ = 0;
    uVar2 = uStack_28._2_2_;
    goto code_r0x0001003c6dd6;
  }
  uStack_28 = CONCAT26((short)((ulonglong)param_1 >> 0x20),
                       CONCAT24((short)((ulonglong)param_1 >> 0x30),(undefined4)uStack_28));
  uStack_20 = CONCAT62((int6)param_1,(short)((ulonglong)param_1 >> 0x10)) & 0xffffffff;
  sVar1 = FUN_1003c7650(&uStack_28);
  uVar2 = 0x402e - sVar1;
code_r0x0001003c6dd6:
  if ((short)uStack_28 == 0) {
    param_2[7] = uVar2;
  }
  else {
    param_2[7] = uVar2 | 0x8000;
  }
  param_2[6] = uStack_28._6_2_;
  param_2[5] = (undefined2)uStack_20;
  param_2[4] = uStack_20._2_2_;
  param_2[3] = uStack_20._4_2_;
  param_2[2] = uStack_20._6_2_;
  param_2[1] = (undefined2)uStack_18;
  *param_2 = uStack_18._2_2_;
  FUN_1015efaf0(uStack_10 ^ (ulonglong)auStack_48);
  return;
}

