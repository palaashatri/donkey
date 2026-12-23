// requested: regex_match
// resolved: regex_match @ 1001edf60


undefined4 regex_match(undefined8 param_1,longlong param_2,undefined1 param_3)

{
  ulonglong uVar1;
  longlong *plVar2;
  undefined4 uVar3;
  int iVar4;
  longlong lVar5;
  longlong lVar6;
  longlong *plVar7;
  undefined4 uVar8;
  longlong lStack_48;
  ulonglong uStack_40;
  undefined8 uStack_38;
  
  uVar8 = 0xffffffff;
  lStack_48 = 0;
  uStack_40 = 0;
  uStack_38 = 0;
  if (param_2 != 0) {
    lVar5 = func_0x0001015f0e20(param_2);
    uVar1 = lVar5 + 1;
    lVar6 = 0;
    if (uVar1 != 0) {
      lVar6 = qvector_reserve(&lStack_48,0,uVar1,1);
      lStack_48 = lVar6;
    }
    uStack_40 = uVar1;
    func_0x0001015f0dc6(lVar6,param_2,lVar5);
    *(undefined1 *)(lStack_48 + lVar5) = 0;
  }
  if (1 < uStack_40) {
    plVar7 = (longlong *)FUN_1015ef998(0x30);
    if (plVar7 == (longlong *)0x0) {
      plVar7 = (longlong *)0x0;
    }
    else {
      *(undefined4 *)(plVar7 + 1) = 1;
      *plVar7 = (longlong)&UNK_1019ab228;
      plVar7[2] = 0;
      plVar7[3] = 0;
      plVar7[4] = 0;
      plVar7[5] = 0;
    }
    uVar3 = qregcomp(plVar7 + 2,lStack_48,param_3);
    iVar4 = FUN_1001eb420(plVar7,uVar3,0);
    if (iVar4 == 0) goto code_r0x0001001eb7e7;
    if (plVar7 != (longlong *)0x0) {
      (**(code **)(*plVar7 + 8))(plVar7,1);
    }
  }
  plVar7 = (longlong *)0x0;
code_r0x0001001eb7e7:
  if (lStack_48 != 0) {
    uStack_40 = 0;
    qfree();
    lStack_48 = 0;
    uStack_38 = 0;
  }
  if (plVar7 != (longlong *)0x0) {
    iVar4 = qregexec(plVar7 + 2,param_1,0,0,0);
    if (iVar4 == 0x11) {
      uVar8 = 0;
    }
    else {
      uVar8 = 0xffffffff;
      if (iVar4 == 0) {
        uVar8 = 1;
      }
    }
  }
  if (plVar7 != (longlong *)0x0) {
    plVar2 = plVar7 + 1;
    *(int *)plVar2 = (int)*plVar2 + -1;
    if ((int)*plVar2 == 0) {
      (**(code **)*plVar7)(plVar7);
    }
  }
  return uVar8;
}

