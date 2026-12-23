// requested: 0x10030ea50
// resolved: FUN_10030ea50 @ 10030ea50


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined8 *
FUN_10030ea50(undefined8 *param_1,undefined8 param_2,undefined4 param_3,undefined1 param_4,
             undefined8 param_5,ulonglong param_6,undefined8 param_7,ulonglong param_8,
             undefined8 param_9,undefined2 param_10)

{
  longlong lVar1;
  uint uVar2;
  ulonglong uVar3;
  
  uVar2 = 0;
  *param_1 = 0;
  param_1[1] = 0;
  param_1[2] = 0;
  param_1[3] = 0;
  param_1[4] = 0;
  param_1[5] = 0;
  param_1[6] = 0;
  param_1[7] = 0;
  param_1[8] = param_9;
  *(undefined4 *)(param_1 + 0x19) = _UNK_1019bc8c8;
  *(undefined1 *)((longlong)param_1 + 0xcc) = UNK_1019bc8cc;
  *(undefined1 *)((longlong)param_1 + 0xcd) = 0;
  *(undefined8 *)((longlong)param_1 + 0xce) = 0x6d;
  *(undefined8 *)((longlong)param_1 + 0xd6) = 0;
  *(undefined4 *)((longlong)param_1 + 0xde) = 0;
  *(undefined4 *)((longlong)param_1 + 0xe2) = 0xaabbccdd;
  *(undefined2 *)((longlong)param_1 + 0xe6) = 0x38e;
  *(undefined1 *)(param_1 + 0x1d) = 0;
  *(undefined8 *)((longlong)param_1 + 0xe9) = 0;
  *(undefined8 *)((longlong)param_1 + 0xf1) = 0;
  *(undefined8 *)((longlong)param_1 + 0xf9) = 0;
  *(undefined8 *)((longlong)param_1 + 0x101) = 0;
  *(undefined8 *)((longlong)param_1 + 0x109) = 0;
  *(undefined8 *)((longlong)param_1 + 0x111) = 0;
  *(undefined8 *)((longlong)param_1 + 0x119) = 0;
  *(undefined4 *)((longlong)param_1 + 0x121) = 0;
  qstrncpy(param_1 + 0x19,param_2,6);
  *(undefined2 *)((longlong)param_1 + 0xe6) = param_10;
  *(undefined4 *)((longlong)param_1 + 0xde) = param_3;
  *(undefined1 *)(param_1 + 0x1d) = param_4;
  *(undefined8 *)((longlong)param_1 + 0xce) = 0x6d;
  if (0x10 < param_6) {
    param_6 = 0x10;
  }
  func_0x0001015f0de4((longlong)param_1 + 0x125,param_5,param_6);
  param_1[9] = 0;
  param_1[10] = 0;
  param_1[0xb] = 0;
  param_1[0xc] = 0;
  param_1[0xd] = 0;
  param_1[0xe] = 0;
  param_1[0xf] = 0;
  param_1[0x10] = 0;
  param_1[0x11] = 0;
  param_1[0x12] = 0;
  param_1[0x13] = 0;
  param_1[0x14] = 0;
  param_1[0x15] = 0;
  param_1[0x16] = 0;
  param_1[0x17] = 0;
  param_1[0x18] = 0;
  uVar3 = 0x80;
  if (param_8 < 0x80) {
    uVar3 = param_8;
  }
  func_0x0001015f0de4(param_1 + 9,param_7,uVar3);
  lVar1 = 0xed;
  if (*(longlong *)(param_1[8] + 8) == 0) {
    *(undefined8 *)((longlong)param_1 + 0x119) = 0;
  }
  else {
    *(undefined8 *)((longlong)param_1 + 0x119) = 0xed;
    uVar2 = *(uint *)(param_1[8] + 8);
    param_1[6] = (ulonglong)uVar2 * 8;
    lVar1 = (ulonglong)uVar2 * 8 + 0xed;
  }
  *(uint *)((longlong)param_1 + 0x121) = uVar2;
  *(longlong *)((longlong)param_1 + 0xd6) = lVar1;
  return param_1;
}

