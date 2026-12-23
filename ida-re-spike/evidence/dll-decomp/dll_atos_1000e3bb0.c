// requested: atos
// resolved: atos @ 1000e3bb0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined8 atos(undefined8 *param_1,char *param_2)

{
  int iVar1;
  undefined8 uVar2;
  longlong lVar3;
  int aiStackX_10 [2];
  undefined8 auStackX_18 [2];
  
                    /* 0xe3bb0  67  atos */
  lVar3 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  if ((param_2 == (char *)0x0) || (*param_2 == '\0')) {
    *param_1 = 0xffffffffffffffff;
    return 0;
  }
  iVar1 = FUN_100229fa0(lVar3);
  if ((iVar1 < *(int *)(*(longlong *)(lVar3 + 0x10) + 0x44)) ||
     (*(int *)(*(longlong *)(lVar3 + 0x10) + 0x48) < iVar1)) {
    lVar3 = FUN_100080a00(lVar3,param_2,0);
    if (lVar3 == 0) {
      iVar1 = qsscanf(param_2,&UNK_101997060,param_1,aiStackX_10);
      if (iVar1 == 1) {
        lVar3 = func_0x0001015f0e20(param_2);
        if (aiStackX_10[0] == lVar3) {
          return 1;
        }
      }
      return 0;
    }
    uVar2 = *(undefined8 *)(lVar3 + 0x30);
  }
  else {
    (*_callui)(0xb,auStackX_18);
    uVar2 = FUN_100107900(lVar3,auStackX_18[0],iVar1,0);
  }
  *param_1 = uVar2;
  return 2;
}

