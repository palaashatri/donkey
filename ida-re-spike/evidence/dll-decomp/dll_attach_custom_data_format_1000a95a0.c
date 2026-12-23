// requested: attach_custom_data_format
// resolved: attach_custom_data_format @ 1000a95a0


ulonglong attach_custom_data_format(int param_1,int param_2)

{
  longlong *plVar1;
  longlong lVar2;
  int *piVar3;
  int *piVar4;
  ulonglong uVar5;
  longlong lVar6;
  
                    /* 0xa95a0  68  attach_custom_data_format */
  uVar5 = (ulonglong)param_1;
  plVar1 = *(longlong **)(piRam0000000101fddb40 + 0x17c);
  piVar3 = piRam0000000101fddb40;
  if (param_1 != 0) {
    if ((param_1 < 1) || ((ulonglong)plVar1[1] <= uVar5)) goto code_r0x0001000a95e3;
    piVar3 = (int *)*plVar1;
    if (*(longlong *)(piVar3 + uVar5 * 0xc) == 0) goto code_r0x0001000a95e3;
  }
  if (((0 < param_2) && ((ulonglong)(longlong)param_2 < (ulonglong)plVar1[0xb])) &&
     (piVar3 = (int *)plVar1[10], *(longlong *)(piVar3 + (longlong)param_2 * 4) != 0)) {
    if ((param_1 == 0) && (plVar1[1] == 0)) {
      FUN_1000a8d30(plVar1,1);
    }
    lVar6 = *plVar1 + uVar5 * 0x30;
    piVar4 = *(int **)(lVar6 + 0x18);
    piVar3 = piVar4;
    while( true ) {
      if (piVar3 == piVar4 + *(longlong *)(lVar6 + 0x20)) {
        uVar5 = *(longlong *)(lVar6 + 0x20) + 1;
        if (*(ulonglong *)(lVar6 + 0x28) < uVar5) {
          piVar4 = (int *)qvector_reserve(lVar6 + 0x18,piVar4,uVar5,4);
          *(int **)(lVar6 + 0x18) = piVar4;
        }
        lVar2 = *(longlong *)(lVar6 + 0x20);
        piVar4[lVar2] = param_2;
        *(longlong *)(lVar6 + 0x20) = *(longlong *)(lVar6 + 0x20) + 1;
        return CONCAT71((int7)((ulonglong)lVar2 >> 8),1);
      }
      if (param_2 == *piVar3) break;
      piVar3 = piVar3 + 1;
    }
  }
code_r0x0001000a95e3:
  return (ulonglong)piVar3 & 0xffffffffffffff00;
}

