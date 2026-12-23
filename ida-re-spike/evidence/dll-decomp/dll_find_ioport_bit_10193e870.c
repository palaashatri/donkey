// requested: find_ioport_bit
// resolved: find_ioport_bit @ 10193e870


longlong find_ioport_bit(longlong *param_1,longlong param_2,ulonglong param_3)

{
  longlong *plVar1;
  longlong lVar2;
  int iVar3;
  longlong lVar4;
  
                    /* 0x193e870  455  find_ioport_bit */
  iVar3 = 0;
  if (param_1[1] != 0) {
    plVar1 = (longlong *)*param_1;
    do {
      if (*plVar1 == param_2) {
        plVar1 = (longlong *)*param_1 + (longlong)iVar3 * 0xb;
        if (plVar1 == (longlong *)0x0) {
          return 0;
        }
        if ((ulonglong)plVar1[8] <= param_3) {
          return 0;
        }
        lVar2 = plVar1[7] + param_3 * 0x30;
        lVar4 = 0;
        if (1 < *(ulonglong *)(lVar2 + 8)) {
          lVar4 = lVar2;
        }
        return lVar4;
      }
      iVar3 = iVar3 + 1;
      plVar1 = plVar1 + 0xb;
    } while ((ulonglong)(longlong)iVar3 < (ulonglong)param_1[1]);
  }
  return 0;
}

