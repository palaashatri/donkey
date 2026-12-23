// requested: calc_def_align
// resolved: calc_def_align @ 10007b630


int calc_def_align(undefined8 param_1,int param_2,int param_3)

{
  char cVar1;
  longlong lVar2;
  int iVar3;
  
                    /* 0x7b630  126  calc_def_align */
  lVar2 = FUN_10013ab00(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x538,param_1);
  if (((lVar2 != 0) && (cVar1 = *(char *)(lVar2 + 0x2b), cVar1 != '\0')) && (1 < param_3)) {
    iVar3 = 2;
    if (param_2 != 1) {
      iVar3 = param_2;
    }
    param_2 = iVar3;
    if (2 < param_3) {
      if ((cVar1 == '\x02') && (iVar3 < 3)) {
        iVar3 = iVar3 + 1;
      }
      if ((param_3 < 4) || (4 < iVar3)) {
        return iVar3;
      }
      param_2 = 4;
      if (4 < param_3) {
        iVar3 = 4;
        if (cVar1 == '\x02') {
          iVar3 = 5;
        }
        return iVar3;
      }
    }
  }
  return param_2;
}

