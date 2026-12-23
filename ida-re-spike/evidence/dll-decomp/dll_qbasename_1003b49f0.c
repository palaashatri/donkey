// requested: qbasename
// resolved: qbasename @ 1003b49f0


char * qbasename(char *param_1)

{
  char cVar1;
  char *pcVar2;
  char *pcVar3;
  
                    /* 0x3b49f0  1338  qbasename */
  if ((param_1 != (char *)0x0) && (cVar1 = *param_1, cVar1 != '\0')) {
    pcVar3 = (char *)0x0;
    pcVar2 = param_1;
    do {
      if ((cVar1 == '/') || (cVar1 == '\\')) {
        pcVar3 = pcVar2;
      }
      cVar1 = pcVar2[1];
      pcVar2 = pcVar2 + 1;
    } while (cVar1 != '\0');
    if (pcVar3 != (char *)0x0) {
      return pcVar3 + 1;
    }
    if (param_1[1] == ':') {
      param_1 = param_1 + 2;
    }
  }
  return param_1;
}

