// requested: strarray
// resolved: strarray @ 1003bf660


undefined * strarray(int *param_1,ulonglong param_2,int param_3)

{
  ulonglong uVar1;
  int *piVar2;
  
                    /* 0x3bf660  1750  strarray */
  if ((param_1 != (int *)0x0) && (0 < (longlong)param_2)) {
    uVar1 = 0;
    if (param_2 != 0) {
      piVar2 = param_1;
      do {
        if (*piVar2 == param_3) {
          return *(undefined **)(param_1 + uVar1 * 4 + 2);
        }
        uVar1 = uVar1 + 1;
        piVar2 = piVar2 + 4;
      } while (uVar1 < param_2);
    }
    if (param_1[param_2 * 4 + -4] == 0) {
      return *(undefined **)(param_1 + param_2 * 4 + -2);
    }
  }
  return &UNK_10198f3cf;
}

