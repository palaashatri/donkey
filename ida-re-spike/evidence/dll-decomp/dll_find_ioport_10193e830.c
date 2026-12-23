// requested: find_ioport
// resolved: find_ioport @ 10193e830


longlong * find_ioport(longlong *param_1,longlong param_2)

{
  longlong *plVar1;
  int iVar2;
  
                    /* 0x193e830  454  find_ioport */
  iVar2 = 0;
  if (param_1[1] != 0) {
    plVar1 = (longlong *)*param_1;
    do {
      if (*plVar1 == param_2) {
        return (longlong *)*param_1 + (longlong)iVar2 * 0xb;
      }
      iVar2 = iVar2 + 1;
      plVar1 = plVar1 + 0xb;
    } while ((ulonglong)(longlong)iVar2 < (ulonglong)param_1[1]);
  }
  return (longlong *)0x0;
}

