// requested: tag_remove
// resolved: tag_remove @ 10009ffe0


longlong tag_remove(longlong *param_1,char *param_2)

{
  char cVar1;
  longlong lVar2;
  longlong lVar3;
  int iVar4;
  longlong lVar5;
  ulonglong uVar6;
  char *pcVar7;
  char *pcStackX_8;
  longlong lStack_38;
  longlong lStack_30;
  longlong lStack_28;
  
                    /* 0x9ffe0  1763  tag_remove */
  if ((param_1 == (longlong *)0x0) || (param_2 == (char *)0x0)) {
    return -1;
  }
  lStack_38 = 0;
  lStack_30 = 0;
  lStack_28 = 0;
  lVar5 = func_0x0001015f0e20(param_2);
  if (lVar5 + 1 != 0) {
    lStack_38 = qvector_reserve(&lStack_38,0,lVar5 + 1,1);
  }
code_r0x0001000a0048:
  do {
    pcStackX_8 = param_2;
    while( true ) {
      while( true ) {
        pcVar7 = pcStackX_8;
        cVar1 = *pcStackX_8;
        if (cVar1 == '\0') goto code_r0x0001000a01c7;
        if (cVar1 == '\x01') {
          if (pcStackX_8[1] != '(') goto code_r0x0001000a01aa;
          uVar6 = 0;
          goto code_r0x0001000a0165;
        }
        if (cVar1 == '\x02') {
          uVar6 = 0;
          param_2 = pcStackX_8;
          goto code_r0x0001000a0140;
        }
        if (cVar1 != '\x03') break;
        cVar1 = pcStackX_8[1];
        pcVar7 = pcStackX_8 + 1;
        if (cVar1 == '\0') goto code_r0x0001000a01c7;
        pcStackX_8 = pcStackX_8 + 2;
        lVar5 = lStack_30 + -1;
        if (lStack_30 == 0) {
          lVar5 = 0;
        }
        FUN_10002ca00(&lStack_38,lVar5 + 2);
        *(char *)(lVar5 + lStack_38) = cVar1;
        *(undefined1 *)(lVar5 + 1 + lStack_38) = 0;
      }
      if (cVar1 == '\x04') break;
      iVar4 = get_utf8_char(&pcStackX_8);
      if (iVar4 == -1) {
        pcStackX_8 = pcStackX_8 + 1;
      }
      if (pcVar7 < pcStackX_8) {
        do {
          cVar1 = *pcVar7;
          pcVar7 = pcVar7 + 1;
          lVar5 = lStack_30 + -1;
          if (lStack_30 == 0) {
            lVar5 = 0;
          }
          FUN_10002ca00(&lStack_38,lVar5 + 2);
          *(char *)(lVar5 + lStack_38) = cVar1;
          *(undefined1 *)(lVar5 + 1 + lStack_38) = 0;
        } while (pcVar7 < pcStackX_8);
      }
    }
    param_2 = pcStackX_8 + 1;
  } while( true );
  while( true ) {
    if (pcStackX_8[2] == '\0') {
      uVar6 = uVar6 + 2;
      pcStackX_8 = pcStackX_8 + 2;
      break;
    }
    if (pcStackX_8[3] == '\0') {
      uVar6 = uVar6 + 3;
      pcStackX_8 = pcStackX_8 + 3;
      break;
    }
    pcStackX_8 = pcStackX_8 + 4;
    uVar6 = uVar6 + 4;
    if (0xf < uVar6) break;
code_r0x0001000a0165:
    if (*pcStackX_8 == '\0') goto code_r0x0001000a01c7;
    if (pcStackX_8[1] == '\0') {
      uVar6 = uVar6 + 1;
      pcStackX_8 = pcStackX_8 + 1;
      break;
    }
  }
  if (uVar6 != 0x10) goto code_r0x0001000a01c7;
code_r0x0001000a01aa:
  uVar6 = 0;
  param_2 = pcStackX_8;
  do {
    pcVar7 = pcStackX_8;
    if (*param_2 == '\0') goto code_r0x0001000a01c7;
    uVar6 = uVar6 + 1;
    param_2 = param_2 + 1;
  } while (uVar6 < 2);
  goto joined_r0x0001000a01c1;
  while( true ) {
    uVar6 = uVar6 + 1;
    param_2 = param_2 + 1;
    if (1 < uVar6) break;
code_r0x0001000a0140:
    if (*param_2 == '\0') goto code_r0x0001000a01c7;
  }
joined_r0x0001000a01c1:
  pcVar7 = pcStackX_8;
  if (uVar6 != 2) {
code_r0x0001000a01c7:
    pcStackX_8 = pcVar7;
    lVar2 = *param_1;
    lVar3 = param_1[2];
    *param_1 = lStack_38;
    param_1[1] = lStack_30;
    param_1[2] = lStack_28;
    lVar5 = lStack_30 + -1;
    if (lStack_30 == 0) {
      lVar5 = 0;
    }
    if (lVar2 != 0) {
      lStack_30 = 0;
      lStack_38 = lVar2;
      lStack_28 = lVar3;
      qfree(lVar2);
    }
    return lVar5;
  }
  goto code_r0x0001000a0048;
}

