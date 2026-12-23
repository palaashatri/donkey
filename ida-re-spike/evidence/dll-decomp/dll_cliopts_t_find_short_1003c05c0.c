// requested: cliopts_t_find_short
// resolved: cliopts_t_find_short @ 1003c05c0


char * cliopts_t_find_short(undefined8 *param_1,char param_2)

{
  ulonglong uVar1;
  char *pcVar2;
  
                    /* 0x3c05c0  181  cliopts_t_find_short */
  uVar1 = 0;
  if (param_1[1] != 0) {
    pcVar2 = (char *)*param_1;
    do {
      if (*pcVar2 == param_2) {
        return (char *)*param_1 + uVar1 * 0x28;
      }
      uVar1 = uVar1 + 1;
      pcVar2 = pcVar2 + 0x28;
    } while (uVar1 < (ulonglong)param_1[1]);
  }
  return (char *)0x0;
}

