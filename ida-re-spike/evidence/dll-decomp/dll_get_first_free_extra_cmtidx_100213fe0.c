// requested: get_first_free_extra_cmtidx
// resolved: get_first_free_extra_cmtidx @ 100213fe0


int get_first_free_extra_cmtidx(undefined8 param_1,int param_2)

{
  undefined8 uVar1;
  undefined8 uVar2;
  longlong lVar3;
  int iVar4;
  
                    /* 0x213fe0  615  get_first_free_extra_cmtidx */
  iVar4 = 1000;
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  if (999 < param_2) {
    iVar4 = 3000;
    if (param_2 < 2000) {
      iVar4 = 2000;
    }
    if (iVar4 <= param_2) {
      return param_2;
    }
  }
  do {
    uVar2 = FUN_10006ac40(uVar1,param_1);
    lVar3 = netnode_qsupstr(uVar2,0,(longlong)param_2,0x53);
    if (lVar3 < 0) {
      return param_2;
    }
    param_2 = param_2 + 1;
  } while (param_2 < iVar4);
  return param_2;
}

