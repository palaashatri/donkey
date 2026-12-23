// requested: idbattrs_need_merging
// resolved: idbattrs_need_merging @ 1001e2830


undefined8
idbattrs_need_merging(longlong *param_1,longlong param_2,ulonglong param_3,longlong param_4)

{
  char cVar1;
  longlong *plVar2;
  ulonglong uVar3;
  
                    /* 0x1e2830  924  idbattrs_need_merging */
  if ((param_4 == 0) || (cVar1 = (**(code **)(*param_1 + 8))(param_1,param_4), cVar1 != '\0')) {
    return 1;
  }
  uVar3 = 0;
  if (param_3 != 0) {
    plVar2 = (longlong *)(param_2 + 0x30);
    do {
      if ((*(byte *)(plVar2 + 1) & 0xf) == 0) {
        return 1;
      }
      if (*plVar2 != 0) {
        return 1;
      }
      uVar3 = uVar3 + 1;
      plVar2 = plVar2 + 8;
    } while (uVar3 < param_3);
  }
  return 0;
}

