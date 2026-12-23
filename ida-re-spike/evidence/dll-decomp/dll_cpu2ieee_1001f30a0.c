// requested: cpu2ieee
// resolved: cpu2ieee @ 1001f30a0


void cpu2ieee(undefined8 param_1,undefined8 param_2,int param_3)

{
  short sVar1;
  int iVar2;
  
                    /* 0x1f30a0  210  cpu2ieee */
  sVar1 = (short)(param_3 / 2) + -1;
  iVar2 = FUN_10004bce0(0x4b,param_2,param_1,sVar1);
  if (iVar2 == 0) {
    ieee_realcvt(param_2,param_1,sVar1);
  }
  return;
}

