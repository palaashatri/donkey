// requested: qstrchr
// resolved: qstrchr @ 1004258e0


short * qstrchr(short *param_1,short param_2)

{
  short sVar1;
  
                    /* 0x4258e0  1430  qstrchr */
  sVar1 = *param_1;
  while( true ) {
    if (sVar1 == param_2) {
      return param_1;
    }
    if (sVar1 == 0) break;
    sVar1 = param_1[1];
    param_1 = param_1 + 1;
  }
  return (short *)0x0;
}

