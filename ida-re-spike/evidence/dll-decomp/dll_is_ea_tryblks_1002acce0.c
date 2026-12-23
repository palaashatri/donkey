// requested: is_ea_tryblks
// resolved: is_ea_tryblks @ 1002acce0


ulonglong is_ea_tryblks(undefined8 param_1,undefined4 param_2)

{
  ulonglong uVar1;
  undefined8 uStack_38;
  longlong lStack_30;
  undefined8 uStack_28;
  undefined8 uStack_20;
  undefined8 uStack_18;
  undefined4 uStack_10;
  
                    /* 0x2acce0  995  is_ea_tryblks */
  uStack_38 = 0;
  lStack_30 = 0;
  uStack_28 = 0;
  uStack_20 = 0;
  uStack_18 = 0;
  uStack_10 = 0xffffffff;
  uVar1 = FUN_1002aa690(uRam0000000101fddb40,&uStack_38,param_1,param_2,0);
  if (lStack_30 == 0) {
    return uVar1;
  }
  uStack_28 = 0;
  func_0x0001003afc60();
  return uVar1 & 0xff;
}

