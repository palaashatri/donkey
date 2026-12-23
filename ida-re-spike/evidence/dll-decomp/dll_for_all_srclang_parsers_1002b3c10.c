// requested: for_all_srclang_parsers
// resolved: for_all_srclang_parsers @ 1002b3c10


longlong for_all_srclang_parsers(undefined8 *param_1,char param_2)

{
  longlong *plVar1;
  longlong lVar2;
  undefined8 uVar3;
  undefined *puVar4;
  ulonglong uVar5;
  longlong lVar6;
  longlong *plVar7;
  longlong lVar8;
  undefined **ppuVar9;
  undefined *puVar10;
  longlong lVar11;
  longlong lVar12;
  int iVar13;
  longlong lStackX_18;
  undefined8 uStackX_20;
  longlong lVar14;
  longlong lVar15;
  undefined *puStack_60;
  longlong lStack_58;
  undefined8 uStack_50;
  
                    /* 0x2b3c10  484  for_all_srclang_parsers */
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x740);
  lVar11 = plVar1[1];
  lVar14 = lVar11;
  lVar15 = lVar11;
  qmutex_lock(lVar11);
  lVar12 = 0;
  uStackX_20 = (ulonglong)uStackX_20._4_4_ << 0x20;
  lVar8 = plVar1[2];
  iVar13 = 0;
  if (plVar1[4] != 0) {
    do {
      lVar11 = lVar14;
      lVar14 = *(longlong *)(lVar12 + plVar1[3]);
      if (lVar14 != 0) {
        if (param_2 != '\0') {
          lVar6 = plVar1[1];
          uStackX_20 = lVar6;
          qmutex_lock(lVar6);
          uVar5 = 0;
          if (plVar1[4] != 0) {
            plVar7 = (longlong *)plVar1[3];
            do {
              if (*plVar7 == lVar14) {
                if (uVar5 != 0xffffffffffffffff) {
                  if (plVar1[2] != uVar5) {
                    plVar1[2] = uVar5;
                    *(undefined1 *)(plVar1 + 6) = 1;
                    uVar3 = *(undefined8 *)(*(longlong *)(plVar1[3] + uVar5 * 8) + 0x10);
                    lStackX_18 = -1;
                    FUN_100363aa0(&lStackX_18,*plVar1,&UNK_1019b7e80,0);
                    func_0x0001003639d0(&lStackX_18,*plVar1,0xffffffffffffffff,uVar3,0,0x53,lVar11,
                                        lVar8,lVar15);
                    FUN_1002b3510(plVar1);
                  }
                  qmutex_unlock(lVar6);
                  goto code_r0x0001002b3cc6;
                }
                break;
              }
              uVar5 = uVar5 + 1;
              plVar7 = plVar7 + 1;
            } while (uVar5 < (ulonglong)plVar1[4]);
          }
          qmutex_unlock(lVar6);
        }
code_r0x0001002b3cc6:
        uStackX_20 = (**(code **)*param_1)(param_1,lVar14);
        if ((int)uStackX_20 != 0) break;
      }
      iVar13 = iVar13 + 1;
      lVar12 = lVar12 + 8;
      lVar14 = lVar11;
    } while ((ulonglong)(longlong)iVar13 < (ulonglong)plVar1[4]);
    lVar14 = lVar11;
  }
  if (param_2 != '\0') {
    lVar8 = *(longlong *)(plVar1[3] + lVar8 * 8);
    lVar15 = plVar1[1];
    lVar12 = lVar15;
    qmutex_lock(lVar15);
    if (lVar8 == 0) {
      lVar8 = plVar1[1];
      lVar14 = lVar8;
      qmutex_lock(lVar8);
      if (plVar1[4] == 0) {
        qmutex_unlock(lVar8);
        uVar5 = 0xffffffffffffffff;
      }
      else {
        puStack_60 = (undefined *)0x0;
        lStack_58 = 0;
        uStack_50 = 0;
        netnode_check(&lStackX_18,&UNK_1019b7e80,0,0);
        if ((lStackX_18 == -1) ||
           (lVar6 = netnode_qsupstr(lStackX_18,&puStack_60,0xffffffffffffffff,0x53), lVar6 == -1)) {
          ppuVar9 = (undefined **)(*(longlong *)(*plVar1 + 0x668) + 0xc0);
          if (&puStack_60 != ppuVar9) {
            lVar2 = *(longlong *)(*(longlong *)(*plVar1 + 0x668) + 200);
            lVar6 = lVar2 + -1;
            if (lVar2 == 0) {
              lVar6 = 0;
            }
            if (lVar6 == 0) {
              lStack_58 = 0;
            }
            else {
              FUN_10002b4d0(&puStack_60,*ppuVar9);
            }
          }
        }
        puVar4 = puStack_60;
        uVar5 = 0;
        if (plVar1[4] != 0) {
          plVar7 = (longlong *)plVar1[3];
          do {
            puVar10 = &UNK_10198c24b;
            if (lStack_58 != 0) {
              puVar10 = puVar4;
            }
            iVar13 = func_0x0001015f0e32(*(undefined8 *)(*plVar7 + 0x10),puVar10);
            if (iVar13 == 0) {
              if (puVar4 != (undefined *)0x0) {
                lStack_58 = 0;
                func_0x0001003afc60(puVar4);
                puStack_60 = (undefined *)0x0;
                uStack_50 = 0;
              }
              qmutex_unlock(lVar8);
              goto code_r0x0001002b3ecf;
            }
            uVar5 = uVar5 + 1;
            plVar7 = plVar7 + 1;
          } while (uVar5 < (ulonglong)plVar1[4]);
        }
        if (puVar4 != (undefined *)0x0) {
          lStack_58 = 0;
          func_0x0001003afc60(puVar4);
          puStack_60 = (undefined *)0x0;
          uStack_50 = 0;
        }
        qmutex_unlock(lVar8);
        uVar5 = 0;
      }
code_r0x0001002b3ecf:
      if (uVar5 != 0xffffffffffffffff) {
        if (plVar1[2] != uVar5) {
          plVar1[2] = uVar5;
          *(undefined1 *)(plVar1 + 6) = 1;
          uVar3 = *(undefined8 *)(*(longlong *)(plVar1[3] + uVar5 * 8) + 0x10);
          lStackX_18 = -1;
          FUN_100363aa0(&lStackX_18,*plVar1,&UNK_1019b7e80,0);
          func_0x0001003639d0(&lStackX_18,*plVar1,0xffffffffffffffff,uVar3,0,0x53,lVar14,lVar12);
          FUN_1002b3510(plVar1);
        }
        qmutex_unlock(lVar15);
        goto code_r0x0001002b3fae;
      }
    }
    else {
      uVar5 = 0;
      if (plVar1[4] != 0) {
        plVar7 = (longlong *)plVar1[3];
        do {
          if (*plVar7 == lVar8) goto code_r0x0001002b3ecf;
          uVar5 = uVar5 + 1;
          plVar7 = plVar7 + 1;
        } while (uVar5 < (ulonglong)plVar1[4]);
      }
    }
    qmutex_unlock(lVar15);
  }
code_r0x0001002b3fae:
  qmutex_unlock(lVar11);
  return (longlong)(int)uStackX_20;
}

