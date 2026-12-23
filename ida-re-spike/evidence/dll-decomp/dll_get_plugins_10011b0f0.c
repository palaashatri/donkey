// requested: get_plugins
// resolved: get_plugins @ 10011b0f0


longlong get_plugins(void)

{
  char cVar1;
  longlong lVar2;
  
                    /* 0x11b0f0  743  get_plugins */
  cVar1 = func_0x00010009ef90();
  if (((cVar1 == '\0') || (*(longlong *)(lRam0000000101fddb40 + 0x6b0) == 0)) ||
     (lVar2 = *(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x6b0) + 8), lVar2 == 0)) {
    if (lRam0000000101fddc40 != 0) {
      qmutex_lock();
    }
    lVar2 = lRam0000000101fddc48;
    if (plRam0000000101fddc50 != (longlong *)0x0) {
      lVar2 = *plRam0000000101fddc50;
    }
    if (lRam0000000101fddc40 != 0) {
      qmutex_unlock();
    }
  }
  return lVar2;
}

