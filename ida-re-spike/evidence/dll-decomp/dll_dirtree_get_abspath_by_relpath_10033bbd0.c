// requested: dirtree_get_abspath_by_relpath
// resolved: dirtree_get_abspath_by_relpath @ 10033bbd0


undefined1 dirtree_get_abspath_by_relpath(undefined8 param_1,undefined8 param_2,char *param_3)

{
  undefined8 uVar1;
  char *pcVar2;
  longlong lVar3;
  char *apcStackX_18 [2];
  longlong alStack_28 [4];
  
                    /* 0x33bbd0  346  dirtree_get_abspath_by_relpath */
  apcStackX_18[0] = param_3;
  lVar3 = FUN_1003394f0(param_2,apcStackX_18);
  if (lVar3 == -1) {
    return 0;
  }
  if (lVar3 != 0) {
    uVar1 = FUN_100336f30(param_2,alStack_28,lVar3,0);
    FUN_10004c400(param_1,uVar1);
    if (alStack_28[0] != 0) {
      alStack_28[1] = 0;
      func_0x0001003afc60();
    }
  }
  pcVar2 = apcStackX_18[0];
  if (*apcStackX_18[0] != '/') {
    FUN_10002e830(param_1,0x2f);
  }
  uVar1 = func_0x0001015f0e20(pcVar2);
  FUN_10002b430(param_1,pcVar2,uVar1);
  return 1;
}

