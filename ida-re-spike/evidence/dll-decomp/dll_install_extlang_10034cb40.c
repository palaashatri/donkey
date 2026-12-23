// requested: install_extlang
// resolved: install_extlang @ 10034cb40


ulonglong install_extlang(longlong param_1)

{
  undefined8 uVar1;
  longlong lVar2;
  ulonglong uVar3;
  ulonglong uVar4;
  
                    /* 0x34cb40  962  install_extlang */
  uVar1 = uRam0000000101fe5ad0;
  if ((param_1 == 0) || (*(int *)(param_1 + 0xc) != 0)) {
    return 0xffffffffffffffff;
  }
  qmutex_lock(uRam0000000101fe5ad0);
  uVar3 = (ulonglong)(int)lRam0000000101fe5ae0;
  uVar4 = 0;
  if (0 < (int)lRam0000000101fe5ae0) {
    lVar2 = 0;
    do {
      if (*(longlong *)(lRam0000000101fe5ad8 + lVar2 * 8) == param_1) {
        uVar4 = 0xffffffffffffffff;
        goto code_r0x00010034cc1a;
      }
      lVar2 = lVar2 + 1;
    } while (lVar2 < (longlong)uVar3);
    do {
      if (*(longlong *)(lRam0000000101fe5ad8 + uVar4 * 8) == 0) goto code_r0x00010034cc08;
      uVar4 = uVar4 + 1;
    } while ((longlong)uVar4 < (longlong)uVar3);
  }
  if (uVar4 == uVar3) {
    if (uRam0000000101fe5ae8 < lRam0000000101fe5ae0 + 1U) {
      lRam0000000101fe5ad8 =
           qvector_reserve(0x101fe5ad8,lRam0000000101fe5ad8,lRam0000000101fe5ae0 + 1U,8);
    }
    lVar2 = lRam0000000101fe5ae0 * 8;
    lRam0000000101fe5ae0 = lRam0000000101fe5ae0 + 1;
    *(longlong *)(lRam0000000101fe5ad8 + lVar2) = param_1;
  }
  else {
code_r0x00010034cc08:
    *(longlong *)(lRam0000000101fe5ad8 + uVar4 * 8) = param_1;
  }
  func_0x0001000a3360(0,param_1,uVar4 & 0xffffffff);
code_r0x00010034cc1a:
  qmutex_unlock(uVar1);
  return uVar4;
}

