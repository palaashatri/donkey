// requested: get_current_extlang
// resolved: get_current_extlang @ 10034cae0


longlong get_current_extlang(void)

{
  undefined8 uVar1;
  longlong lVar2;
  
                    /* 0x34cae0  549  get_current_extlang */
  uVar1 = uRam0000000101fe5ad0;
  qmutex_lock(uRam0000000101fe5ad0);
  if (uRam0000000101fe5af0 < uRam0000000101fe5ae0) {
    lVar2 = *(longlong *)(lRam0000000101fe5ad8 + uRam0000000101fe5af0 * 8);
    if (lVar2 != 0) {
      *(int *)(lVar2 + 0xc) = *(int *)(lVar2 + 0xc) + 1;
    }
  }
  else {
    lVar2 = 0;
  }
  qmutex_unlock(uVar1);
  return lVar2;
}

