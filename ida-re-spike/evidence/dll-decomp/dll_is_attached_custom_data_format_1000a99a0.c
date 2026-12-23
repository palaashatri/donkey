// requested: is_attached_custom_data_format
// resolved: is_attached_custom_data_format @ 1000a99a0


ulonglong is_attached_custom_data_format(int param_1,int param_2)

{
  int *piVar1;
  ulonglong *puVar2;
  ulonglong uVar3;
  int *piVar4;
  longlong lVar5;
  ulonglong uVar6;
  bool bVar7;
  
                    /* 0xa99a0  976  is_attached_custom_data_format */
  uVar6 = (ulonglong)param_1;
  puVar2 = *(ulonglong **)(uRam0000000101fddb40 + 0x5f0);
  uVar3 = uRam0000000101fddb40;
  if (param_1 != 0) {
    if ((param_1 < 1) || (puVar2[1] <= uVar6)) goto code_r0x0001000a99d4;
    uVar3 = *puVar2;
    if (*(longlong *)(uVar3 + uVar6 * 0x30) == 0) goto code_r0x0001000a99d4;
  }
  if ((((0 < param_2) && ((ulonglong)(longlong)param_2 < puVar2[0xb])) &&
      (uVar3 = puVar2[10], *(longlong *)(uVar3 + (longlong)param_2 * 0x10) != 0)) &&
     ((param_1 != 0 || (puVar2[1] != 0)))) {
    lVar5 = uVar6 * 0x30 + *puVar2;
    piVar4 = *(int **)(lVar5 + 0x18);
    piVar1 = piVar4 + *(longlong *)(lVar5 + 0x20);
    bVar7 = piVar4 == piVar1;
    if (!bVar7) {
      do {
        if (param_2 == *piVar4) break;
        piVar4 = piVar4 + 1;
      } while (piVar4 != piVar1);
      bVar7 = piVar4 == piVar1;
    }
    return CONCAT71((int7)((ulonglong)piVar4 >> 8),!bVar7);
  }
code_r0x0001000a99d4:
  return uVar3 & 0xffffffffffffff00;
}

