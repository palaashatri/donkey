// requested: detach_custom_data_format
// resolved: detach_custom_data_format @ 1000a96a0


undefined8 detach_custom_data_format(int param_1,int param_2)

{
  int *piVar1;
  longlong *plVar2;
  int *piVar3;
  int *piVar4;
  longlong lVar5;
  ulonglong uVar6;
  
                    /* 0xa96a0  331  detach_custom_data_format */
  uVar6 = (ulonglong)param_1;
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x5f0);
  if (((param_1 != 0) &&
      (((param_1 < 1 || ((ulonglong)plVar2[1] <= uVar6)) ||
       (*(longlong *)(*plVar2 + uVar6 * 0x30) == 0)))) ||
     ((((param_2 < 1 || ((ulonglong)plVar2[0xb] <= (ulonglong)(longlong)param_2)) ||
       (*(longlong *)(plVar2[10] + (longlong)param_2 * 0x10) == 0)) ||
      ((param_1 == 0 && (plVar2[1] == 0)))))) {
    return 0;
  }
  lVar5 = uVar6 * 0x30 + *plVar2;
  piVar1 = *(int **)(lVar5 + 0x18) + *(longlong *)(lVar5 + 0x20);
  piVar4 = *(int **)(lVar5 + 0x18);
  do {
    piVar3 = piVar4;
    if (piVar3 == piVar1) {
      return 0;
    }
    piVar4 = piVar3 + 1;
  } while (param_2 != *piVar3);
  func_0x0001015f0dc6(piVar3,piVar3 + 1,((longlong)piVar1 - (longlong)piVar3 >> 2) * 4 + -4);
  *(longlong *)(lVar5 + 0x20) = *(longlong *)(lVar5 + 0x20) + -1;
  return 1;
}

