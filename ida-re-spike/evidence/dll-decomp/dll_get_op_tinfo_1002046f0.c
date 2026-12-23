// requested: get_op_tinfo
// resolved: get_op_tinfo @ 1002046f0


undefined8 get_op_tinfo(longlong param_1,ulonglong param_2,int param_3)

{
  char cVar1;
  longlong *plVar2;
  longlong *plVar3;
  bool bVar4;
  longlong *plVar5;
  longlong *plVar6;
  
                    /* 0x2046f0  728  get_op_tinfo */
  plVar2 = *(longlong **)
            (*(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x6f8) + 0x18);
  plVar3 = (longlong *)plVar2[1];
  cVar1 = *(char *)((longlong)plVar3 + 0x19);
  plVar6 = plVar2;
  while (cVar1 == '\0') {
    if (((ulonglong)plVar3[4] < param_2) || ((plVar3[4] == param_2 && ((int)plVar3[5] < param_3))))
    {
      bVar4 = true;
    }
    else {
      bVar4 = false;
      plVar6 = plVar3;
    }
    plVar5 = plVar3 + 2;
    if (!bVar4) {
      plVar5 = plVar3;
    }
    plVar3 = (longlong *)*plVar5;
    cVar1 = *(char *)((longlong)plVar3 + 0x19);
  }
  if ((((*(char *)((longlong)plVar6 + 0x19) != '\0') || (param_2 < (ulonglong)plVar6[4])) ||
      ((param_2 == plVar6[4] && (param_3 < (int)plVar6[5])))) || (plVar6 == plVar2)) {
    return 0;
  }
  if (param_1 != 0) {
    copy_tinfo_t(param_1,plVar6 + 6);
  }
  return 1;
}

