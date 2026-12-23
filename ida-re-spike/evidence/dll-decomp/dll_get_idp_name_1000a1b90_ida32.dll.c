// requested: get_idp_name
// resolved: get_idp_name @ 1000a1b90


char * get_idp_name(char *param_1,undefined8 param_2)

{
  char cVar1;
  undefined8 uVar2;
  char *pcVar3;
  
                    /* 0xa1b90  659  get_idp_name */
  if (*(longlong *)(*(longlong *)(**(longlong **)(lRam0000000101fc2c48 + 0x5a8) + 0x518) + 0x28) ==
      0) {
    return (char *)0x0;
  }
  uVar2 = func_0x0001003a59d0();
  qstrncpy(param_1,uVar2,param_2);
  pcVar3 = (char *)func_0x0001015e16a8(param_1,0x2e);
  if ((((pcVar3 != (char *)0x0) && (*pcVar3 = '\0', param_1 + 2 < pcVar3)) && (pcVar3[-2] == '3'))
     && (pcVar3[-1] == '2')) {
    pcVar3[-2] = '\0';
  }
  if (param_1 == (char *)0x0) {
    return (char *)0x0;
  }
  cVar1 = *param_1;
  pcVar3 = param_1;
  while (cVar1 != '\0') {
    cVar1 = func_0x0001015e16fc(cVar1);
    *pcVar3 = cVar1;
    pcVar3 = pcVar3 + 1;
    cVar1 = *pcVar3;
  }
  return param_1;
}

