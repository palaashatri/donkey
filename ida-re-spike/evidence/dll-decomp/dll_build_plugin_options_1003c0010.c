// requested: build_plugin_options
// resolved: build_plugin_options @ 1003c0010


void build_plugin_options(longlong *param_1,longlong *param_2,longlong param_3)

{
  longlong *plVar1;
  ulonglong uVar2;
  longlong lVar3;
  longlong lVar4;
  longlong lVar5;
  undefined8 *puVar6;
  undefined8 *puVar7;
  longlong lStack_58;
  longlong lStack_50;
  ulonglong uStack_48;
  longlong lStack_40;
  longlong lStack_38;
  longlong lStack_30;
  
                    /* 0x3c0010  116  build_plugin_options */
  lStack_58 = 0;
  lStack_50 = 0;
  uStack_48 = 0;
  if (param_3 != 0) {
    lStack_58 = qvector_reserve(&lStack_58,0,1,0x18);
    puVar6 = (undefined8 *)(lStack_58 + lStack_50 * 0x18);
    *puVar6 = 0;
    puVar6[1] = 0;
    puVar6[2] = 0;
    lStack_50 = lStack_50 + 1;
    FUN_10002cc20(puVar6,&UNK_1019c86b8,param_3);
  }
  puVar6 = (undefined8 *)*param_2;
  puVar7 = puVar6 + param_2[1] * 6;
  for (; puVar6 != puVar7; puVar6 = puVar6 + 6) {
    if (uStack_48 < lStack_50 + 1U) {
      lStack_58 = qvector_reserve(&lStack_58,lStack_58,lStack_50 + 1U,0x18);
    }
    plVar1 = (longlong *)(lStack_58 + lStack_50 * 0x18);
    *plVar1 = 0;
    plVar1[1] = 0;
    plVar1[2] = 0;
    lStack_50 = lStack_50 + 1;
    lVar4 = puVar6[1] + -1;
    if (puVar6[1] == 0) {
      lVar4 = 0;
    }
    if (lVar4 != 0) {
      lVar5 = plVar1[1] + -1;
      if (plVar1[1] == 0) {
        lVar5 = 0;
      }
      uVar2 = lVar5 + lVar4 + 1;
      if ((ulonglong)plVar1[2] < uVar2) {
        lVar3 = qvector_reserve(plVar1,*plVar1,uVar2,1);
        *plVar1 = lVar3;
      }
      plVar1[1] = uVar2;
      *(undefined1 *)(lVar5 + lVar4 + *plVar1) = 0;
      func_0x0001015f0de4(*plVar1 + lVar5,*puVar6,lVar4);
    }
    lVar4 = 0;
    if (1 < (ulonglong)puVar6[4]) {
      lVar5 = plVar1[1] + -1;
      if (plVar1[1] == 0) {
        lVar5 = lVar4;
      }
      uVar2 = lVar5 + 2;
      if ((ulonglong)plVar1[2] < uVar2) {
        lVar3 = qvector_reserve(plVar1,*plVar1,uVar2,1);
        *plVar1 = lVar3;
      }
      plVar1[1] = uVar2;
      *(undefined1 *)(lVar5 + *plVar1) = 0x3d;
      *(undefined1 *)(lVar5 + 1 + *plVar1) = 0;
      lVar5 = puVar6[4] + -1;
      if (puVar6[4] == 0) {
        lVar5 = lVar4;
      }
      if (lVar5 != 0) {
        lVar3 = plVar1[1] + -1;
        if (plVar1[1] == 0) {
          lVar3 = lVar4;
        }
        uVar2 = lVar3 + lVar5 + 1;
        if ((ulonglong)plVar1[2] < uVar2) {
          lVar4 = qvector_reserve(plVar1,*plVar1,uVar2,1);
          *plVar1 = lVar4;
        }
        plVar1[1] = uVar2;
        *(undefined1 *)(lVar3 + lVar5 + *plVar1) = 0;
        func_0x0001015f0de4(*plVar1 + lVar3,puVar6[3],lVar5);
      }
    }
  }
  FUN_100071670(&lStack_40,&lStack_58,&UNK_1019bfa64);
  lVar4 = *param_1;
  lVar5 = param_1[1];
  lVar3 = param_1[2];
  *param_1 = lStack_40;
  param_1[1] = lStack_38;
  param_1[2] = lStack_30;
  lStack_40 = lVar4;
  lStack_38 = lVar5;
  lStack_30 = lVar3;
  if (lVar4 != 0) {
    lStack_38 = 0;
    func_0x0001003afc60();
    lStack_40 = 0;
    lStack_30 = 0;
  }
  if (lStack_58 != 0) {
    lVar4 = lStack_58;
    if (lStack_50 != 0) {
      lVar3 = 0;
      lVar5 = lStack_50;
      do {
        if (*(longlong *)(lVar3 + lVar4) != 0) {
          *(undefined8 *)(lVar3 + 8 + lVar4) = 0;
          func_0x0001003afc60();
          *(undefined8 *)(lVar3 + lVar4) = 0;
          *(undefined8 *)(lVar3 + 0x10 + lVar4) = 0;
          lVar4 = lStack_58;
        }
        lVar3 = lVar3 + 0x18;
        lVar5 = lVar5 + -1;
      } while (lVar5 != 0);
    }
    lStack_50 = 0;
    func_0x0001003afc60(lVar4);
  }
  return;
}

