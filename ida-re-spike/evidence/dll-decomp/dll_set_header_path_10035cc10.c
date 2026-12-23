// requested: set_header_path
// resolved: set_header_path @ 10035cc10


undefined1 set_header_path(longlong param_1,char param_2)

{
  longlong lVar1;
  bool bVar2;
  undefined8 uVar3;
  longlong lVar4;
  longlong lVar5;
  char *pcVar6;
  longlong lVar7;
  longlong lVar8;
  longlong *plVar9;
  longlong lVar10;
  undefined1 uVar11;
  ulonglong uVar12;
  undefined1 auStackX_10 [16];
  undefined8 uStackX_20;
  longlong lStack_68;
  longlong lStack_60;
  longlong lStack_58;
  longlong lStack_50;
  longlong lStack_48;
  longlong lStack_40;
  
                    /* 0x35cc10  1637  set_header_path */
  lVar10 = (*pcRam0000000101f6cd80)();
  uVar3 = uRam0000000101fe5a88;
  uStackX_20 = uRam0000000101fe5a88;
  qmutex_lock(uRam0000000101fe5a88);
  if ((param_2 == '\0') && (*(longlong *)(lVar10 + 0x18) != 0)) {
    FUN_100036860(lVar10 + 0x18,0);
    func_0x0001003afc60(*(undefined8 *)(lVar10 + 0x18));
    *(undefined8 *)(lVar10 + 0x18) = 0;
    *(undefined8 *)(lVar10 + 0x28) = 0;
  }
  if (param_1 != 0) {
    lVar5 = qstrdup(param_1);
    if (lVar5 == 0) {
      uVar11 = 0;
      goto code_r0x00010035b891;
    }
    pcVar6 = (char *)qstrtok(lVar5,&UNK_101993de0,auStackX_10);
    while (pcVar6 != (char *)0x0) {
      if (*pcVar6 != '\0') {
        lStack_68 = 0;
        lStack_60 = 0;
        lStack_58 = 0;
        lVar7 = func_0x0001015f0e20(pcVar6);
        lVar1 = lVar7 + 1;
        lVar8 = 0;
        if (lVar1 != 0) {
          lVar8 = qvector_reserve(&lStack_68,0,lVar1);
          lStack_68 = lVar8;
        }
        lStack_60 = lVar1;
        func_0x0001015f0dc6(lVar8,pcVar6,lVar7);
        lVar4 = lStack_58;
        lVar8 = lStack_60;
        lVar1 = lStack_68;
        *(undefined1 *)(lStack_68 + lVar7) = 0;
        plVar9 = *(longlong **)(lVar10 + 0x18);
        if ((&lStack_68 < plVar9) || (plVar9 + *(longlong *)(lVar10 + 0x28) * 3 <= &lStack_68)) {
          bVar2 = false;
        }
        else {
          bVar2 = true;
        }
        uVar12 = *(longlong *)(lVar10 + 0x20) + 1;
        if (bVar2) {
          lStack_50 = lStack_68;
          lStack_68 = 0;
          lStack_48 = lStack_60;
          lStack_60 = 0;
          lStack_40 = lStack_58;
          lStack_58 = 0;
          if (*(ulonglong *)(lVar10 + 0x28) < uVar12) {
            plVar9 = (longlong *)qvector_reserve(lVar10 + 0x18);
            *(longlong **)(lVar10 + 0x18) = plVar9;
          }
          lVar7 = *(longlong *)(lVar10 + 0x20);
          plVar9[lVar7 * 3] = lVar1;
          plVar9[lVar7 * 3 + 1] = lVar8;
          plVar9[lVar7 * 3 + 2] = lVar4;
        }
        else {
          if (*(ulonglong *)(lVar10 + 0x28) < uVar12) {
            plVar9 = (longlong *)qvector_reserve(lVar10 + 0x18);
            *(longlong **)(lVar10 + 0x18) = plVar9;
          }
          lVar1 = *(longlong *)(lVar10 + 0x20);
          plVar9[lVar1 * 3] = lStack_68;
          lStack_68 = 0;
          plVar9[lVar1 * 3 + 1] = lStack_60;
          lStack_60 = 0;
          plVar9[lVar1 * 3 + 2] = lStack_58;
          lStack_58 = 0;
        }
        *(longlong *)(lVar10 + 0x20) = *(longlong *)(lVar10 + 0x20) + 1;
        if (lStack_68 != 0) {
          lStack_60 = 0;
          func_0x0001003afc60();
        }
      }
      pcVar6 = (char *)qstrtok(0,&UNK_101993de0,auStackX_10);
    }
    func_0x0001003afc60(lVar5);
  }
  uVar11 = 1;
code_r0x00010035b891:
  qmutex_unlock(uVar3);
  return uVar11;
}

