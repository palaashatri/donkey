// requested: ieee2cpu
// resolved: ieee2cpu @ 1001f3140


void ieee2cpu(undefined8 param_1,undefined8 param_2,int param_3)

{
  short sVar1;
  int iVar2;
  
                    /* 0x1f3140  937  ieee2cpu */
  sVar1 = (short)(param_3 / 2) + 7;
  iVar2 = FUN_10004bce0(0x4b,param_1,param_2,sVar1);
  if (iVar2 == 0) {
    ieee_realcvt(param_1,param_2,sVar1);
  }
  return;
}

