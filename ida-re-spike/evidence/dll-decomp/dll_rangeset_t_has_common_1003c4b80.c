// requested: rangeset_t_has_common
// resolved: rangeset_t_has_common @ 1003c4b80


ulonglong rangeset_t_has_common(longlong *param_1,ulonglong *param_2,char param_3)

{
  ulonglong *puVar1;
  ulonglong *puVar2;
  
                    /* 0x3c4b80  1478  rangeset_t_has_common */
  puVar1 = (ulonglong *)*param_1;
  puVar2 = puVar1 + param_1[1] * 2;
  if (puVar1 != puVar2) {
    do {
      if (*param_2 < puVar1[1]) {
        if ((*puVar1 < param_2[1]) &&
           ((param_3 == '\0' || ((*puVar1 <= *param_2 && (param_2[1] <= puVar1[1])))))) {
          return CONCAT71((int7)((ulonglong)puVar1 >> 8),1);
        }
        break;
      }
      puVar1 = puVar1 + 2;
    } while (puVar1 != puVar2);
  }
  return (ulonglong)puVar1 & 0xffffffffffffff00;
}

