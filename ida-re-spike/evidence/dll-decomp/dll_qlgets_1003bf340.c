// requested: qlgets
// resolved: qlgets @ 1003bf340


char * qlgets(char *param_1,longlong param_2,int *param_3)

{
  code *pcVar1;
  longlong lVar2;
  char *pcVar3;
  char acStackX_10 [8];
  
                    /* 0x3bf340  1386  qlgets */
  if (param_2 < 0) {
    if (under_debugger == '\0') {
      interr(0x4c9);
      pcVar1 = (code *)swi(3);
      pcVar3 = (char *)(*pcVar1)();
      return pcVar3;
    }
    pcVar1 = (code *)swi(3);
    pcVar3 = (char *)(*pcVar1)();
    return pcVar3;
  }
  if ((param_3 != (int *)0x0) && (param_1 != (char *)0x0)) {
    if (*param_3 < 2) {
      pcVar3 = (char *)qfgets(param_1,param_2,*(undefined8 *)(param_3 + 2));
      return pcVar3;
    }
    if (0 < param_2) {
      pcVar3 = param_1;
      if (param_1 < param_1 + param_2 + -1) {
        while( true ) {
          if (*param_3 < 2) {
            lVar2 = qfread(*(undefined8 *)(param_3 + 2),acStackX_10,1);
          }
          else {
            lVar2 = FUN_1003bed90(param_3);
          }
          if (lVar2 != 1) break;
          if (acStackX_10[0] == '\n') {
            if ((param_1 < pcVar3) && (pcVar3[-1] == '\r')) {
              pcVar3 = pcVar3 + -1;
            }
            *pcVar3 = '\n';
            pcVar3[1] = '\0';
            return param_1;
          }
          *pcVar3 = acStackX_10[0];
          pcVar3 = pcVar3 + 1;
          if (param_1 + param_2 + -1 <= pcVar3) {
            *pcVar3 = '\0';
            return param_1;
          }
        }
        if (pcVar3 == param_1) {
          return (char *)0x0;
        }
      }
      *pcVar3 = '\0';
      return param_1;
    }
  }
  return (char *)0x0;
}

