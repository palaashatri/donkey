// requested: qmutex_lock
// resolved: qmutex_lock @ 1003ba640


undefined1 qmutex_lock(longlong param_1)

{
                    /* 0x3ba640  1399  qmutex_lock */
  if (param_1 == 0) {
    return 0;
  }
  EnterCriticalSection();
  return 1;
}

