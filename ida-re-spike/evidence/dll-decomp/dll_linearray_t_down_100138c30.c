// requested: linearray_t_down
// resolved: linearray_t_down @ 100138c30


longlong * linearray_t_down(longlong *param_1)

{
  longlong lVar1;
  int iVar2;
  bool bVar3;
  char cVar4;
  longlong *plVar5;
  longlong *plVar6;
  longlong lVar7;
  
  bVar3 = false;
  iVar2 = *(int *)(param_1[3] + 8);
  *(int *)(param_1[3] + 8) = iVar2 + 1;
  plVar5 = (longlong *)param_1[3];
  if ((int)plVar5[1] < (int)param_1[1]) {
code_r0x0001001389a3:
    plVar6 = (longlong *)(*param_1 + (longlong)iVar2 * 0x18);
  }
  else {
    do {
      cVar4 = (**(code **)(*plVar5 + 0x50))(plVar5,param_1[4]);
      if ((cVar4 != '\0') ||
         (cVar4 = (**(code **)(*(longlong *)param_1[3] + 0x40))((longlong *)param_1[3],param_1[4]),
         cVar4 == '\0')) {
        if (iVar2 + 1 != (int)param_1[1]) {
          *(int *)(param_1[3] + 8) = *(int *)(param_1[3] + 8) + -1;
          return (longlong *)0x0;
        }
        if (bVar3) {
          return param_1 + 6;
        }
        goto code_r0x0001001389a3;
      }
      plVar6 = param_1 + 6;
      if (iVar2 < (int)param_1[1]) {
        lVar1 = (longlong)iVar2 * 0x18;
        plVar5 = (longlong *)(*param_1 + lVar1);
        if (plVar6 != plVar5) {
          lVar7 = plVar5[1] + -1;
          if (plVar5[1] == 0) {
            lVar7 = 0;
          }
          if (lVar7 == 0) {
            param_1[7] = 0;
          }
          else {
            FUN_10002b4d0(plVar6,*plVar5);
          }
        }
        *(undefined8 *)(lVar1 + 8 + *param_1) = 0;
      }
      bVar3 = true;
      FUN_1001389e0(param_1);
      *(undefined4 *)(param_1[3] + 8) = 0;
      plVar5 = (longlong *)param_1[3];
    } while ((int)param_1[1] <= (int)plVar5[1]);
  }
  return plVar6;
}

