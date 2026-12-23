// requested: get_debug_name
// resolved: get_debug_name @ 100097550


longlong get_debug_name(longlong param_1,ulonglong *param_2,int param_3)

{
  char cVar1;
  ulonglong uVar2;
  longlong lVar3;
  longlong *plVar4;
  longlong *plVar5;
  longlong *plVar6;
  longlong lVar7;
  longlong *plVar8;
  
                    /* 0x97550  565  get_debug_name */
  lVar7 = *(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x698);
  if (param_2 == (ulonglong *)0x0) {
    return 0;
  }
  uVar2 = *param_2;
  if (param_3 == 0) {
    plVar5 = *(longlong **)(lVar7 + 0x40);
    cVar1 = *(char *)(plVar5[1] + 0x19);
    plVar6 = plVar5;
    plVar4 = (longlong *)plVar5[1];
    while (cVar1 == '\0') {
      if ((ulonglong)plVar4[4] < uVar2) {
        plVar8 = plVar4 + 2;
        plVar4 = plVar6;
      }
      else {
        plVar8 = plVar4;
      }
      plVar6 = plVar4;
      plVar4 = (longlong *)*plVar8;
      cVar1 = *(char *)(*plVar8 + 0x19);
    }
    if ((*(char *)((longlong)plVar6 + 0x19) != '\0') || (uVar2 < (ulonglong)plVar6[4])) {
      plVar6 = plVar5;
    }
  }
  else if (param_3 == 1) {
    plVar5 = (longlong *)(*(longlong **)(lVar7 + 0x40))[1];
    cVar1 = *(char *)((longlong)plVar5 + 0x19);
    plVar6 = *(longlong **)(lVar7 + 0x40);
    while (cVar1 == '\0') {
      if ((ulonglong)plVar5[4] < uVar2) {
        plVar4 = plVar5 + 2;
        plVar5 = plVar6;
      }
      else {
        plVar4 = plVar5;
      }
      plVar6 = plVar5;
      plVar5 = (longlong *)*plVar4;
      cVar1 = *(char *)(*plVar4 + 0x19);
    }
  }
  else if (param_3 == 2) {
    plVar6 = *(longlong **)(lVar7 + 0x40);
    cVar1 = *(char *)(plVar6[1] + 0x19);
    plVar5 = (longlong *)plVar6[1];
    while (cVar1 == '\0') {
      if (uVar2 < (ulonglong)plVar5[4]) {
        plVar4 = (longlong *)*plVar5;
        plVar6 = plVar5;
      }
      else {
        plVar4 = (longlong *)plVar5[2];
      }
      plVar5 = plVar4;
      cVar1 = *(char *)((longlong)plVar4 + 0x19);
    }
  }
  else {
    if (param_3 != 3) {
      return 0;
    }
    plVar5 = *(longlong **)(lVar7 + 0x40);
    cVar1 = *(char *)(plVar5[1] + 0x19);
    plVar6 = plVar5;
    plVar4 = (longlong *)plVar5[1];
    while (cVar1 == '\0') {
      if ((ulonglong)plVar4[4] < uVar2) {
        plVar8 = plVar4 + 2;
        plVar4 = plVar6;
      }
      else {
        plVar8 = plVar4;
      }
      plVar6 = plVar4;
      plVar4 = (longlong *)*plVar8;
      cVar1 = *(char *)(*plVar8 + 0x19);
    }
    if ((plVar6 == plVar5) || (uVar2 < (ulonglong)plVar6[4])) {
      if (plVar6 == (longlong *)*plVar5) {
        return 0;
      }
      if (*(char *)((longlong)plVar6 + 0x19) == '\0') {
        plVar5 = (longlong *)*plVar6;
        if (*(char *)((longlong)plVar5 + 0x19) == '\0') {
          cVar1 = *(char *)(plVar5[2] + 0x19);
          plVar4 = (longlong *)plVar5[2];
          while (plVar6 = plVar5, cVar1 == '\0') {
            cVar1 = *(char *)(plVar4[2] + 0x19);
            plVar5 = plVar4;
            plVar4 = (longlong *)plVar4[2];
          }
        }
        else {
          cVar1 = *(char *)(plVar6[1] + 0x19);
          plVar5 = (longlong *)plVar6[1];
          while ((plVar4 = plVar5, cVar1 == '\0' && (plVar6 == (longlong *)*plVar4))) {
            cVar1 = *(char *)(plVar4[1] + 0x19);
            plVar5 = (longlong *)plVar4[1];
            plVar6 = plVar4;
          }
          if (*(char *)((longlong)plVar6 + 0x19) != '\0') {
            plVar4 = plVar6;
          }
          plVar6 = plVar4;
        }
      }
      else {
        plVar6 = (longlong *)plVar6[2];
      }
    }
  }
  if (plVar6 == *(longlong **)(lVar7 + 0x40)) {
    return 0;
  }
  *param_2 = plVar6[4];
  lVar7 = plVar6[5];
  if (param_1 != 0) {
    FUN_100049100(param_1,lVar7);
  }
  lVar3 = *(longlong *)(lVar7 + 8);
  lVar7 = lVar3 + -1;
  if (lVar3 == 0) {
    lVar7 = 0;
  }
  return lVar7;
}

