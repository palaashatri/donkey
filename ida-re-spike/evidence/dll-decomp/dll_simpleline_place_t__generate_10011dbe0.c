// requested: simpleline_place_t__generate
// resolved: simpleline_place_t__generate @ 10011dbe0


undefined8
simpleline_place_t__generate
          (longlong param_1,longlong *param_2,undefined4 *param_3,char *param_4,undefined4 *param_5,
          longlong *param_6,int param_7)

{
  char cVar1;
  longlong lVar2;
  char cVar3;
  undefined8 uVar4;
  longlong lVar5;
  undefined8 uVar6;
  longlong lVar7;
  longlong lVar8;
  longlong lVar9;
  
                    /* 0x11dbe0  1727  simpleline_place_t__generate */
  if (((ulonglong)*(uint *)(param_1 + 0x10) < (ulonglong)param_6[1]) && (0 < param_7)) {
    lVar7 = (ulonglong)*(uint *)(param_1 + 0x10) * 0x20;
    lVar5 = *param_6;
    uVar6 = 0;
    lVar8 = 0;
    lVar9 = 0;
    lVar2 = *(longlong *)(lVar5 + 8 + lVar7);
    if (lVar2 == 0) {
      uVar4 = 0;
    }
    else {
      uVar4 = qalloc_or_throw(lVar2);
      uVar6 = uVar4;
      lVar9 = lVar2;
      func_0x0001015f0de4(uVar4,*(undefined8 *)(lVar5 + lVar7),lVar2);
      lVar8 = lVar2;
    }
    if ((ulonglong)param_2[2] < param_2[1] + 1U) {
      lVar5 = qvector_reserve(param_2,*param_2,param_2[1] + 1U,0x18,uVar6,lVar8,lVar9);
      *param_2 = lVar5;
    }
    lVar5 = param_2[1];
    lVar2 = *param_2;
    *(undefined8 *)(lVar2 + lVar5 * 0x18) = uVar4;
    *(longlong *)(lVar2 + 8 + lVar5 * 0x18) = lVar8;
    *(longlong *)(lVar2 + 0x10 + lVar5 * 0x18) = lVar8;
    param_2[1] = param_2[1] + 1;
    cVar1 = *(char *)(lVar7 + 0x18 + *param_6);
    cVar3 = '\x04';
    if (cVar1 != '\x01') {
      cVar3 = cVar1;
    }
    *param_4 = cVar3;
    *param_5 = *(undefined4 *)(lVar7 + 0x1c + *param_6);
    *param_3 = 0;
    uVar6 = 1;
  }
  else {
    uVar6 = 0;
  }
  return uVar6;
}

