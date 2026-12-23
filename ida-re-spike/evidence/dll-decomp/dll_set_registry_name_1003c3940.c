// requested: set_registry_name
// resolved: set_registry_name @ 1003c3940


undefined8 set_registry_name(char *param_1)

{
  longlong *plVar1;
  int iVar2;
  longlong lVar3;
  undefined8 uVar4;
  longlong *plVar5;
  
                    /* 0x3c3940  1674  set_registry_name */
  if ((((param_1 == (char *)0x0) || (*param_1 == '\0')) ||
      (lVar3 = func_0x0001015f0dd2(param_1,0x2f), lVar3 != 0)) ||
     (lVar3 = func_0x0001015f0dd2(param_1,0x5c), uVar4 = uRam0000000101fe6570, lVar3 != 0)) {
    uVar4 = 0;
  }
  else {
    qmutex_lock(uRam0000000101fe6570);
    plVar1 = plRam0000000101fe6578 + lRam0000000101fe6580;
    for (plVar5 = plRam0000000101fe6578; plVar5 != plVar1; plVar5 = plVar5 + 1) {
      lVar3 = *plVar5;
      iVar2 = func_0x0001015f0e32(lVar3 + 8,param_1);
      if (iVar2 == 0) goto code_r0x0001003c3a05;
    }
    lVar3 = FUN_1015ef998(0x928);
    if (lVar3 == 0) {
      lVar3 = 0;
    }
    else {
      lVar3 = FUN_1003c17c0(lVar3,param_1,0);
    }
code_r0x0001003c3a05:
    lRam0000000101fe6560 = lVar3;
    qmutex_unlock(uVar4);
    uVar4 = 1;
  }
  return uVar4;
}

