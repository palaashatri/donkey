// requested: replace_tabs
// resolved: replace_tabs @ 1003b4390


undefined8 replace_tabs(longlong *param_1,longlong param_2,uint param_3)

{
  longlong lVar1;
  longlong lVar2;
  undefined8 uVar3;
  undefined8 uVar4;
  longlong lVar5;
  ulonglong uVar6;
  longlong lVar7;
  longlong lVar8;
  ulonglong uVar9;
  undefined1 auStackX_10 [8];
  
                    /* 0x3b4390  1569  replace_tabs */
  uVar4 = 0;
  if (param_2 == 0) {
    return 0;
  }
  if (param_3 != 0) {
    lVar7 = param_1[1] + -1;
    if (param_1[1] == 0) {
      lVar7 = 0;
    }
    lVar1 = func_0x0001015f0dd2(param_2,9);
    if (lVar1 != 0) {
      do {
        lVar5 = lVar1 - param_2;
        lVar8 = param_1[1] + -1;
        if (param_1[1] == 0) {
          lVar8 = 0;
        }
        uVar9 = lVar5 + 1 + lVar8;
        if ((ulonglong)param_1[2] < uVar9) {
          lVar2 = qvector_reserve(param_1,*param_1,uVar9,1);
          *param_1 = lVar2;
        }
        param_1[1] = uVar9;
        *(undefined1 *)(*param_1 + lVar8 + lVar5) = 0;
        func_0x0001015f0dc6(*param_1 + lVar8,param_2,lVar5);
        uVar9 = param_1[1];
        param_2 = lVar1 + 1;
        auStackX_10[0] = 0x20;
        lVar1 = uVar9 - 1;
        if (uVar9 == 0) {
          lVar1 = 0;
        }
        uVar6 = (int)(param_3 - (int)((ulonglong)(lVar1 - lVar7) % (ulonglong)param_3)) + lVar1;
        if ((uVar9 != 0) && (uVar9 <= uVar6)) {
          *(undefined1 *)(*param_1 + -1 + uVar9) = 0x20;
        }
        FUN_10002c8a0(param_1,uVar6 + 1,auStackX_10);
        *(undefined1 *)(uVar6 + *param_1) = 0;
        lVar1 = func_0x0001015f0dd2(param_2,9);
      } while (lVar1 != 0);
      uVar4 = 1;
      if (param_2 == 0) {
        return 1;
      }
    }
  }
  uVar3 = func_0x0001015f0e20(param_2);
  FUN_10002b430(param_1,param_2,uVar3);
  return uVar4;
}

