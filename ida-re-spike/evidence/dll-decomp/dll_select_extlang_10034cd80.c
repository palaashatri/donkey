// requested: select_extlang
// resolved: select_extlang @ 10034cd80


undefined8 select_extlang(longlong param_1)

{
  undefined8 uVar1;
  longlong lVar2;
  undefined8 uVar3;
  ulonglong uVar4;
  
                    /* 0x34cd80  1595  select_extlang */
  uVar1 = uRam0000000101fe5ad0;
  qmutex_lock(uRam0000000101fe5ad0);
  uVar3 = 0;
  lVar2 = 0x101f6cd00;
  if (param_1 != 0) {
    lVar2 = param_1;
  }
  uVar4 = 0;
  if (uRam0000000101fe5ae0 != 0) {
    do {
      if (*(longlong *)(lRam0000000101fe5ad8 + uVar4 * 8) == lVar2) break;
      uVar4 = uVar4 + 1;
    } while (uVar4 < uRam0000000101fe5ae0);
  }
  if (uVar4 != uRam0000000101fe5ae0) {
    if (uRam0000000101fe5af0 != uVar4) {
      uRam0000000101fe5af0 = uVar4;
      func_0x0001000a3360(2);
    }
    uVar3 = 1;
  }
  qmutex_unlock(uVar1);
  return uVar3;
}

