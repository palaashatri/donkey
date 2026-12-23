// requested: 0x140001d30
// resolved: FUN_140001d30 @ 140001d30


undefined8 FUN_140001d30(longlong param_1,uint param_2)

{
  code *pcVar1;
  longlong *plVar2;
  longlong *plVar3;
  char cVar4;
  uint uVar5;
  int iVar6;
  ulonglong uVar7;
  undefined8 uVar8;
  undefined8 *puVar9;
  longlong *plVar10;
  longlong lVar11;
  longlong lVar12;
  longlong *plVar13;
  int iVar14;
  int iVar15;
  longlong lVar16;
  int iVar17;
  ulonglong uVar18;
  longlong lStack_78;
  ulonglong uStack_70;
  longlong *plStack_68;
  longlong lStack_60;
  longlong **pplStack_58;
  undefined8 uStack_50;
  longlong *plStack_48;
  undefined8 uStack_40;
  ulonglong uStack_38;
  char cStack_30;
  
  func_0x000140005894(&lStack_78,&UNK_140007780,0,0);
  if (lStack_78 == -1) {
    FUN_1400033c0(&UNK_140007870);
  }
  else if (param_1 == -1) {
    uVar5 = param_2 & 0x8000000f;
    if ((int)uVar5 < 0) {
      uVar5 = (uVar5 - 1 | 0xfffffff0) + 1;
    }
    if (uVar5 != 0) {
      FUN_140003450(&UNK_1400078b0);
      return 0;
    }
    uVar7 = func_0x000140005870(0xc);
    lVar11 = (uVar7 & 0xfffffff) * 0x10;
    uVar7 = (int)param_2 + lVar11;
    uStack_70 = uVar7;
    uVar8 = func_0x000140005870(0x1b);
    func_0x0001400058be(lStack_78,lVar11,uVar7,uVar8,0x41);
    iVar17 = 0;
    plStack_68 = (longlong *)0x0;
    lStack_60 = 0;
    plStack_68 = (longlong *)FUN_140005a64(0x30);
    *plStack_68 = (longlong)plStack_68;
    plStack_68[1] = (longlong)plStack_68;
    plStack_68[2] = (longlong)plStack_68;
    *(undefined2 *)(plStack_68 + 3) = 0x101;
    FUN_140003180((int)param_2 >> 4 & 0xffff,0,lStack_78);
    iVar14 = 0;
    iVar6 = func_0x0001400058dc();
    if (0 < iVar6) {
      do {
        uVar8 = func_0x0001400058e8(iVar14);
        uVar7 = func_0x000140005906(uVar8);
        uVar18 = (longlong)(int)param_2 + uVar7 >> 4;
        func_0x0001400058f4(uVar8,uVar18);
        plVar3 = plStack_68;
        uVar7 = uVar7 >> 4;
        plVar13 = (longlong *)plStack_68[1];
        uStack_40 = uStack_40 & 0xffffffff00000000;
        cVar4 = *(char *)((longlong)plVar13 + 0x19);
        plStack_48 = plVar13;
        plVar10 = plStack_68;
        while (plVar2 = plVar13, cVar4 == '\0') {
          uStack_40._4_4_ = (uint)(uStack_40 >> 0x20);
          if ((ulonglong)plVar2[4] < uVar7) {
            uStack_40 = (ulonglong)uStack_40._4_4_ << 0x20;
            plVar13 = plVar2 + 2;
          }
          else {
            uStack_40 = CONCAT44(uStack_40._4_4_,1);
            plVar10 = plVar2;
            plVar13 = plVar2;
          }
          cVar4 = *(char *)(*plVar13 + 0x19);
          plVar13 = (longlong *)*plVar13;
          plStack_48 = plVar2;
        }
        if ((*(char *)((longlong)plVar10 + 0x19) != '\0') || (uVar7 < (ulonglong)plVar10[4])) {
          if (lStack_60 == 0x555555555555555) {
            FUN_140002a80();
            pcVar1 = (code *)swi(3);
            uVar8 = (*pcVar1)();
            return uVar8;
          }
          pplStack_58 = &plStack_68;
          uStack_50 = 0;
          puVar9 = (undefined8 *)FUN_140005a64(0x30);
          puVar9[4] = uVar7;
          puVar9[5] = 0;
          *puVar9 = plVar3;
          puVar9[1] = plVar3;
          puVar9[2] = plVar3;
          *(undefined2 *)(puVar9 + 3) = 0;
          uStack_50 = 0;
          plVar10 = (longlong *)func_0x000140002820(&plStack_68,&plStack_48,puVar9);
        }
        plVar10[5] = uVar18;
        func_0x00014000590c(uVar8);
        iVar14 = iVar14 + 1;
        iVar6 = func_0x0001400058dc();
      } while (iVar14 < iVar6);
    }
    lVar11 = func_0x00014000593c();
    iVar6 = *(int *)(lVar11 + 0x44);
    if (iVar6 < *(int *)(lVar11 + 0x48)) {
      do {
        iVar14 = func_0x000140005978(iVar6);
        iVar15 = 0;
        if (0 < iVar14) {
          do {
            plStack_48 = (longlong *)0x0;
            uStack_40 = 0;
            cVar4 = func_0x00014000597e(&plStack_48,iVar6,iVar15);
            if (cVar4 == '\0') break;
            if (uStack_38 != 0xffffffffffffffff) {
              plVar13 = (longlong *)plStack_68[1];
              cVar4 = *(char *)((longlong)plVar13 + 0x19);
              plVar10 = plStack_68;
              while (cVar4 == '\0') {
                if ((ulonglong)plVar13[4] < uStack_38) {
                  plVar13 = plVar13 + 2;
                }
                else {
                  plVar10 = plVar13;
                }
                plVar13 = (longlong *)*plVar13;
                cVar4 = *(char *)((longlong)plVar13 + 0x19);
              }
              if ((*(char *)((longlong)plVar10 + 0x19) != '\0') ||
                 (uStack_38 < (ulonglong)plVar10[4])) {
                plVar10 = plStack_68;
              }
              if (plVar10 != plStack_68) {
                if (((cStack_30 == '\x03') &&
                    (puVar9 = (undefined8 *)func_0x0001400058e2(plStack_48),
                    puVar9 != (undefined8 *)0x0)) && ((longlong *)*puVar9 == plStack_48)) {
                  func_0x00014000596c(puVar9,iVar6,plVar10[5]);
                }
                else {
                  func_0x000140005966(plStack_48,iVar6,plVar10[5],cStack_30,1);
                }
              }
            }
            iVar15 = iVar15 + 1;
          } while (iVar15 < iVar14);
        }
        iVar6 = iVar6 + 1;
      } while (iVar6 < *(int *)(lVar11 + 0x48));
    }
    iVar6 = func_0x0001400058dc();
    if (0 < iVar6) {
      do {
        lVar12 = func_0x0001400058e8(iVar17);
        iVar6 = *(int *)(lVar11 + 0x44);
        if (iVar6 < *(int *)(lVar11 + 0x48)) {
          do {
            if (iVar6 != *(int *)(lVar11 + 0x50)) {
              lVar16 = (longlong)(iVar6 - *(int *)(lVar11 + 0x44));
              uVar7 = *(ulonglong *)(lVar12 + 0x38 + lVar16 * 8);
              if (uVar7 != 0xffffffffffffffff) {
                plVar13 = (longlong *)plStack_68[1];
                cVar4 = *(char *)((longlong)plVar13 + 0x19);
                plVar10 = plStack_68;
                while (cVar4 == '\0') {
                  if ((ulonglong)plVar13[4] < uVar7) {
                    plVar13 = plVar13 + 2;
                  }
                  else {
                    plVar10 = plVar13;
                  }
                  plVar13 = (longlong *)*plVar13;
                  cVar4 = *(char *)((longlong)plVar13 + 0x19);
                }
                if ((*(char *)((longlong)plVar10 + 0x19) != '\0') || (uVar7 < (ulonglong)plVar10[4])
                   ) {
                  plVar10 = plStack_68;
                }
                if (plVar10 != plStack_68) {
                  *(longlong *)(lVar12 + 0x38 + lVar16 * 8) = plVar10[5];
                }
              }
            }
            iVar6 = iVar6 + 1;
          } while (iVar6 < *(int *)(lVar11 + 0x48));
        }
        func_0x00014000590c(lVar12);
        iVar17 = iVar17 + 1;
        iVar6 = func_0x0001400058dc();
      } while (iVar17 < iVar6);
    }
    func_0x000140005876(0xc,uStack_70 >> 4);
    func_0x000140005876(0x5d,uStack_70);
    cVar4 = *(char *)(plStack_68[1] + 0x19);
    plVar13 = (longlong *)plStack_68[1];
    while (cVar4 == '\0') {
      FUN_140002170(&plStack_68,&plStack_68,plVar13[2]);
      plVar10 = (longlong *)*plVar13;
      func_0x000140005aa0(plVar13,0x30);
      plVar13 = plVar10;
      cVar4 = *(char *)((longlong)plVar10 + 0x19);
    }
    func_0x000140005aa0(plStack_68,0x30);
  }
  return 1;
}

