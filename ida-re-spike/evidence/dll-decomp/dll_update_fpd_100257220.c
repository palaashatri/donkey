// requested: update_fpd
// resolved: update_fpd @ 100257220


undefined8 update_fpd(longlong param_1,undefined8 param_2)

{
  undefined8 uVar1;
  char cVar2;
  
                    /* 0x257220  1837  update_fpd */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  if ((param_1 != 0) && ((*(uint *)(param_1 + 0x10) >> 0xf & 1) == 0)) {
    *(undefined8 *)(param_1 + 0x38) = param_2;
    cVar2 = FUN_1002220a0(uVar1,param_1,0);
    if (cVar2 != '\0') {
      FUN_10021f940(uVar1,param_1,0,0xffffffffffffffff,0);
      return 1;
    }
  }
  return 0;
}

