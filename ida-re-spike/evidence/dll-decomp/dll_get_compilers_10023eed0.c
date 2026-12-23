// requested: get_compilers
// resolved: get_compilers @ 10023eed0


void get_compilers(longlong *param_1,ulonglong *param_2,ulonglong *param_3)

{
  ulonglong uVar1;
  bool bVar2;
  longlong lVar3;
  longlong lVar4;
  longlong lVar5;
  longlong lVar6;
  longlong *plVar7;
  longlong *plVar8;
  uint uStack_78;
  longlong lStack_70;
  longlong lStack_68;
  longlong lStack_60;
  longlong lStack_58;
  longlong lStack_50;
  longlong lStack_48;
  longlong lStack_40;
  longlong lStack_38;
  longlong lStack_30;
  
  uStack_78 = 0;
  plVar8 = (longlong *)&UNK_1019b01a0;
  do {
    if (param_1 != (longlong *)0x0) {
      lVar3 = plVar8[-2];
      if ((ulonglong)param_1[2] < param_1[1] + 1U) {
        lVar4 = qvector_reserve(param_1,*param_1);
        *param_1 = lVar4;
      }
      *(char *)(*param_1 + param_1[1]) = (char)lVar3;
      param_1[1] = param_1[1] + 1;
    }
    if (param_2 != (ulonglong *)0x0) {
      lVar3 = *plVar8;
      lStack_70 = 0;
      lStack_68 = 0;
      lStack_60 = 0;
      if (lVar3 != 0) {
        lVar5 = func_0x0001015f0e20(lVar3);
        lVar4 = lVar5 + 1;
        lVar6 = 0;
        if (lVar4 != 0) {
          lVar6 = qvector_reserve(&lStack_70,0,lVar4);
          lStack_70 = lVar6;
        }
        lStack_68 = lVar4;
        func_0x0001015f0dc6(lVar6,lVar3,lVar5);
        *(undefined1 *)(lStack_70 + lVar5) = 0;
      }
      lVar5 = lStack_60;
      lVar4 = lStack_68;
      lVar3 = lStack_70;
      plVar7 = (longlong *)*param_2;
      if ((&lStack_70 < plVar7) || (plVar7 + param_2[2] * 3 <= &lStack_70)) {
        bVar2 = false;
      }
      else {
        bVar2 = true;
      }
      uVar1 = param_2[2];
      if (bVar2) {
        lStack_40 = lStack_70;
        lStack_70 = 0;
        lStack_38 = lStack_68;
        lStack_68 = 0;
        lStack_60 = 0;
        lStack_30 = lVar5;
        if (uVar1 < param_2[1] + 1) {
          plVar7 = (longlong *)qvector_reserve(param_2);
          *param_2 = (ulonglong)plVar7;
        }
        uVar1 = param_2[1];
        plVar7[uVar1 * 3] = lVar3;
        plVar7[uVar1 * 3 + 1] = lVar4;
        plVar7[uVar1 * 3 + 2] = lVar5;
      }
      else {
        if (uVar1 < param_2[1] + 1) {
          plVar7 = (longlong *)qvector_reserve(param_2);
          *param_2 = (ulonglong)plVar7;
        }
        uVar1 = param_2[1];
        plVar7[uVar1 * 3] = lStack_70;
        lStack_70 = 0;
        plVar7[uVar1 * 3 + 1] = lStack_68;
        lStack_68 = 0;
        plVar7[uVar1 * 3 + 2] = lStack_60;
        lStack_60 = 0;
      }
      param_2[1] = param_2[1] + 1;
      if (lStack_70 != 0) {
        lStack_68 = 0;
        func_0x0001003afc60();
      }
    }
    if (param_3 != (ulonglong *)0x0) {
      lVar3 = plVar8[-1];
      lStack_58 = 0;
      lStack_50 = 0;
      lStack_48 = 0;
      if (lVar3 != 0) {
        lVar5 = func_0x0001015f0e20(lVar3);
        lVar4 = lVar5 + 1;
        lVar6 = 0;
        if (lVar4 != 0) {
          lVar6 = qvector_reserve(&lStack_58,0,lVar4);
          lStack_58 = lVar6;
        }
        lStack_50 = lVar4;
        func_0x0001015f0dc6(lVar6,lVar3,lVar5);
        *(undefined1 *)(lStack_58 + lVar5) = 0;
      }
      lVar5 = lStack_48;
      lVar4 = lStack_50;
      lVar3 = lStack_58;
      plVar7 = (longlong *)*param_3;
      if ((&lStack_58 < plVar7) || (plVar7 + param_3[2] * 3 <= &lStack_58)) {
        bVar2 = false;
      }
      else {
        bVar2 = true;
      }
      uVar1 = param_3[2];
      if (bVar2) {
        lStack_40 = lStack_58;
        lStack_58 = 0;
        lStack_38 = lStack_50;
        lStack_50 = 0;
        lStack_48 = 0;
        lStack_30 = lVar5;
        if (uVar1 < param_3[1] + 1) {
          plVar7 = (longlong *)qvector_reserve(param_3);
          *param_3 = (ulonglong)plVar7;
        }
        uVar1 = param_3[1];
        plVar7[uVar1 * 3] = lVar3;
        plVar7[uVar1 * 3 + 1] = lVar4;
        plVar7[uVar1 * 3 + 2] = lVar5;
      }
      else {
        if (uVar1 < param_3[1] + 1) {
          plVar7 = (longlong *)qvector_reserve(param_3);
          *param_3 = (ulonglong)plVar7;
        }
        uVar1 = param_3[1];
        plVar7[uVar1 * 3] = lStack_58;
        lStack_58 = 0;
        plVar7[uVar1 * 3 + 1] = lStack_50;
        lStack_50 = 0;
        plVar7[uVar1 * 3 + 2] = lStack_48;
        lStack_48 = 0;
      }
      param_3[1] = param_3[1] + 1;
      if (lStack_58 != 0) {
        lStack_50 = 0;
        func_0x0001003afc60();
      }
    }
    uStack_78 = uStack_78 + 1;
    plVar8 = plVar8 + 3;
  } while (uStack_78 < 7);
  return;
}

