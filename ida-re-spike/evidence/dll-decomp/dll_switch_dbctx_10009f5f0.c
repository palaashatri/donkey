// requested: switch_dbctx
// resolved: switch_dbctx @ 10009f5f0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

longlong switch_dbctx(ulonglong param_1)

{
  code *pcVar1;
  undefined8 uVar2;
  longlong lVar3;
  
                    /* 0x9f5f0  1758  switch_dbctx */
  uVar2 = uRam0000000101fddb50;
  qmutex_lock(uRam0000000101fddb50);
  if (uRam0000000101fddb60 <= param_1) {
    if (under_debugger == '\0') {
      interr(0x73e);
      pcVar1 = (code *)swi(3);
      lVar3 = (*pcVar1)();
      return lVar3;
    }
    pcVar1 = (code *)swi(3);
    lVar3 = (*pcVar1)();
    return lVar3;
  }
  uRam0000000101fddb48 = 1;
  lVar3 = *(longlong *)(lRam0000000101fddb58 + param_1 * 8);
  if (lVar3 == 0) {
    qmutex_unlock(uVar2);
    return 0;
  }
  if (lRam0000000101fddb40 != lVar3) {
    _dbg = *(undefined8 *)(lVar3 + 0x250);
    lRam0000000101fddb40 = lVar3;
  }
  lVar3 = lRam0000000101fddb40;
  qmutex_unlock(uVar2);
  return lVar3;
}

