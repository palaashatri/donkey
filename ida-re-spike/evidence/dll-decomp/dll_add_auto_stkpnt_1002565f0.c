// requested: add_auto_stkpnt
// resolved: add_auto_stkpnt @ 1002565f0


bool add_auto_stkpnt(longlong param_1,undefined8 param_2,undefined8 param_3)

{
  undefined8 uVar1;
  char cVar2;
  ulonglong uVar3;
  
                    /* 0x2565f0  5  add_auto_stkpnt */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  if ((param_1 == 0) || (uVar3 = func_0x00010007c440(param_2), (uVar3 & 2) != 0)) {
    return false;
  }
  cVar2 = FUN_10024f7e0(uVar1,param_1,param_2,param_3);
  return cVar2 != '\0';
}

