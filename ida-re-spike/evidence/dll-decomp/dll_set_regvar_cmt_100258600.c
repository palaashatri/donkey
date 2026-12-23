// requested: set_regvar_cmt
// resolved: set_regvar_cmt @ 100258600


undefined8 set_regvar_cmt(longlong param_1,longlong param_2,char *param_3)

{
  undefined8 uVar1;
  int iVar2;
  undefined8 uVar3;
  bool bVar4;
  
                    /* 0x258600  1675  set_regvar_cmt */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  if (((param_1 == 0) || ((*(uint *)(param_1 + 0x10) >> 0xf & 1) != 0)) || (param_2 == 0)) {
    return 0xffffffff;
  }
  if (*(longlong *)(param_2 + 0x20) == 0) {
    bVar4 = param_3 == (char *)0x0;
  }
  else {
    if (param_3 == (char *)0x0) goto code_r0x000100258661;
    iVar2 = func_0x0001015f0e32(*(undefined8 *)(param_2 + 0x20),param_3);
    bVar4 = iVar2 == 0;
  }
  if (bVar4) {
    return 0;
  }
code_r0x000100258661:
  qfree(*(undefined8 *)(param_2 + 0x20));
  if ((param_3 == (char *)0x0) || (*param_3 == '\0')) {
    uVar3 = 0;
  }
  else {
    uVar3 = qstrdup(param_3);
  }
  *(undefined8 *)(param_2 + 0x20) = uVar3;
  FUN_100258070(uVar1,param_1,1);
  return 0;
}

