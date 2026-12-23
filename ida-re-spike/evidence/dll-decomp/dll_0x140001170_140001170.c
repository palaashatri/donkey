// requested: 0x140001170
// resolved: FUN_140001170 @ 140001170


undefined1 FUN_140001170(undefined8 param_1,undefined8 param_2,undefined8 param_3)

{
  undefined1 uVar1;
  longlong lVar2;
  longlong lStack_28;
  longlong lStack_20;
  undefined8 uStack_18;
  undefined8 uStack_10;
  
  uVar1 = 0;
  lStack_28 = 0;
  lStack_20 = 0;
  uStack_18 = 0;
  uStack_10 = 0;
  lStack_28 = func_0x000140009df9(&lStack_28,0,0x9c,1);
  func_0x00014000b098(lStack_28 + lStack_20,0,0x9c - lStack_20);
  lStack_20 = 0x9c;
  func_0x000140009f07(param_3,0,0);
  lVar2 = func_0x000140009efb(param_3,lStack_28,0x9c);
  if (lVar2 == 0x9c) {
    uVar1 = FUN_1400090a0(&lStack_28,param_1,param_2,0);
  }
  if (lStack_28 != 0) {
    lStack_20 = 0;
    func_0x000140009dd5();
  }
  return uVar1;
}

