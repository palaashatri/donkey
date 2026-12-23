// requested: get_dbctx_qty
// resolved: get_dbctx_qty @ 10009f440


undefined8 get_dbctx_qty(void)

{
  undefined8 uVar1;
  undefined8 uVar2;
  
                    /* 0x9f440  563  get_dbctx_qty */
  uVar1 = uRam0000000101fddb50;
  qmutex_lock(uRam0000000101fddb50);
  uVar2 = uRam0000000101fddb60;
  qmutex_unlock(uVar1);
  return uVar2;
}

