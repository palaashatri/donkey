// requested: get_numbered_type_name
// resolved: get_numbered_type_name @ 1002856c0


char * get_numbered_type_name(longlong param_1)

{
  longlong lVar1;
  char *pcVar2;
  
                    /* 0x2856c0  724  get_numbered_type_name */
  if (param_1 == 0) {
    param_1 = *(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 8);
  }
  lVar1 = FUN_10027c2d0(param_1);
  if (lVar1 == 0) {
    return (char *)0x0;
  }
  pcVar2 = (char *)(lVar1 + 4);
  if ((*pcVar2 == '#') && (*(char *)(lVar1 + 5) == '\0')) {
    pcVar2 = (char *)(lVar1 + 5);
  }
  return pcVar2;
}

