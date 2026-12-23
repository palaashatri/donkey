// requested: disable_flags
// resolved: disable_flags @ 10007c1b0


ulonglong disable_flags(undefined8 param_1,undefined8 param_2)

{
  undefined8 *puVar1;
  ulonglong uVar2;
  undefined8 uStack_18;
  undefined8 uStack_10;
  
                    /* 0x7c1b0  371  disable_flags */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  puVar1[100] = 0xffffffffffffffff;
  puVar1[0x7e] = 0;
  puVar1[0xa2] = 0;
  puVar1[0x7d] = 0xffffffffffffffff;
  puVar1[0xa3] = 0xffffffffffffffff;
  puVar1[0xa5] = 0xffffffffffffffff;
  puVar1[0xa4] = 0xffffffffffffffff;
  func_0x00010002c4a0(*puVar1);
  FUN_10006b3f0(puVar1,puVar1 + 0x5d,param_1,param_2,0xa2);
  FUN_100076aa0(puVar1,param_1,param_2);
  uVar2 = FUN_10006aa80(puVar1[99],param_1,param_2);
  if ((int)uVar2 == 0) {
    uStack_18 = param_1;
    uStack_10 = param_2;
    rangeset_t_sub(puVar1 + 0x66,&uStack_18);
    uVar2 = uVar2 & 0xffffffff;
  }
  return uVar2;
}

