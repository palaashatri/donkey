// requested: 0x180008840
// resolved: FUN_180008840 @ 180008840


void FUN_180008840(longlong param_1)

{
  code *pcVar1;
  char cVar2;
  int iVar3;
  longlong lVar4;
  longlong lVar5;
  ulonglong uVar6;
  ulonglong uVar7;
  undefined *puVar8;
  undefined *puVar9;
  undefined8 uVar10;
  longlong *plVar11;
  ulonglong uVar12;
  ulonglong uVar13;
  longlong *plVar14;
  longlong lVar15;
  bool bVar16;
  undefined8 uStack_98;
  undefined2 uStack_90;
  uint uStack_8c;
  longlong *plStack_88;
  longlong lStack_80;
  ulonglong uStack_78;
  ulonglong uStack_70;
  longlong lStack_68;
  undefined8 uStack_60;
  undefined *puStack_58;
  ulonglong uStack_50;
  undefined8 uStack_48;
  
  if (*(char *)(param_1 + 0x20a) == '\0') {
    func_0x000180014297(&UNK_18001cd04,1,&UNK_1800180e0,3,0,0,0,param_1);
    lVar4 = func_0x0001800142c7(&UNK_18001cd04);
    uStack_70 = 0;
    lStack_68 = 0;
    uStack_60 = 0;
    if (lVar4 != 0) {
      lVar5 = func_0x0001800154f0(lVar4);
      lVar15 = lVar5 + 1;
      uVar6 = 0;
      if (lVar15 != 0) {
        uVar6 = func_0x000180014141(&uStack_70,0,lVar15,1);
        uStack_70 = uVar6;
      }
      lStack_68 = lVar15;
      func_0x0001800154d2(uVar6,lVar4,lVar5);
      *(undefined1 *)(uStack_70 + lVar5) = 0;
    }
    plStack_88 = (longlong *)0x0;
    lStack_80 = 0;
    uStack_78 = 0;
    lVar4 = lStack_68 + -1;
    if (lStack_68 == 0) {
      lVar4 = 0;
    }
    uVar13 = lVar4 + uStack_70;
    uVar6 = uStack_70;
    while (uVar6 < uVar13) {
      uVar7 = func_0x0001800154a8(uVar6,&UNK_18001cd0c);
      uVar12 = uVar13;
      if (uVar7 != 0) {
        uVar12 = uVar7;
      }
      lVar4 = uVar12 - uVar6;
      if (uStack_78 < lStack_80 + 1U) {
        plStack_88 = (longlong *)func_0x000180014141(&plStack_88,plStack_88,lStack_80 + 1U,0x18);
      }
      plVar11 = plStack_88 + lStack_80 * 3;
      *plVar11 = 0;
      plVar11[1] = 0;
      plVar11[2] = 0;
      lStack_80 = lStack_80 + 1;
      lVar15 = plVar11[1] + -1;
      if (plVar11[1] == 0) {
        lVar15 = 0;
      }
      uVar12 = lVar15 + 1 + lVar4;
      if ((ulonglong)plVar11[2] < uVar12) {
        lVar5 = func_0x000180014141(plVar11,*plVar11,uVar12,1);
        *plVar11 = lVar5;
      }
      plVar11[1] = uVar12;
      *(undefined1 *)(lVar15 + lVar4 + *plVar11) = 0;
      func_0x0001800154d2(*plVar11 + lVar15,uVar6,lVar4);
      uVar6 = uVar7 + 1;
      if (uVar7 == 0) {
        uVar6 = uVar13;
      }
    }
    lVar4 = lStack_68 + -1;
    if (lStack_68 == 0) {
      lVar4 = 0;
    }
    if ((lVar4 != 0) && (iVar3 = strncmp((uStack_70 - 1) + lVar4,&UNK_18001cd0c,1), iVar3 == 0)) {
      if (uStack_78 < lStack_80 + 1U) {
        plStack_88 = (longlong *)func_0x000180014141(&plStack_88,plStack_88,lStack_80 + 1U,0x18);
      }
      plStack_88[lStack_80 * 3] = 0;
      plStack_88[lStack_80 * 3 + 1] = 0;
      plStack_88[lStack_80 * 3 + 2] = 0;
      lStack_80 = lStack_80 + 1;
    }
    plVar11 = plStack_88 + lStack_80 * 3;
    lVar4 = lStack_80;
    for (plVar14 = plStack_88; lStack_80 = lVar4, plVar14 != plVar11; plVar14 = plVar14 + 3) {
      lVar4 = plVar14[1];
      puVar8 = &UNK_18001ce12;
      if (lVar4 != 0) {
        puVar8 = (undefined *)*plVar14;
      }
      iVar3 = func_0x0001800154ea(puVar8,&UNK_18001cd10);
      if (iVar3 == 0) {
        uStack_98 = 0;
        uStack_90 = 0;
        uStack_8c = 0;
        func_0x00018001414d(0x62,&uStack_98,0x10);
        uStack_98 = CONCAT62(uStack_98._2_6_,0x306);
        cVar2 = func_0x000180014153(3,4);
        if (cVar2 != '\0') {
          uVar6 = uStack_98 & 0xfffffffffffffdff;
          uStack_98._0_2_ = (ushort)uVar6 | 0x100;
          uStack_98._3_5_ = (undefined5)(uVar6 >> 0x18);
          uStack_98._0_3_ = CONCAT12(4,(ushort)uStack_98);
        }
        uStack_8c = FUN_180007c80();
        if (((uStack_8c & 0xffffff0f) == 0) && (uStack_8c != 0xc0)) {
          uStack_98._0_2_ = CONCAT11((byte)uStack_8c | uStack_98._1_1_ & 0xf,(undefined1)uStack_98);
          uStack_8c = 0;
        }
        else {
          uStack_98 = uStack_98 & 0xffffffffffff0fff | 0xc000;
        }
        func_0x0001800142f1(&uStack_98,1,0);
      }
      else {
        puVar8 = &UNK_18001ce12;
        if (lVar4 != 0) {
          puVar8 = (undefined *)*plVar14;
        }
        iVar3 = func_0x0001800154ea(puVar8,&UNK_1800183c0);
        if (iVar3 == 0) {
          *(undefined1 *)(param_1 + 0x206) = 0;
        }
        else {
          puVar8 = &UNK_18001ce12;
          if (lVar4 != 0) {
            puVar8 = (undefined *)*plVar14;
          }
          iVar3 = func_0x0001800154ea(puVar8,&UNK_18001cd18);
          if (iVar3 == 0) {
            *(undefined1 *)(param_1 + 0x207) = 0;
          }
          else {
            puVar8 = &UNK_18001ce12;
            if (lVar4 != 0) {
              puVar8 = (undefined *)*plVar14;
            }
            iVar3 = func_0x0001800154ea(puVar8,&UNK_18001cd28);
            if (iVar3 == 0) {
              *(undefined4 *)(param_1 + 0x214) = 2;
            }
            else {
              puVar8 = &UNK_18001ce12;
              if (lVar4 != 0) {
                puVar8 = (undefined *)*plVar14;
              }
              iVar3 = func_0x0001800154ea(puVar8,&UNK_18001cd38);
              if (iVar3 == 0) {
                *(undefined4 *)(param_1 + 0x214) = 1;
              }
              else {
                puVar8 = &UNK_18001ce12;
                if (lVar4 != 0) {
                  puVar8 = (undefined *)*plVar14;
                }
                iVar3 = func_0x0001800154ea(puVar8,&UNK_18001cd48);
                if (iVar3 == 0) {
                  *(undefined1 *)(param_1 + 0x208) = 1;
                }
                else {
                  puVar8 = &UNK_18001ce12;
                  if (lVar4 != 0) {
                    puVar8 = (undefined *)*plVar14;
                  }
                  iVar3 = func_0x0001800154ea(puVar8,&UNK_18001cd58);
                  if (iVar3 == 0) {
                    *(undefined1 *)(param_1 + 0x209) = 0;
                  }
                  else {
                    puVar8 = &UNK_18001ce12;
                    if (lVar4 != 0) {
                      puVar8 = (undefined *)*plVar14;
                    }
                    lVar4 = func_0x0001800154a8(puVar8,&UNK_18001cd78);
                    if ((lVar4 == 0) || (lVar4 - (longlong)puVar8 == -1)) {
code_r0x000180008e74:
                      uVar10 = func_0x000180005e90(plVar14);
                      FUN_180007150(&UNK_18001cde8,uVar10);
                      pcVar1 = (code *)swi(3);
                      (*pcVar1)();
                      return;
                    }
                    lVar4 = plVar14[1];
                    uVar6 = lVar4 - 1;
                    if (lVar4 == 0) {
                      uVar6 = 0;
                    }
                    uVar13 = 0xc;
                    if (uVar6 < 0xd) {
                      uVar13 = uVar6;
                    }
                    puVar8 = &UNK_18001ce12;
                    if (lVar4 != 0) {
                      puVar8 = (undefined *)*plVar14;
                    }
                    lVar4 = uVar6 - uVar13;
                    puStack_58 = (undefined *)0x0;
                    uStack_50 = 0;
                    uStack_48 = 0;
                    if (lVar4 != 0) {
                      uVar6 = lVar4 + 1;
                      if (uVar6 != 0) {
                        puStack_58 = (undefined *)func_0x000180014141(&puStack_58,0,uVar6,1);
                      }
                      uStack_50 = uVar6;
                      func_0x0001800154d2(puStack_58,puVar8 + uVar13,lVar4);
                      puStack_58[lVar4] = 0;
                    }
                    uVar6 = uStack_50;
                    puVar8 = puStack_58;
                    bVar16 = uStack_50 != 0;
                    puVar9 = &UNK_18001ce12;
                    if (uStack_50 != 0) {
                      puVar9 = puStack_58;
                    }
                    iVar3 = func_0x0001800154ea(puVar9,&UNK_18001cd88);
                    if ((iVar3 == 0) || (uVar6 < 2)) {
                      iVar3 = 0x75;
                    }
                    else {
                      puVar9 = &UNK_18001ce12;
                      if (bVar16) {
                        puVar9 = puVar8;
                      }
                      iVar3 = func_0x0001800154ea(puVar9,&UNK_18001cd8c);
                      if (iVar3 != 0) {
                        uVar10 = func_0x000180005e90(plVar14);
                        FUN_180007150(&UNK_18001cda0,uVar10);
                        goto code_r0x000180008e74;
                      }
                      iVar3 = 0x67;
                    }
                    *(int *)(param_1 + 0x16c) = iVar3;
                    uVar10 = 0x75;
                    if (iVar3 == 0x75) {
                      uVar10 = 200;
                    }
                    FUN_18000ec60(param_1,uVar10);
                    FUN_180013c10(param_1,*(undefined4 *)(param_1 + 0x16c));
                    if (puStack_58 != (undefined *)0x0) {
                      uStack_50 = 0;
                      func_0x000180014129();
                    }
                  }
                }
              }
            }
          }
        }
      }
      lVar4 = lStack_80;
    }
    *(undefined1 *)(param_1 + 0x20a) = 1;
    if (plStack_88 != (longlong *)0x0) {
      if (lVar4 != 0) {
        lVar15 = 0;
        do {
          plVar11 = (longlong *)((longlong)plStack_88 + lVar15);
          if (*plVar11 != 0) {
            plVar11[1] = 0;
            func_0x000180014129();
            *plVar11 = 0;
            plVar11[2] = 0;
          }
          lVar15 = lVar15 + 0x18;
          lVar4 = lVar4 + -1;
        } while (lVar4 != 0);
      }
      lStack_80 = 0;
      func_0x000180014129(plStack_88);
      plStack_88 = (longlong *)0x0;
      uStack_78 = 0;
    }
    if (uStack_70 != 0) {
      lStack_68 = 0;
      func_0x000180014129();
    }
  }
  return;
}

