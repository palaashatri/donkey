// requested: 0x180001d30
// resolved: FUN_180001d30 @ 180001d30


undefined8 * FUN_180001d30(undefined8 *param_1)

{
  char cVar1;
  undefined8 uVar2;
  longlong lVar3;
  undefined4 uStack_74;
  undefined4 uStack_58;
  undefined4 uStack_54;
  
  uVar2 = func_0x0001800142a9();
  param_1[1] = uVar2;
  uVar2 = func_0x0001800142af();
  param_1[2] = uVar2;
  uVar2 = func_0x0001800142b5();
  param_1[3] = uVar2;
  param_1[4] = 0;
  param_1[5] = 0;
  param_1[6] = 0;
  param_1[7] = 0;
  param_1[8] = 0;
  param_1[9] = 0;
  param_1[10] = 0;
  param_1[0xb] = 0;
  param_1[0xc] = 0;
  *param_1 = &UNK_180019448;
  param_1[0xe] = 0;
  param_1[0xd] = &UNK_180018410;
  param_1[0xf] = param_1;
  param_1[0x11] = 0;
  param_1[0x10] = &UNK_180018420;
  param_1[0x12] = param_1;
  param_1[0x13] = &UNK_180018430;
  param_1[0x14] = param_1;
  *(undefined4 *)(param_1 + 0x16) = 1;
  param_1[0x15] = &UNK_180019430;
  param_1[0x17] = param_1;
  param_1[0x18] = CONCAT44(uStack_74,0x40);
  param_1[0x19] = &UNK_180019458;
  param_1[0x1a] = &UNK_180019470;
  param_1[0x1b] = param_1 + 0x15;
  uStack_58 = SUB84(param_1,0);
  uStack_54 = (undefined4)((ulonglong)param_1 >> 0x20);
  *(undefined4 *)(param_1 + 0x1c) = uStack_58;
  *(undefined4 *)((longlong)param_1 + 0xe4) = uStack_54;
  *(undefined4 *)(param_1 + 0x1d) = 0;
  *(undefined4 *)((longlong)param_1 + 0xec) = 0;
  *(undefined4 *)(param_1 + 0x1e) = 0;
  *(undefined4 *)((longlong)param_1 + 0xf4) = 0;
  *(undefined4 *)(param_1 + 0x1f) = 0xffffffff;
  *(undefined4 *)((longlong)param_1 + 0xfc) = 4;
  param_1[0x20] = param_1;
  param_1[0x21] = 0;
  param_1[0x22] = 0;
  param_1[0x23] = 0;
  param_1[0x24] = 0;
  param_1[0x25] = 0;
  param_1[0x26] = 0;
  param_1[0x27] = 0;
  lVar3 = FUN_1800143cc(0x30);
  *(longlong *)lVar3 = lVar3;
  *(longlong *)(lVar3 + 8) = lVar3;
  *(longlong *)(lVar3 + 0x10) = lVar3;
  *(undefined2 *)(lVar3 + 0x18) = 0x101;
  param_1[0x26] = lVar3;
  param_1[0x28] = 8;
  param_1[0x29] = 0xffffffffffffffff;
  param_1[0x2a] = 0xffffffffffffffff;
  param_1[0x2b] = 0;
  param_1[0x2c] = 0xffffffffffffffff;
  param_1[0x2d] = 0;
  param_1[0x2e] = 0xffffffffffffffff;
  param_1[0x2f] = 0xffffffffffffffff;
  param_1[0x30] = 0xffffffffffffffff;
  param_1[0x31] = 0xffffffffffffffff;
  param_1[0x32] = 0;
  param_1[0x33] = 0xffffffffffffffff;
  param_1[0x34] = 0;
  param_1[0x35] = 0xffffffffffffffff;
  param_1[0x36] = 0xffffffffffffffff;
  param_1[0x37] = 0xffffffffffffffff;
  param_1[0x38] = 0xffffffffffffffff;
  param_1[0x39] = 0xffffffffffffffff;
  param_1[0x3a] = 0xffffffffffffffff;
  param_1[0x3b] = 0xffffffffffffffff;
  param_1[0x3c] = 0xffffffffffffffff;
  param_1[0x3d] = 0xffffffffffffffff;
  *(undefined4 *)(param_1 + 0x3e) = 0;
  param_1[0x3f] = 0;
  *(undefined4 *)((longlong)param_1 + 0x204) = 0x1010000;
  *(undefined4 *)(param_1 + 0x41) = 0x100;
  *(undefined2 *)((longlong)param_1 + 0x20c) = 0;
  *(undefined1 *)((longlong)param_1 + 0x20e) = 0;
  param_1[0x42] = 0;
  *(undefined4 *)(param_1 + 0x43) = 0;
  FUN_180008840(param_1);
  func_0x00018001429d(3,param_1 + 0xd,param_1,0);
  func_0x00018001429d(0,param_1 + 0x10,param_1,0);
  func_0x000180014165(0,param_1 + 0x13,param_1);
  if (*(char *)((longlong)param_1 + 0x206) != '\0') {
    FUN_1800127f0(param_1,0);
  }
  cVar1 = (**(code **)callui_exref)(0x7f,param_1 + 0x18);
  if (cVar1 != '\0') {
    (**(code **)callui_exref)(0x81,&UNK_180019498,&UNK_180019458,1);
  }
  func_0x0001800142bb(0x180022250,param_1);
  return param_1;
}

