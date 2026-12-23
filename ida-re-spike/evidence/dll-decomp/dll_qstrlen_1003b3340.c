// requested: qstrlen
// resolved: qstrlen @ 1003b3340


longlong qstrlen(short *param_1)

{
  short sVar1;
  short *psVar2;
  
                    /* 0x3b3340  1436  qstrlen */
  sVar1 = *param_1;
  psVar2 = param_1;
  while (sVar1 != 0) {
    psVar2 = psVar2 + 1;
    sVar1 = *psVar2;
  }
  return (longlong)psVar2 - (longlong)param_1 >> 1;
}

