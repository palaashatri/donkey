// requested: extend_sign
// resolved: extend_sign @ 1003b78e0


ulonglong extend_sign(ulonglong param_1,int param_2,char param_3)

{
  code *pcVar1;
  ulonglong uVar2;
  ulonglong uVar3;
  
                    /* 0x3b78e0  419  extend_sign */
  if (param_2 < 1) {
    if (under_debugger == '\0') {
      interr(0x458);
      pcVar1 = (code *)swi(3);
      uVar2 = (*pcVar1)();
      return uVar2;
    }
    pcVar1 = (code *)swi(3);
    uVar2 = (*pcVar1)();
    return uVar2;
  }
  if (param_2 < 8) {
    uVar3 = 1L << ((char)param_2 * '\b' - 1U & 0x3f);
    uVar2 = uVar3 * 2 - 1;
    if ((param_3 != '\0') && ((param_1 & uVar3) != 0)) {
      return param_1 | ~uVar2;
    }
    param_1 = param_1 & uVar2;
  }
  return param_1;
}

