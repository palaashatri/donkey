// requested: rangeset_t_has_common2
// resolved: rangeset_t_has_common2 @ 1003c4be0


ulonglong rangeset_t_has_common2(longlong *param_1,ulonglong *param_2)

{
  ulonglong *puVar1;
  ulonglong *puVar2;
  ulonglong *puVar3;
  ulonglong uVar4;
  ulonglong *puVar5;
  ulonglong *puVar6;
  
                    /* 0x3c4be0  1479  rangeset_t_has_common2 */
  if ((param_1[1] == 0) || (puVar1 = param_2 + 1, *puVar1 == 0)) {
code_r0x0001003c4c74:
    return (ulonglong)param_2 & 0xffffffffffffff00;
  }
  puVar3 = (ulonglong *)*param_2;
  param_2 = puVar3;
  puVar6 = (ulonglong *)*param_1;
  do {
    uVar4 = *param_2;
    if (uVar4 < puVar6[1]) {
      if (*puVar6 < param_2[1]) {
        return CONCAT71((int7)((ulonglong)param_2 >> 8),1);
      }
      if (puVar6[1] <= uVar4) goto code_r0x0001003c4c2a;
    }
    else {
code_r0x0001003c4c2a:
      puVar5 = puVar6;
      do {
        puVar6 = puVar5 + 2;
        if (puVar6 == (ulonglong *)*param_1 + param_1[1] * 2) goto code_r0x0001003c4c74;
        puVar2 = puVar5 + 3;
        puVar5 = puVar6;
      } while (*puVar2 <= uVar4);
    }
    if (param_2[1] <= *puVar6) {
      puVar5 = param_2;
      do {
        param_2 = puVar5 + 2;
        if (param_2 == puVar3 + *puVar1 * 2) goto code_r0x0001003c4c74;
        puVar2 = puVar5 + 3;
        puVar5 = param_2;
      } while (*puVar2 <= *puVar6);
    }
  } while( true );
}

