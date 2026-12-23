// requested: qthread_same
// resolved: qthread_same @ 1003ba910


bool qthread_same(longlong param_1)

{
  int iVar1;
  
                    /* 0x3ba910  1450  qthread_same */
  if (param_1 == 0) {
    return false;
  }
  iVar1 = GetCurrentThreadId();
  return *(int *)(param_1 + 8) == iVar1;
}

