// requested: 0x1800028d0
// resolved: FUN_1800028d0 @ 1800028d0


undefined8 * FUN_1800028d0(undefined8 *param_1)

{
  char cVar1;
  undefined8 uVar2;
  longlong lVar3;
  
  uVar2 = func_0x0001800699ca();
  param_1[1] = uVar2;
  uVar2 = func_0x0001800699d0();
  param_1[2] = uVar2;
  uVar2 = func_0x0001800699d6();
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
  param_1[0xe] = 0;
  *param_1 = &UNK_180070138;
  param_1[0xd] = &UNK_180070148;
  param_1[0xf] = 0;
  param_1[0x10] = 0;
  param_1[0x11] = 0;
  FUN_180006310(param_1 + 0xf,&UNK_1800715c0,0xb);
  param_1[0x12] = 0xffffffffffffffff;
  param_1[0x14] = 0x28;
  param_1[0x16] = &UNK_180070ca4;
  param_1[0x17] = &UNK_180070ca4;
  *(undefined4 *)(param_1 + 0x15) = 0x4000000;
  param_1[0x13] = &UNK_1800700c0;
  param_1[0x18] = 0;
  param_1[0x19] = 0;
  param_1[0x1a] = 0;
  param_1[0x1b] = param_1;
  param_1[0x1c] = 0;
  param_1[0x1d] = 0;
  lVar3 = FUN_180069ed8(0x30);
  *(longlong *)lVar3 = lVar3;
  *(longlong *)(lVar3 + 8) = lVar3;
  *(longlong *)(lVar3 + 0x10) = lVar3;
  *(undefined2 *)(lVar3 + 0x18) = 0x101;
  param_1[0x1c] = lVar3;
  param_1[0x1e] = 0;
  param_1[0x1f] = 0;
  param_1[0x20] = 0;
  *(undefined4 *)(param_1 + 0x21) = 0xe003b;
  param_1[0x22] = 0;
  param_1[0x23] = 0;
  param_1[0x24] = 0;
  FUN_180069da0(param_1 + 0x25,0x18,100,&UNK_1800023a0,FUN_180003cb0);
  param_1[0x152] = 0;
  param_1[0x151] = &UNK_180070128;
  param_1[0x153] = param_1;
  param_1[0x154] = 0;
  param_1[0x155] = 0;
  param_1[0x156] = 0;
  param_1[0x157] = 0xffffffffffffffff;
  param_1[0x158] = 0xffffffffffffffff;
  param_1[0x159] = 0;
  *(undefined2 *)(param_1 + 0x15a) = 0;
  cVar1 = (**(code **)callui_exref)(0x449,param_1 + 0x13);
  if (cVar1 != '\0') {
    func_0x0001800699be(0,param_1 + 0x151,param_1,0);
  }
  return param_1;
}

