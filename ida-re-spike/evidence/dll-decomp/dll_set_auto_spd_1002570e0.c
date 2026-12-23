// requested: set_auto_spd
// resolved: set_auto_spd @ 1002570e0


ulonglong set_auto_spd(longlong param_1,undefined8 param_2,longlong param_3)

{
  undefined8 uVar1;
  ulonglong uVar2;
  longlong lVar3;
  longlong lVar4;
  
                    /* 0x2570e0  1605  set_auto_spd */
  uVar1 = *(undefined8 *)(uRam0000000101fddb40 + 0x668);
  uVar2 = uRam0000000101fddb40;
  if ((param_1 == 0) || (uVar2 = get_aflags(param_2), (uVar2 & 2) != 0)) {
    uVar2 = uVar2 & 0xffffffffffffff00;
  }
  else {
    uVar2 = FUN_100253340(uVar1,param_1,param_2);
    if (uVar2 == 0) {
      lVar4 = 0;
    }
    else {
      lVar4 = *(longlong *)(uVar2 + 8);
    }
    if (lVar4 == param_3) {
      uVar2 = uVar2 & 0xffffffffffffff00;
    }
    else {
      lVar3 = FUN_1002532d0(uVar1,param_1,param_2);
      uVar2 = FUN_10024f7e0(uVar1,param_1,param_2,lVar3 + (param_3 - lVar4));
    }
  }
  return uVar2;
}

