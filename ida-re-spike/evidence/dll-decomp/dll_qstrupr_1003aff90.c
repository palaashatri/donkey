// requested: qstrupr
// resolved: qstrupr @ 1003aff90


char * qstrupr(char *param_1)

{
  char *pcVar1;
  char cVar2;
  
                    /* 0x3aff90  1443  qstrupr */
  if (param_1 == (char *)0x0) {
    return (char *)0x0;
  }
  cVar2 = *param_1;
  pcVar1 = param_1;
  while (cVar2 != '\0') {
    cVar2 = func_0x0001015f0e26(cVar2);
    *pcVar1 = cVar2;
    pcVar1 = pcVar1 + 1;
    cVar2 = *pcVar1;
  }
  return param_1;
}

