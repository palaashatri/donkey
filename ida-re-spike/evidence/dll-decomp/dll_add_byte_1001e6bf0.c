// requested: add_byte
// resolved: add_byte @ 1001e6bf0


bool add_byte(undefined8 param_1,uint param_2)

{
  undefined8 uVar1;
  int iVar2;
  longlong alStackX_18 [2];
  
                    /* 0x1e6bf0  7  add_byte */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  FUN_10006f6a0(uVar1,alStackX_18,param_1);
  iVar2 = FUN_10007a960(uVar1,param_1,(ulonglong)param_2 + alStackX_18[0],3);
  return iVar2 != 0;
}

