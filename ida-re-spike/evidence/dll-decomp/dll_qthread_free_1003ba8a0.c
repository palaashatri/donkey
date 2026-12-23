// requested: qthread_free
// resolved: qthread_free @ 1003ba8a0


void qthread_free(longlong *param_1)

{
                    /* 0x3ba8a0  1447  qthread_free */
  if (*param_1 != -1) {
    CloseHandle();
  }
                    /* WARNING: Could not recover jumptable at 0x0001015f0e4a. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  free(param_1,0x10);
  return;
}

