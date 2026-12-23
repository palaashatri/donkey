// requested: pretty_print_size
// resolved: pretty_print_size @ 1003d2400


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

longlong pretty_print_size(char *param_1,longlong param_2,ulonglong param_3)

{
  char cVar1;
  code *pcVar2;
  int iVar3;
  longlong lVar4;
  char *pcVar5;
  char *pcVar6;
  
                    /* 0x3d2400  1299  pretty_print_size */
  if (param_3 < 10000) {
    iVar3 = qsnprintf(param_1,param_2,&UNK_10198f768,param_3);
    return (longlong)iVar3;
  }
  if (param_3 < 0x18fcc) {
    iVar3 = qsnprintf(param_1,param_2,&UNK_1019c9010,(double)param_3 * _UNK_1019c9098);
    return (longlong)iVar3;
  }
  if (param_3 < 0xfa000) {
    iVar3 = qsnprintf(param_1,param_2,&UNK_1019c9018,param_3 >> 10);
    return (longlong)iVar3;
  }
  if (param_3 < 0x9feb85) {
    iVar3 = qsnprintf(param_1,param_2,&UNK_1019c9020,(double)param_3 * _UNK_1019c9090);
    return (longlong)iVar3;
  }
  if (param_3 < 0x63f3333) {
    iVar3 = qsnprintf(param_1,param_2,&UNK_1019c9028,(double)param_3 * _UNK_1019c9090);
    return (longlong)iVar3;
  }
  if (param_3 < 0x3e800000) {
    iVar3 = qsnprintf(param_1,param_2,&UNK_1019c9030,param_3 >> 0x14);
    return (longlong)iVar3;
  }
  if (param_3 < 0x27fae147a) {
    iVar3 = qsnprintf(param_1,param_2,&UNK_1019c9038,(double)param_3 * _UNK_1019c9088);
    return (longlong)iVar3;
  }
  if (param_3 < 0x18fccccccc) {
    iVar3 = qsnprintf(param_1,param_2,&UNK_1019c9040,(double)param_3 * _UNK_1019c9088);
    return (longlong)iVar3;
  }
  if (param_3 < 0xfa00000000) {
    iVar3 = qsnprintf(param_1,param_2,&UNK_1019c9048,param_3 >> 0x1e);
    return (longlong)iVar3;
  }
  if (param_3 < 0x9feb851eb85) {
    iVar3 = qsnprintf(param_1,param_2,&UNK_1019c9050,(double)param_3 * _UNK_1019c9080);
    return (longlong)iVar3;
  }
  if (param_3 < 0x63f333333333) {
    iVar3 = qsnprintf(param_1,param_2,&UNK_1019c9058,(double)param_3 * _UNK_1019c9080);
    return (longlong)iVar3;
  }
  if (param_3 < 0x3e80000000000) {
    iVar3 = qsnprintf(param_1,param_2,&UNK_1019c9060,param_3 >> 0x28);
    return (longlong)iVar3;
  }
  if (param_1 + param_2 <= param_1) {
    if (under_debugger == '\0') {
      interr(0x208);
      pcVar2 = (code *)swi(3);
      lVar4 = (*pcVar2)();
      return lVar4;
    }
    pcVar2 = (code *)swi(3);
    lVar4 = (*pcVar2)();
    return lVar4;
  }
  pcVar6 = "infty";
  pcVar5 = param_1;
  if (param_1 != param_1 + param_2 + -1) {
    do {
      cVar1 = *pcVar6;
      pcVar6 = pcVar6 + 1;
      *pcVar5 = cVar1;
      if (cVar1 == '\0') goto code_r0x0001003d2732;
      pcVar5 = pcVar5 + 1;
    } while (pcVar5 != pcVar5 + param_2 + -1);
  }
  *pcVar5 = '\0';
code_r0x0001003d2732:
  return (longlong)pcVar5 - (longlong)param_1;
}

