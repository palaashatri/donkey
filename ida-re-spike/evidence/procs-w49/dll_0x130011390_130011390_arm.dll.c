// requested: 0x130011390
// resolved: FUN_130011390 @ 130011390


bool FUN_130011390(undefined8 param_1,longlong param_2,undefined8 *param_3,int *param_4,
                  undefined4 *param_5)

{
  longlong *plVar1;
  int iVar2;
  longlong lVar3;
  int *piVar4;
  longlong lVar5;
  longlong lVar6;
  bool bVar7;
  
  lVar3 = FUN_130010460();
  bVar7 = false;
  if (lVar3 != 0) {
    piVar4 = (int *)(**(code **)*param_3)(param_3,lVar3,param_2);
    *param_5 = (int)((longlong)piVar4 - param_2 >> 5);
    if (param_4 != piVar4) {
      if (-2 < *piVar4) {
        plVar1 = (longlong *)(param_4 + 2);
        if (*param_4 < -1) {
          if (plVar1 != (longlong *)0x0) {
            FUN_1300067f0(plVar1,piVar4 + 2);
          }
          iVar2 = *piVar4;
          *param_4 = iVar2;
          return -1 < iVar2;
        }
        lVar5 = 0;
        lVar3 = *(longlong *)(piVar4 + 4);
        lVar6 = 0;
        if (lVar3 != 0) {
          lVar5 = func_0x000130055ba4(lVar3);
          func_0x0001300575d2(lVar5,*(undefined8 *)(piVar4 + 2),lVar3);
          lVar6 = lVar3;
        }
        if (*plVar1 != 0) {
          param_4[4] = 0;
          param_4[5] = 0;
          func_0x000130055acc();
        }
        *plVar1 = lVar5;
        *(longlong *)(param_4 + 4) = lVar6;
        *(longlong *)(param_4 + 6) = lVar6;
        iVar2 = *piVar4;
        *param_4 = iVar2;
        return -1 < iVar2;
      }
      if ((-2 < *param_4) && (*(longlong *)(param_4 + 2) != 0)) {
        param_4[4] = 0;
        param_4[5] = 0;
        func_0x000130055acc();
        param_4[2] = 0;
        param_4[3] = 0;
        param_4[6] = 0;
        param_4[7] = 0;
      }
      *(undefined8 *)(param_4 + 2) = *(undefined8 *)(piVar4 + 2);
      *param_4 = *piVar4;
    }
    bVar7 = -1 < *param_4;
  }
  return bVar7;
}

