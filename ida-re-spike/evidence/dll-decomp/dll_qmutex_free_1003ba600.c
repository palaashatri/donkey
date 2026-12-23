// requested: qmutex_free
// resolved: qmutex_free @ 1003ba600


undefined1 qmutex_free(longlong param_1)

{
                    /* 0x3ba600  1398  qmutex_free */
  if (param_1 == 0) {
    return 0;
  }
  DeleteCriticalSection();
  func_0x0001015ef9d4(param_1,0x28);
  return 1;
}

