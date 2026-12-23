// requested: get_idp_name
// resolved: get_idp_name @ 1000a4eb0


char * get_idp_name(char *param_1,undefined8 param_2)

{
  char *pcVar1;
  char cVar2;
  undefined8 uVar3;
  undefined1 *puVar4;
  
                    /* 0xa4eb0  660  get_idp_name */
  if (*(longlong *)(*(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x5d8) + 0x28) ==
      0) {
    return (char *)0x0;
  }
  uVar3 = func_0x0001003b49f0();
  qstrncpy(param_1,uVar3,param_2);
  puVar4 = (undefined1 *)func_0x0001015f0dd8(param_1,0x2e);
  if (puVar4 != (undefined1 *)0x0) {
    *puVar4 = 0;
  }
  if (param_1 == (char *)0x0) {
    return (char *)0x0;
  }
  cVar2 = *param_1;
  pcVar1 = param_1;
  while (cVar2 != '\0') {
    cVar2 = func_0x0001015f0e2c(cVar2);
    *pcVar1 = cVar2;
    pcVar1 = pcVar1 + 1;
    cVar2 = *pcVar1;
  }
  return param_1;
}

