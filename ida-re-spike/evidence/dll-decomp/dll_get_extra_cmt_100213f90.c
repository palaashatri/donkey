// requested: get_extra_cmt
// resolved: get_extra_cmt @ 100213f90


void get_extra_cmt(undefined8 param_1,undefined8 param_2,int param_3)

{
  undefined8 uVar1;
  
                    /* 0x213f90  599  get_extra_cmt */
  uVar1 = FUN_10006ac40(*(undefined8 *)(lRam0000000101fddb40 + 0x668));
  FUN_1003678f0(*(undefined8 *)(lRam0000000101fddb40 + 0x6a8),uVar1,param_1,(longlong)param_3,0x53);
  return;
}

