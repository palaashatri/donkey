// requested: vqmakepath
// resolved: vqmakepath @ 1003b5530


char * vqmakepath(char *param_1,longlong param_2,char *param_3,longlong param_4)

{
  char *pcVar1;
  code *pcVar2;
  bool bVar3;
  char *pcVar4;
  
                    /* 0x3b5530  1881  vqmakepath */
  if (param_2 < 0) {
    if (under_debugger == '\0') {
      interr(0x4c9);
      pcVar2 = (code *)swi(3);
      pcVar4 = (char *)(*pcVar2)();
      return pcVar4;
    }
    pcVar2 = (code *)swi(3);
    pcVar4 = (char *)(*pcVar2)();
    return pcVar4;
  }
  if (param_1 != (char *)0x0) {
    bVar3 = false;
    pcVar1 = param_1 + param_2;
    pcVar4 = param_1;
    if (param_3 != (char *)0x0) {
      param_4 = param_4 + -8;
      do {
        if (pcVar4 != param_3) {
          qustrncpy(pcVar4,param_3,(longlong)pcVar1 - (longlong)pcVar4);
        }
        pcVar4 = (char *)func_0x0001015f0dd2(pcVar4,0);
        while (param_1 < pcVar4) {
          if ((pcVar4[-1] != '/') && (pcVar4[-1] != '\\')) break;
          bVar3 = true;
          pcVar4 = pcVar4 + -1;
        }
        param_3 = *(char **)(param_4 + 8);
        param_4 = param_4 + 8;
        if (param_3 == (char *)0x0) {
          if (((!bVar3) || (pcVar4 != param_1 + 2)) || (pcVar4[-1] != ':')) break;
          if (pcVar4 < pcVar1) {
            *pcVar4 = '\\';
            pcVar4 = pcVar4 + 1;
            if (pcVar4 < pcVar1) goto code_r0x0001003b5646;
            pcVar4 = pcVar1 + -1;
            *pcVar4 = '\0';
            break;
          }
DAT_1003b567b:
          if (under_debugger == '\0') {
            interr(0x206);
            pcVar2 = (code *)swi(3);
            pcVar4 = (char *)(*pcVar2)();
            return pcVar4;
          }
          pcVar2 = (code *)swi(3);
          pcVar4 = (char *)(*pcVar2)();
          return pcVar4;
        }
        for (; (*param_3 == '/' || (*param_3 == '\\')); param_3 = param_3 + 1) {
        }
        if (pcVar1 <= pcVar4) goto DAT_1003b567b;
        *pcVar4 = '\\';
        pcVar4 = pcVar4 + 1;
        if (pcVar1 <= pcVar4) {
          pcVar4 = pcVar1 + -1;
          *pcVar4 = '\0';
        }
      } while( true );
    }
    if (pcVar1 <= pcVar4) {
      if (under_debugger == '\0') {
        interr(0x207);
        pcVar2 = (code *)swi(3);
        pcVar4 = (char *)(*pcVar2)();
        return pcVar4;
      }
      pcVar2 = (code *)swi(3);
      pcVar4 = (char *)(*pcVar2)();
      return pcVar4;
    }
code_r0x0001003b5646:
    *pcVar4 = '\0';
  }
  return param_1;
}

