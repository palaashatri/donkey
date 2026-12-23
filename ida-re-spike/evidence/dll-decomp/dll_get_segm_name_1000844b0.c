// requested: get_segm_name
// resolved: get_segm_name @ 1000844b0


longlong get_segm_name(undefined8 *param_1,undefined8 *param_2,uint param_3)

{
  longlong *plVar1;
  ulonglong uVar2;
  code *pcVar3;
  undefined4 uVar4;
  longlong lVar5;
  undefined8 *puVar6;
  
                    /* 0x844b0  771  get_segm_name */
  if (param_2 == (undefined8 *)0x0) {
    return -1;
  }
  plVar1 = *(longlong **)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x6c0);
  uVar2 = param_2[2];
  if ((uVar2 == 0) || ((ulonglong)plVar1[0xf] <= uVar2)) {
    uVar4 = FUN_10013ae20(*(longlong *)(*plVar1 + 0x668) + 0x538,*param_2);
    FUN_10002cc20(param_1,&UNK_1019933f8,uVar4);
  }
  else {
    puVar6 = (undefined8 *)(plVar1[0xe] + (longlong)(int)uVar2 * 0x38);
    if ((*(char *)((longlong)puVar6 + 0x34) != '\0') || ((ulonglong)puVar6[1] < 2)) {
      if (under_debugger == '\0') {
        interr(0x4ed);
        pcVar3 = (code *)swi(3);
        lVar5 = (*pcVar3)();
        return lVar5;
      }
      pcVar3 = (code *)swi(3);
      lVar5 = (*pcVar3)();
      return lVar5;
    }
    if (param_1 != puVar6) {
      if (puVar6[1] == 1) {
        param_1[1] = 0;
      }
      else {
        FUN_10002b4d0(param_1,*puVar6);
      }
    }
  }
  if (((param_3 & 1) != 0) && (1 < (ulonglong)param_1[1])) {
    FUN_1000923d0(param_1);
  }
  lVar5 = param_1[1] + -1;
  if (param_1[1] == 0) {
    lVar5 = 0;
  }
  return lVar5;
}

