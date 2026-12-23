// requested: find_nearest_rvi
// resolved: find_nearest_rvi @ 1016039e0


undefined8 find_nearest_rvi(undefined8 param_1,undefined8 param_2,undefined8 param_3)

{
  undefined8 uVar1;
  
                    /* 0x16039e0  457  find_nearest_rvi */
  if (*(longlong *)(lRam0000000101fddb40 + 0x120) == 0) {
    return 0xffffffff;
  }
  uVar1 = FUN_101600410(*(longlong *)(lRam0000000101fddb40 + 0x120),param_1,param_2,param_3,10);
  return uVar1;
}

