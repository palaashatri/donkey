// requested: 0x180228f30
// resolved: FUN_180228f30 @ 180228f30


void FUN_180228f30(undefined8 param_1,longlong *param_2,undefined8 param_3,undefined8 param_4)

{
  undefined8 uVar1;
  undefined8 uStackX_10;
  longlong *plStackX_18;
  undefined8 uStackX_20;
  
  uVar1 = 0;
  if (param_2 != (longlong *)0x0) {
    uVar1 = 1;
    (**(code **)(*param_2 + 8))(param_2);
  }
  func_0x0001802bc381(uRam000000018034bf34);
  uStackX_10 = uVar1;
  plStackX_18 = param_2;
  uStackX_20 = param_4;
  (**(code **)callui_exref)(0x17,&UNK_1802e8430,&uStackX_10);
  return;
}

