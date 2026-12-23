// requested: install_user_defined_prefix
// resolved: install_user_defined_prefix @ 100051ef0


undefined8 install_user_defined_prefix(longlong param_1,longlong param_2,longlong param_3)

{
  longlong *plVar1;
  longlong *plVar2;
  ulonglong uVar3;
  longlong lVar4;
  ulonglong uVar5;
  longlong lVar6;
  uint7 uStack_f;
  
                    /* 0x51ef0  964  install_user_defined_prefix */
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x640);
  if (param_2 != 0) {
    if (param_1 != 0) {
      plVar2[3] = plVar2[3] + param_1;
      if ((ulonglong)plVar2[2] < plVar2[1] + 1U) {
        lVar4 = qvector_reserve(plVar2,*plVar2,plVar2[1] + 1U,0x20);
        *plVar2 = lVar4;
      }
      lVar4 = plVar2[1];
      lVar6 = *plVar2;
      plVar1 = (longlong *)(lVar4 * 0x20 + lVar6);
      *plVar1 = param_1;
      plVar1[1] = param_3;
      plVar1 = (longlong *)(lVar4 * 0x20 + 0x10 + lVar6);
      *plVar1 = param_2;
      plVar1[1] = (ulonglong)uStack_f << 8;
      plVar2[1] = plVar2[1] + 1;
      return 1;
    }
    uVar3 = plVar2[1];
    uVar5 = 0;
    if (uVar3 == 0) {
      return 0;
    }
    lVar4 = *plVar2;
    lVar6 = lVar4;
    do {
      if (*(longlong *)(lVar6 + 0x10) == param_2) {
        plVar2[3] = plVar2[3] - *(longlong *)(uVar5 * 0x20 + lVar4);
        func_0x0001015f0dc6(lVar6,lVar6 + 0x20,
                            (((longlong)((uVar3 * 0x20 - lVar6) + lVar4) >> 5) + -1) * 0x20);
        plVar2[1] = plVar2[1] + -1;
        return 1;
      }
      uVar5 = uVar5 + 1;
      lVar6 = lVar6 + 0x20;
    } while (uVar5 < uVar3);
  }
  return 0;
}

