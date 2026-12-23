// requested: get_spd
// resolved: get_spd @ 100256e20


undefined8 get_spd(undefined8 param_1,undefined8 param_2)

{
  longlong lVar1;
  
                    /* 0x256e20  787  get_spd */
  lVar1 = FUN_100253340(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_1,param_2);
  if (lVar1 == 0) {
    return 0;
  }
  return *(undefined8 *)(lVar1 + 8);
}

