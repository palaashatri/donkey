// requested: get_effective_spd
// resolved: get_effective_spd @ 100256ab0


undefined8 get_effective_spd(undefined8 param_1,undefined8 param_2)

{
  undefined8 uVar1;
  uint uVar2;
  longlong lVar3;
  
                    /* 0x256ab0  582  get_effective_spd */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  uVar2 = get_aflags(param_2);
  if ((uVar2 >> 0x1b & 1) != 0) {
    param_2 = FUN_10006dd90(uVar1,param_2);
  }
  lVar3 = FUN_100253340(uVar1,param_1,param_2);
  if (lVar3 == 0) {
    return 0;
  }
  return *(undefined8 *)(lVar3 + 8);
}

