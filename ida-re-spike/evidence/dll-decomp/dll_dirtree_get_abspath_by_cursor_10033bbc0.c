// requested: dirtree_get_abspath_by_cursor
// resolved: dirtree_get_abspath_by_cursor @ 10033bbc0


undefined8
dirtree_get_abspath_by_cursor(longlong *param_1,longlong param_2,ulonglong *param_3,uint param_4)

{
  ulonglong uVar1;
  char cVar2;
  longlong *plVar3;
  char *pcVar4;
  undefined8 uVar5;
  char *pcVar6;
  longlong lVar7;
  ulonglong uVar8;
  longlong lVar9;
  bool bVar10;
  undefined4 uVar11;
  undefined4 uVar12;
  char *pcStack_88;
  ulonglong uStack_80;
  ulonglong uStack_78;
  longlong lStack_70;
  ulonglong uStack_68;
  ulonglong uStack_60;
  longlong alStack_58 [4];
  
  lStack_70 = 0;
  uStack_68 = 0;
  uStack_60 = 0;
  uVar8 = *param_3;
  if ((uVar8 == 0xffffffffffffffff) && (param_3[1] == 0)) {
    uVar11 = (undefined4)uRam0000000101f6ccd0;
    uVar12 = (undefined4)((ulonglong)uRam0000000101f6ccd0 >> 0x20);
    cVar2 = cRam0000000101f6ccd8;
  }
  else {
    uVar11 = (undefined4)uRam0000000101f6ccf0;
    uVar12 = (undefined4)((ulonglong)uRam0000000101f6ccf0 >> 0x20);
    cVar2 = cRam0000000101f6ccf8;
    if (uVar8 < *(ulonglong *)(param_2 + 0x38)) {
      lVar7 = uVar8 * 0xc0 + *(longlong *)(param_2 + 0x30);
      if (param_3[1] < *(ulonglong *)(lVar7 + 0x20)) {
        lVar9 = param_3[1] * 9;
        lVar7 = *(longlong *)(lVar7 + 0x18);
        uVar5 = *(undefined8 *)(lVar9 + lVar7);
        uVar11 = (undefined4)uVar5;
        uVar12 = (undefined4)((ulonglong)uVar5 >> 0x20);
        cVar2 = *(char *)(lVar9 + 8 + lVar7);
      }
    }
  }
  lVar7 = CONCAT44(uVar12,uVar11);
  if (lVar7 != -1) {
    bVar10 = cVar2 == '\0';
    if (bVar10) {
      plVar3 = (longlong *)FUN_100336f30(param_2,&pcStack_88,uVar8,1);
    }
    else {
      plVar3 = (longlong *)FUN_100336f30(param_2,alStack_58,lVar7,0);
    }
    lVar9 = *plVar3;
    *plVar3 = 0;
    uVar8 = plVar3[1];
    plVar3[1] = 0;
    uVar1 = plVar3[2];
    plVar3[2] = 0;
    if (lStack_70 != 0) {
      uStack_68 = 0;
      func_0x0001003afc60();
    }
    lStack_70 = lVar9;
    uStack_68 = uVar8;
    uStack_60 = uVar1;
    if ((bVar10) && (pcStack_88 != (char *)0x0)) {
      uStack_80 = 0;
      func_0x0001003afc60();
      pcStack_88 = (char *)0x0;
      uStack_78 = 0;
    }
    if ((!bVar10) && (alStack_58[0] != 0)) {
      alStack_58[1] = 0;
      func_0x0001003afc60();
    }
    if (cVar2 == '\0') {
      pcStack_88 = (char *)0x0;
      uStack_80 = 0;
      uStack_78 = 0;
      cVar2 = (**(code **)(**(longlong **)(param_2 + 0x28) + 8))
                        (*(longlong **)(param_2 + 0x28),&pcStack_88,lVar7,param_4);
      if (cVar2 == '\0') {
        if (pcStack_88 != (char *)0x0) {
          uStack_80 = 0;
          func_0x0001003afc60();
        }
        uVar5 = 0;
        goto code_r0x000100336ef3;
      }
      if (((param_4 & 1) != 0) && (1 < uStack_80)) {
        pcVar6 = pcStack_88 + (uStack_80 - 1);
        pcVar4 = pcStack_88;
        if (pcStack_88 < pcVar6) {
          do {
            if (*pcVar4 != ' ') break;
            pcVar4 = pcVar4 + 1;
          } while (pcVar4 < pcVar6);
          if (pcStack_88 < pcVar4) {
            lVar7 = (longlong)pcVar6 - (longlong)pcVar4;
            uVar8 = lVar7 + 1;
            func_0x0001015f0dc6(pcStack_88,pcVar4,uVar8);
            if (lVar7 == 0) {
              if (pcStack_88 != (char *)0x0) {
                uStack_80 = 0;
                func_0x0001003afc60();
                pcStack_88 = (char *)0x0;
                uStack_78 = 0;
              }
            }
            else {
              if (uStack_80 < uVar8) {
                if (uStack_78 < uVar8) {
                  pcStack_88 = (char *)qvector_reserve(&pcStack_88,pcStack_88,uVar8,1);
                }
                func_0x0001015f0dcc(pcStack_88 + uStack_80,0,uVar8 - uStack_80);
code_r0x000100336e2d:
                uStack_80 = uVar8;
              }
              else if ((uVar8 != uStack_80) && (uVar8 < uStack_80)) goto code_r0x000100336e2d;
              pcStack_88[lVar7] = '\0';
            }
          }
        }
      }
      lVar7 = uStack_80 - 1;
      if (uStack_80 == 0) {
        lVar7 = 0;
      }
      if (lVar7 != 0) {
        lVar9 = uStack_68 - 1;
        if (uStack_68 == 0) {
          lVar9 = 0;
        }
        uVar8 = lVar9 + 1 + lVar7;
        if (uStack_60 < uVar8) {
          lStack_70 = qvector_reserve(&lStack_70,lStack_70,uVar8,1);
        }
        *(undefined1 *)(lStack_70 + lVar9 + lVar7) = 0;
        uStack_68 = uVar8;
        func_0x0001015f0de4(lStack_70 + lVar9,pcStack_88,lVar7);
      }
      if (pcStack_88 != (char *)0x0) {
        uStack_80 = 0;
        func_0x0001003afc60();
      }
    }
  }
  if (param_1 != (longlong *)0x0) {
    lVar7 = *param_1;
    uVar8 = param_1[2];
    *param_1 = lStack_70;
    param_1[1] = uStack_68;
    param_1[2] = uStack_60;
    lStack_70 = lVar7;
    uStack_60 = uVar8;
  }
  uVar5 = 1;
code_r0x000100336ef3:
  if (lStack_70 != 0) {
    uStack_68 = 0;
    func_0x0001003afc60();
  }
  return uVar5;
}

