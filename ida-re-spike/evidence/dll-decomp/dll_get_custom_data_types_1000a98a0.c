// requested: get_custom_data_types
// resolved: get_custom_data_types @ 1000a98a0


int get_custom_data_types(longlong *param_1,ulonglong param_2,ulonglong param_3)

{
  ulonglong uVar1;
  longlong lVar2;
  int iVar3;
  int iVar4;
  longlong *plVar5;
  longlong *plVar6;
  
                    /* 0xa98a0  557  get_custom_data_types */
  iVar3 = 0;
  if (param_1 != (longlong *)0x0) {
    param_1[1] = 0;
  }
  iVar4 = 0;
  plVar5 = (longlong *)**(longlong **)(lRam0000000101fddb40 + 0x5f0);
  plVar6 = plVar5 + (*(longlong **)(lRam0000000101fddb40 + 0x5f0))[1] * 6;
  for (; plVar5 != plVar6; plVar5 = plVar5 + 6) {
    if (((*plVar5 != 0) && (uVar1 = *(ulonglong *)(*plVar5 + 0x38), param_2 <= uVar1)) &&
       (uVar1 <= param_3)) {
      if (param_1 == (longlong *)0x0) {
        iVar3 = iVar3 + 1;
      }
      else {
        lVar2 = *param_1;
        if ((ulonglong)param_1[2] < param_1[1] + 1U) {
          lVar2 = qvector_reserve(param_1,lVar2,param_1[1] + 1U,4);
          *param_1 = lVar2;
        }
        *(int *)(lVar2 + param_1[1] * 4) = iVar4;
        param_1[1] = param_1[1] + 1;
      }
    }
    iVar4 = iVar4 + 1;
  }
  if (param_1 != (longlong *)0x0) {
    iVar3 = (int)param_1[1];
  }
  return iVar3;
}

