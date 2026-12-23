// requested: qstrcmp
// resolved: qstrcmp @ 100425910


void qstrcmp(short *param_1,short *param_2)

{
  short sVar1;
  
                    /* 0x425910  1431  qstrcmp */
  sVar1 = *param_1;
  if (sVar1 == *param_2) {
    do {
      param_1 = param_1 + 1;
      param_2 = param_2 + 1;
      if (sVar1 == 0) {
        return;
      }
      sVar1 = *param_1;
    } while (sVar1 == *param_2);
  }
  return;
}

