// requested: set_debug_names
// resolved: set_debug_names @ 1000985b0


int set_debug_names(undefined8 *param_1,longlong param_2,int param_3)

{
  int iVar1;
  char cVar2;
  int iVar3;
  longlong lVar4;
  
                    /* 0x985b0  1618  set_debug_names */
  iVar3 = 0;
  lVar4 = (longlong)param_3;
  if (0 < param_3) {
    param_2 = param_2 - (longlong)param_1;
    do {
      cVar2 = FUN_1000943d0(*(undefined8 *)(lRam0000000101fddb40 + 0x668),*param_1,
                            *(undefined8 *)((longlong)param_1 + param_2));
      param_1 = param_1 + 1;
      iVar1 = iVar3 + 1;
      if (cVar2 == '\0') {
        iVar1 = iVar3;
      }
      iVar3 = iVar1;
      lVar4 = lVar4 + -1;
    } while (lVar4 != 0);
  }
  return iVar3;
}

