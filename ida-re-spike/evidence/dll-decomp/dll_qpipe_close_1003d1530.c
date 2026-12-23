// requested: qpipe_close
// resolved: qpipe_close @ 1003d1530


undefined8 qpipe_close(void)

{
  int iVar1;
  undefined8 uVar2;
  
                    /* 0x3d1530  1403  qpipe_close */
  iVar1 = CloseHandle();
  if (iVar1 == 0) {
                    /* WARNING: Could not recover jumptable at 0x0001003d1542. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar2 = GetLastError();
    return uVar2;
  }
  return 0;
}

