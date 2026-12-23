// requested: 0x180002bd0
// resolved: FUN_180002bd0 @ 180002bd0


undefined8 * FUN_180002bd0(undefined8 *param_1)

{
  ulonglong uVar1;
  char cVar2;
  undefined8 uVar3;
  longlong lVar4;
  undefined *puVar5;
  undefined *puStack_68;
  ulonglong uStack_60;
  ulonglong uStack_58;
  undefined *puStack_50;
  longlong lStack_48;
  undefined8 uStack_40;
  
  uVar3 = func_0x000180015d1b();
  param_1[1] = uVar3;
  uVar3 = func_0x000180015d21();
  param_1[2] = uVar3;
  uVar3 = func_0x000180015d27();
  param_1[3] = uVar3;
  param_1[4] = 0;
  param_1[5] = 0;
  param_1[6] = 0;
  param_1[7] = 0;
  param_1[8] = 0;
  param_1[9] = 0;
  param_1[10] = 0;
  param_1[0xb] = 0;
  param_1[0xc] = 0;
  *param_1 = &UNK_18001aa00;
  param_1[0xd] = 0xffffffffffffffff;
  param_1[0xe] = 0;
  param_1[0xf] = 0;
  param_1[0x10] = 0;
  param_1[0x11] = 0;
  param_1[0x12] = 0;
  param_1[0x13] = 0;
  param_1[0x14] = 0;
  param_1[0x16] = 0;
  param_1[0x15] = &UNK_18001a9d0;
  param_1[0x17] = param_1;
  param_1[0x19] = 0;
  param_1[0x18] = &UNK_18001a9e0;
  param_1[0x1a] = param_1;
  param_1[0x1c] = 0;
  param_1[0x1b] = &UNK_18001a9f0;
  param_1[0x1d] = param_1;
  *(undefined4 *)(param_1 + 0x1e) = 0;
  *(undefined2 *)((longlong)param_1 + 0xf4) = 0;
  *(undefined1 *)((longlong)param_1 + 0xf6) = 0;
  param_1[0x1f] = 0;
  param_1[0x20] = 0;
  func_0x00018001707c(param_1 + 0x21,0,0xb0);
  param_1[0x37] = 0;
  param_1[0x38] = 0;
  lVar4 = FUN_180015f48(0xa0);
  *(longlong *)lVar4 = lVar4;
  *(longlong *)(lVar4 + 8) = lVar4;
  *(longlong *)(lVar4 + 0x10) = lVar4;
  *(undefined2 *)(lVar4 + 0x18) = 0x101;
  param_1[0x37] = lVar4;
  param_1[0x39] = 0;
  param_1[0x3a] = 0;
  lVar4 = FUN_180015f48(0x88);
  *(longlong *)lVar4 = lVar4;
  *(longlong *)(lVar4 + 8) = lVar4;
  *(longlong *)(lVar4 + 0x10) = lVar4;
  *(undefined2 *)(lVar4 + 0x18) = 0x101;
  param_1[0x39] = lVar4;
  param_1[0x3b] = 0;
  param_1[0x3c] = 0;
  param_1[0x3d] = 0;
  func_0x000180015c31(param_1 + 0xd,&UNK_18001c188,0,1);
  FUN_180010450(param_1);
  puStack_68 = (undefined *)0x0;
  uStack_60 = 0;
  uStack_58 = 0;
  uVar1 = param_1[0xf];
  if (uVar1 != 0) {
    puStack_68 = (undefined *)func_0x000180015c13(uVar1);
    uStack_58 = uVar1;
    func_0x000180017070(puStack_68,param_1[0xe],uVar1);
    uStack_60 = uVar1;
  }
  if (uStack_60 < 2) {
    uVar3 = func_0x000180015e17(0);
    func_0x000180015c01(0x180022640,0x104,uVar3,&UNK_18001abd8,0);
    lVar4 = func_0x0001800170a0(0x180022640);
    if (lVar4 == 0) {
      uStack_60 = 0;
    }
    else {
      uVar1 = lVar4 + 1;
      if (uStack_58 < uVar1) {
        puStack_68 = (undefined *)func_0x000180015c19(&puStack_68,puStack_68,uVar1,1);
      }
      uStack_60 = uVar1;
      func_0x000180017076(puStack_68,0x180022640,lVar4);
      puStack_68[lVar4] = 0;
    }
  }
  puStack_50 = (undefined *)0x0;
  lStack_48 = 0;
  uStack_40 = 0;
  puVar5 = &UNK_18001c544;
  if (uStack_60 != 0) {
    puVar5 = puStack_68;
  }
  cVar2 = FUN_180013090(param_1 + 0x11,puVar5,&puStack_50);
  if (cVar2 == '\0') {
    puVar5 = &UNK_18001c544;
    if (lStack_48 != 0) {
      puVar5 = puStack_50;
    }
    FUN_180012f00(&UNK_18001c518,puVar5);
  }
  func_0x000180015d0f(1,param_1 + 0x15,param_1,0);
  func_0x000180015d0f(0,param_1 + 0x18,param_1,0);
  func_0x000180015d0f(3,param_1 + 0x1b,param_1,0);
  func_0x000180015d2d(0x180022620,param_1);
  if (puStack_50 != (undefined *)0x0) {
    lStack_48 = 0;
    func_0x000180015be9();
    puStack_50 = (undefined *)0x0;
    uStack_40 = 0;
  }
  if (puStack_68 != (undefined *)0x0) {
    uStack_60 = 0;
    func_0x000180015be9();
  }
  return param_1;
}

