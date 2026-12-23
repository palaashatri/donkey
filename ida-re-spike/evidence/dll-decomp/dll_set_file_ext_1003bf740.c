// requested: set_file_ext
// resolved: set_file_ext @ 1003bf740


longlong set_file_ext(longlong param_1,longlong param_2,longlong param_3,char *param_4)

{
  char *pcVar1;
  char cVar2;
  code *pcVar3;
  char *pcVar4;
  char *pcVar5;
  char *pcVar6;
  longlong lVar7;
  
                    /* 0x3bf740  1626  set_file_ext */
  if (param_2 < 0) {
    if (under_debugger == '\0') {
      interr(0x4c9);
      pcVar3 = (code *)swi(3);
      lVar7 = (*pcVar3)();
      return lVar7;
    }
    pcVar3 = (code *)swi(3);
    lVar7 = (*pcVar3)();
    return lVar7;
  }
  if (param_1 == 0) {
    return 0;
  }
  pcVar1 = (char *)(param_1 + param_2);
  if (param_1 != param_3) {
    qstrncpy(param_1,param_3,param_2);
  }
  pcVar4 = (char *)qbasename(param_1);
  pcVar5 = (char *)func_0x0001015f0dd2(pcVar4,0);
  for (pcVar6 = pcVar5; pcVar4 < pcVar6; pcVar6 = pcVar6 + -1) {
    if (*pcVar6 == '.') goto DAT_1003bf812;
  }
  if (pcVar6 == pcVar4) {
    if (pcVar1 <= pcVar5) {
      if (under_debugger == '\0') {
        interr(0x206);
        pcVar3 = (code *)swi(3);
        lVar7 = (*pcVar3)();
        return lVar7;
      }
      pcVar3 = (code *)swi(3);
      lVar7 = (*pcVar3)();
      return lVar7;
    }
    pcVar6 = pcVar5 + 1;
    *pcVar5 = '.';
    if (pcVar6 < pcVar1) {
      pcVar4 = param_4 + 1;
      if (*param_4 != '.') {
        pcVar4 = param_4;
      }
      goto code_r0x0001003bf7d9;
    }
    pcVar6 = pcVar1 + -1;
    *pcVar6 = '\0';
  }
  else {
DAT_1003bf812:
    pcVar6 = pcVar6 + 1;
  }
  pcVar4 = param_4 + 1;
  if (*param_4 != '.') {
    pcVar4 = param_4;
  }
  if (pcVar1 <= pcVar6) {
    if (under_debugger == '\0') {
      interr(0x208);
      pcVar3 = (code *)swi(3);
      lVar7 = (*pcVar3)();
      return lVar7;
    }
    pcVar3 = (code *)swi(3);
    lVar7 = (*pcVar3)();
    return lVar7;
  }
code_r0x0001003bf7d9:
  while( true ) {
    if (pcVar6 == pcVar1 + -1) {
      *pcVar6 = '\0';
      return param_1;
    }
    cVar2 = *pcVar4;
    pcVar4 = pcVar4 + 1;
    *pcVar6 = cVar2;
    if (cVar2 == '\0') break;
    pcVar6 = pcVar6 + 1;
  }
  return param_1;
}

