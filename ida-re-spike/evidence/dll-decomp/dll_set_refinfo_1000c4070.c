// requested: set_refinfo
// resolved: set_refinfo @ 1000c4070


void set_refinfo(undefined8 param_1,undefined4 param_2,byte param_3,undefined8 param_4,
                undefined8 param_5,undefined8 param_6)

{
  undefined8 uStack_28;
  undefined8 uStack_20;
  undefined8 uStack_18;
  uint uStack_10;
  
                    /* 0xc4070  1672  set_refinfo */
  uStack_10 = (uint)param_3;
  uStack_20 = param_5;
  uStack_18 = param_6;
  uStack_28 = param_4;
  FUN_1000c37e0(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_1,param_2,&uStack_28);
  return;
}

