// requested: remove_extlang
// resolved: remove_extlang @ 10034cc50


undefined8 remove_extlang(longlong param_1)

{
  code *pcVar1;
  undefined8 uVar2;
  undefined8 uVar3;
  undefined8 uVar4;
  ulonglong uVar5;
  ulonglong uVar6;
  
                    /* 0x34cc50  1560  remove_extlang */
  uVar3 = uRam0000000101fe5ad0;
  qmutex_lock(uRam0000000101fe5ad0);
  uVar2 = uRam0000000101fe5ad0;
  uVar4 = 0;
  uVar5 = 0;
  if (uRam0000000101fe5ae0 != 0) {
    do {
      if (*(longlong *)(lRam0000000101fe5ad8 + uVar5 * 8) == param_1) {
        if (uVar5 < uRam0000000101fe5ae0) {
          if (uVar5 != uRam0000000101fe5af0) goto code_r0x00010034cd25;
          qmutex_lock(uRam0000000101fe5ad0);
          uVar6 = 0;
          if (uRam0000000101fe5ae0 != 0) goto code_r0x00010034cce7;
          goto code_r0x00010034ccf5;
        }
        break;
      }
      uVar5 = uVar5 + 1;
    } while (uVar5 < uRam0000000101fe5ae0);
  }
  goto code_r0x00010034cd4e;
  while (uVar6 = uVar6 + 1, uVar6 < uRam0000000101fe5ae0) {
code_r0x00010034cce7:
    if (*(longlong *)(lRam0000000101fe5ad8 + uVar6 * 8) == 0x101f6cd00) break;
  }
code_r0x00010034ccf5:
  if ((uVar6 != uRam0000000101fe5ae0) && (uRam0000000101fe5af0 != uVar6)) {
    uRam0000000101fe5af0 = uVar6;
    func_0x0001000a3360(2);
  }
  qmutex_unlock(uVar2);
code_r0x00010034cd25:
  if ((*(int *)(param_1 + 0xc) != 0) && (cRam0000000101fe60f8 == '\0')) {
    if (under_debugger == '\0') {
      interr(0x5a2);
      pcVar1 = (code *)swi(3);
      uVar3 = (*pcVar1)();
      return uVar3;
    }
    pcVar1 = (code *)swi(3);
    uVar3 = (*pcVar1)();
    return uVar3;
  }
  *(undefined8 *)(lRam0000000101fe5ad8 + uVar5 * 8) = 0;
  func_0x0001000a3360(1,param_1,uVar5 & 0xffffffff);
  uVar4 = 1;
code_r0x00010034cd4e:
  qmutex_unlock(uVar3);
  return uVar4;
}

