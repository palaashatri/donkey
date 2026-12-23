// requested: user2qstr
// resolved: user2qstr @ 100425fe0


void user2qstr(longlong *param_1,undefined8 *param_2)

{
  ulonglong uVar1;
  char cVar2;
  longlong lVar3;
  longlong lVar4;
  char *pcVar5;
  char *pcStackX_8;
  
                    /* 0x425fe0  1844  user2qstr */
  param_1[1] = 0;
  if ((ulonglong)param_1[2] < (ulonglong)param_2[1]) {
    lVar3 = qvector_reserve(param_1,*param_1,param_2[1],1);
    *param_1 = lVar3;
  }
  pcStackX_8 = "";
  lVar3 = param_2[1] + -1;
  if (param_2[1] == 0) {
    lVar3 = 0;
  }
  else {
    pcStackX_8 = (char *)*param_2;
  }
  pcVar5 = pcStackX_8 + lVar3;
  while (pcStackX_8 != pcVar5) {
    cVar2 = *pcStackX_8;
    pcStackX_8 = pcStackX_8 + 1;
    if (cVar2 == '\\') {
      cVar2 = back_char(&pcStackX_8);
    }
    lVar3 = param_1[1] + -1;
    if (param_1[1] == 0) {
      lVar3 = 0;
    }
    uVar1 = lVar3 + 2;
    if ((ulonglong)param_1[2] < uVar1) {
      lVar4 = qvector_reserve(param_1,*param_1,uVar1,1);
      *param_1 = lVar4;
    }
    param_1[1] = uVar1;
    *(char *)(lVar3 + *param_1) = cVar2;
    *(undefined1 *)(*param_1 + 1 + lVar3) = 0;
  }
  return;
}

