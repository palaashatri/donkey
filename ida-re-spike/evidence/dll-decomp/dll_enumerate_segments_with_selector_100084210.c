// requested: enumerate_segments_with_selector
// resolved: enumerate_segments_with_selector @ 100084210


longlong enumerate_segments_with_selector(longlong param_1,code *param_2,undefined8 param_3)

{
  longlong *plVar1;
  undefined8 *puVar2;
  undefined8 uVar3;
  undefined8 uVar4;
  longlong lVar5;
  longlong lVar6;
  ulonglong uVar7;
  
                    /* 0x84210  407  enumerate_segments_with_selector */
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  if (param_1 != -1) {
    lVar6 = *(longlong *)(*plVar1 + 0x6c0);
    if (*(longlong *)(lVar6 + 0x60) == 0) {
      for (puVar2 = (undefined8 *)FUN_10013a830(plVar1 + 0xa7); puVar2 != (undefined8 *)0x0;
          puVar2 = (undefined8 *)FUN_10013b240(plVar1 + 0xa7,*puVar2)) {
        uVar4 = puVar2[6];
        uVar7 = *(longlong *)(lVar6 + 0x60) + 1;
        if (*(ulonglong *)(lVar6 + 0x68) < uVar7) {
          uVar3 = qvector_reserve(lVar6 + 0x58,*(undefined8 *)(lVar6 + 0x58),uVar7,8);
          *(undefined8 *)(lVar6 + 0x58) = uVar3;
        }
        *(undefined8 *)(*(longlong *)(lVar6 + 0x58) + *(longlong *)(lVar6 + 0x60) * 8) = uVar4;
        *(longlong *)(lVar6 + 0x60) = *(longlong *)(lVar6 + 0x60) + 1;
      }
    }
    uVar7 = *(ulonglong *)(lVar6 + 0x60);
    if (uVar7 == 0) {
      for (puVar2 = (undefined8 *)FUN_10013b2c0(plVar1 + 0xa7,0xffffffffffffffff);
          puVar2 != (undefined8 *)0x0; puVar2 = (undefined8 *)FUN_10013b2c0(plVar1 + 0xa7,*puVar2))
      {
        if ((puVar2[6] == param_1) && (lVar6 = (*param_2)(puVar2,param_3), lVar6 != -1)) {
          return lVar6;
        }
      }
    }
    else {
      while (uVar7 = uVar7 - 1, -1 < (longlong)uVar7) {
        if (*(longlong *)(*(longlong *)(lVar6 + 0x58) + uVar7 * 8) == param_1) {
          uVar4 = FUN_10013aea0(plVar1 + 0xa7,uVar7 & 0xffffffff);
          lVar5 = (*param_2)(uVar4,param_3);
          if (lVar5 != -1) {
            return lVar5;
          }
        }
      }
    }
  }
  return -1;
}

