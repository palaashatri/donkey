// requested: get_dbctx_id
// resolved: get_dbctx_id @ 10009f3f0


longlong get_dbctx_id(void)

{
  undefined8 uVar1;
  int iVar2;
  
                    /* 0x9f3f0  562  get_dbctx_id */
  uVar1 = uRam0000000101fddb50;
  qmutex_lock(uRam0000000101fddb50);
  if (lRam0000000101fddb40 == 0) {
    iVar2 = -1;
  }
  else {
    iVar2 = *(int *)(lRam0000000101fddb40 + 0x58);
  }
  qmutex_unlock(uVar1);
  return (longlong)iVar2;
}

