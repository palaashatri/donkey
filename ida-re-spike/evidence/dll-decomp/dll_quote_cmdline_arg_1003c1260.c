// requested: quote_cmdline_arg
// resolved: quote_cmdline_arg @ 1003c1260


undefined8 quote_cmdline_arg(longlong *param_1)

{
  char *pcVar1;
  ulonglong uVar2;
  char cVar3;
  longlong lVar4;
  longlong lVar5;
  undefined8 uVar6;
  char *pcVar7;
  longlong lStack_38;
  ulonglong uStack_30;
  ulonglong uStack_28;
  
                    /* 0x3c1260  1459  quote_cmdline_arg */
  pcVar7 = "";
  if (param_1[1] != 0) {
    pcVar7 = (char *)*param_1;
  }
  if ((*pcVar7 == '\0') || (lVar5 = strpbrk(pcVar7,&UNK_1019c8670), lVar5 != 0)) {
code_r0x0001003c12ce:
    lStack_38 = 0;
    uStack_30 = 0;
    uStack_28 = 0;
    lVar5 = param_1[1] + 1;
    if (param_1[1] == 0) {
      lVar5 = 2;
    }
    if (lVar5 != 0) {
      lStack_38 = qvector_reserve(&lStack_38,0,lVar5,1);
    }
    lVar5 = uStack_30 + -1;
    if (uStack_30 == 0) {
      lVar5 = 0;
    }
    uVar2 = lVar5 + 2;
    if (uStack_28 < uVar2) {
      lStack_38 = qvector_reserve(&lStack_38,lStack_38,uVar2,1);
    }
    *(undefined1 *)(lStack_38 + lVar5) = 0x22;
    *(undefined1 *)(lStack_38 + 1 + lVar5) = 0;
    cVar3 = *pcVar7;
    uStack_30 = uVar2;
    while (cVar3 != '\0') {
      if (cVar3 == '\"') {
        lVar5 = uStack_30 - 1;
        if (uStack_30 == 0) {
          lVar5 = 0;
        }
        uVar2 = lVar5 + 2;
        if (uStack_28 < uVar2) {
          lStack_38 = qvector_reserve(&lStack_38,lStack_38,uVar2,1);
        }
        *(undefined1 *)(lVar5 + lStack_38) = 0x5c;
        *(undefined1 *)(lVar5 + 1 + lStack_38) = 0;
        uStack_30 = uVar2;
      }
      cVar3 = *pcVar7;
      pcVar7 = pcVar7 + 1;
      lVar5 = uStack_30 - 1;
      if (uStack_30 == 0) {
        lVar5 = 0;
      }
      uVar2 = lVar5 + 2;
      if (uStack_28 < uVar2) {
        lStack_38 = qvector_reserve(&lStack_38,lStack_38,uVar2,1);
      }
      *(char *)(lVar5 + lStack_38) = cVar3;
      *(undefined1 *)(lVar5 + 1 + lStack_38) = 0;
      uStack_30 = uVar2;
      cVar3 = *pcVar7;
    }
    lVar5 = uStack_30 - 1;
    if (uStack_30 == 0) {
      lVar5 = 0;
    }
    uVar2 = lVar5 + 2;
    if (uStack_28 < uVar2) {
      lStack_38 = qvector_reserve(&lStack_38,lStack_38,uVar2,1);
    }
    *(undefined1 *)(lVar5 + lStack_38) = 0x22;
    *(undefined1 *)(lVar5 + 1 + lStack_38) = 0;
    lVar5 = *param_1;
    lVar4 = param_1[2];
    *param_1 = lStack_38;
    param_1[1] = uVar2;
    param_1[2] = uStack_28;
    if (lVar5 != 0) {
      uStack_30 = 0;
      lStack_38 = lVar5;
      uStack_28 = lVar4;
      qfree();
    }
    uVar6 = 1;
  }
  else {
    cVar3 = *pcVar7;
    pcVar1 = pcVar7;
    while (cVar3 != '\0') {
      pcVar1 = pcVar1 + 1;
      if (cVar3 == '\"') goto code_r0x0001003c12ce;
      cVar3 = *pcVar1;
    }
    uVar6 = 0;
  }
  return uVar6;
}

