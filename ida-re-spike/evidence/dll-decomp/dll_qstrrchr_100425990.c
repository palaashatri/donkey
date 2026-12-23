// requested: qstrrchr
// resolved: qstrrchr @ 100425990


short * qstrrchr(short *param_1,short param_2)

{
  short sVar1;
  short *psVar2;
  
                    /* 0x425990  1441  qstrrchr */
  sVar1 = *param_1;
  psVar2 = param_1;
  while (sVar1 != 0) {
    psVar2 = psVar2 + 1;
    sVar1 = *psVar2;
  }
  if (param_2 != 0) {
    do {
      if (psVar2 == param_1) {
        return (short *)0x0;
      }
      psVar2 = psVar2 + -1;
    } while (*psVar2 != param_2);
  }
  return psVar2;
}

