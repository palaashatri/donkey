// requested: get_debug_names
// resolved: get_debug_names @ 100097590


void get_debug_names(longlong *param_1,ulonglong param_2,ulonglong param_3)

{
  longlong *plVar1;
  char cVar2;
  longlong lVar3;
  longlong *plVar4;
  longlong *plVar5;
  longlong lVar6;
  longlong *plVar7;
  longlong *plVar8;
  
                    /* 0x97590  567  get_debug_names */
  if (param_1 != (longlong *)0x0) {
    lVar3 = *(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x698);
    plVar4 = *(longlong **)(lVar3 + 0x40);
    plVar5 = (longlong *)plVar4[1];
    cVar2 = *(char *)((longlong)plVar5 + 0x19);
    plVar8 = plVar4;
    while (cVar2 == '\0') {
      if ((ulonglong)plVar5[4] < param_2) {
        plVar5 = plVar5 + 2;
      }
      else {
        plVar8 = plVar5;
      }
      plVar5 = (longlong *)*plVar5;
      cVar2 = *(char *)((longlong)plVar5 + 0x19);
    }
    if (plVar8 != plVar4) {
      do {
        if (param_3 <= (ulonglong)plVar8[4]) {
          return;
        }
        plVar5 = (longlong *)plVar8[5];
        plVar4 = plVar5 + plVar8[6] * 3;
        for (; plVar5 != plVar4; plVar5 = plVar5 + 3) {
          if ((ulonglong)param_1[2] < param_1[1] + 1U) {
            lVar6 = qvector_reserve(param_1,*param_1,param_1[1] + 1U,0x20);
            *param_1 = lVar6;
          }
          plVar7 = (longlong *)(param_1[1] * 0x20 + *param_1);
          *plVar7 = -1;
          plVar1 = plVar7 + 1;
          *plVar1 = 0;
          plVar7[2] = 0;
          plVar7[3] = 0;
          param_1[1] = param_1[1] + 1;
          *plVar7 = plVar8[4];
          if (plVar1 != plVar5) {
            lVar6 = plVar5[1] + -1;
            if (plVar5[1] == 0) {
              lVar6 = 0;
            }
            if (lVar6 == 0) {
              plVar7[2] = 0;
            }
            else {
              FUN_10002b4d0(plVar1,*plVar5);
            }
          }
        }
        plVar4 = (longlong *)plVar8[2];
        if (*(char *)((longlong)plVar4 + 0x19) == '\0') {
          cVar2 = *(char *)(*plVar4 + 0x19);
          plVar8 = plVar4;
          plVar4 = (longlong *)*plVar4;
          while (cVar2 == '\0') {
            cVar2 = *(char *)(*plVar4 + 0x19);
            plVar8 = plVar4;
            plVar4 = (longlong *)*plVar4;
          }
        }
        else {
          cVar2 = *(char *)(plVar8[1] + 0x19);
          plVar5 = (longlong *)plVar8[1];
          plVar4 = plVar8;
          while ((plVar8 = plVar5, cVar2 == '\0' && (plVar4 == (longlong *)plVar8[2]))) {
            cVar2 = *(char *)(plVar8[1] + 0x19);
            plVar5 = (longlong *)plVar8[1];
            plVar4 = plVar8;
          }
        }
      } while (plVar8 != *(longlong **)(lVar3 + 0x40));
    }
  }
  return;
}

