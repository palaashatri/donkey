// requested: extract_name
// resolved: extract_name @ 100097270


longlong extract_name(longlong *param_1,char *param_2,int param_3)

{
  char *pcVar1;
  char cVar2;
  ulonglong uVar3;
  longlong lVar4;
  uint uVar5;
  ulonglong uVar6;
  int aiStackX_10 [4];
  char *pcStackX_20;
  char *apcStack_38 [2];
  
                    /* 0x97270  427  extract_name */
  uVar6 = (ulonglong)param_3;
  if ((param_2 == (char *)0x0) || (param_3 < 0)) {
    return -1;
  }
  uVar3 = qustrlen(param_2);
  lVar4 = lRam0000000101fddb40;
  if (uVar3 <= uVar6) {
    if (*param_1 != 0) {
      param_1[1] = 0;
      func_0x0001003afc60();
      *param_1 = 0;
      param_1[2] = 0;
    }
    return 0;
  }
  pcStackX_20 = param_2;
  skip_utf8(&pcStackX_20,uVar6);
  if ((*pcStackX_20 == '#') && ((*(uint *)(lVar4 + 0x410) & 0x3000) != 0x1000)) {
    pcStackX_20 = pcStackX_20 + 1;
    uVar6 = (ulonglong)(param_3 + 1);
  }
  apcStack_38[0] = pcStackX_20;
  aiStackX_10[0] = get_utf8_char(apcStack_38);
  if ((aiStackX_10[0] != -1) &&
     (cVar2 = func_0x000100091630(lVar4 + 0x410,aiStackX_10[0]), cVar2 != '\0')) {
    uVar5 = (uint)uVar6;
    while( true ) {
      if (((int)uVar5 < 1) || (pcStackX_20 <= param_2)) goto code_r0x000100097399;
      apcStack_38[0] = pcStackX_20;
      cVar2 = prev_utf8_char(aiStackX_10,&pcStackX_20,param_2);
      if (cVar2 == '\0') goto code_r0x000100097399;
      if ((aiStackX_10[0] == -1) || (cVar2 = func_0x000100091630(lVar4 + 0x410), cVar2 == '\0'))
      break;
      uVar5 = (int)uVar6 - 1;
      uVar6 = (ulonglong)uVar5;
    }
    pcStackX_20 = apcStack_38[0];
  }
code_r0x000100097399:
  pcVar1 = pcStackX_20;
  uVar5 = (uint)uVar6;
  do {
    if (uVar3 <= (ulonglong)(longlong)(int)uVar5) {
code_r0x000100097401:
      param_1[1] = 0;
      FUN_10002b430(param_1,pcVar1,(longlong)pcStackX_20 - (longlong)pcVar1);
      uVar6 = param_1[1] - 1;
      uVar3 = uVar6;
      if (param_1[1] == 0) {
        uVar3 = 0;
      }
      if ((uVar3 != 0) && (lVar4 = *param_1, *(char *)((uVar3 - 1) + lVar4) == ':')) {
        if ((longlong)uVar6 < 2) {
          if (lVar4 != 0) {
            param_1[1] = 0;
            func_0x0001003afc60(lVar4);
            *param_1 = 0;
            param_1[2] = 0;
            lVar4 = param_1[1] + -1;
            if (param_1[1] == 0) {
              lVar4 = 0;
            }
            return lVar4;
          }
        }
        else {
          if ((ulonglong)param_1[2] < uVar6) {
            lVar4 = qvector_reserve(param_1,lVar4,uVar6,1);
            *param_1 = lVar4;
          }
          param_1[1] = uVar6;
          *(undefined1 *)(lVar4 + -1 + uVar6) = 0;
        }
      }
      lVar4 = param_1[1] + -1;
      if (param_1[1] == 0) {
        lVar4 = 0;
      }
      return lVar4;
    }
    apcStack_38[0] = pcStackX_20;
    aiStackX_10[0] = get_utf8_char(&pcStackX_20);
    if ((aiStackX_10[0] == -1) ||
       (cVar2 = func_0x000100091630(lVar4 + 0x410,aiStackX_10[0]), cVar2 == '\0')) {
      pcStackX_20 = apcStack_38[0];
      goto code_r0x000100097401;
    }
    uVar5 = (int)uVar6 + 1;
    uVar6 = (ulonglong)uVar5;
  } while( true );
}

