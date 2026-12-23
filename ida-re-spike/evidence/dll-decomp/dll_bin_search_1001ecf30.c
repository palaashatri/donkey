// requested: bin_search
// resolved: bin_search @ 1001ecf30


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

ulonglong bin_search(ulonglong param_1,ulonglong param_2,longlong *param_3,uint param_4,
                    ulonglong *param_5)

{
  char cVar1;
  byte bVar2;
  int iVar3;
  uint uVar4;
  int iVar5;
  undefined4 uVar6;
  ulonglong uVar7;
  ulonglong uVar8;
  byte bVar9;
  ulonglong uVar10;
  longlong *plVar11;
  ulonglong uVar12;
  undefined8 *puVar13;
  longlong lVar14;
  undefined8 uVar15;
  ulonglong uVar16;
  ulonglong uVar17;
  longlong lVar18;
  uint uVar19;
  ulonglong uVar20;
  ulonglong uStackX_8;
  byte bStack_d8;
  byte abStack_d7 [3];
  uint uStack_d4;
  undefined8 uStack_d0;
  uint uStack_c8;
  longlong *plStack_c0;
  ulonglong uStack_b8;
  ulonglong uStack_b0;
  ulonglong uStack_a8;
  ulonglong uStack_a0;
  undefined8 uStack_98;
  ulonglong uStack_90;
  longlong lStack_88;
  longlong lStack_80;
  ulonglong uStack_78;
  undefined8 uStack_70;
  ulonglong uStack_68;
  ulonglong uStack_60;
  ulonglong uStack_58;
  
                    /* 0x1ecf30  94  bin_search */
  lStack_88 = lRam0000000101fddb40;
  if ((param_2 <= param_1) || (uVar16 = param_3[1], uVar16 == 0)) {
    return 0xffffffffffffffff;
  }
  uVar20 = 0;
  lStack_80 = 0;
  uStack_78 = 0;
  uStack_70 = 0;
  uStack_90 = uVar16;
  lStack_80 = qvector_reserve(&lStack_80,0,uVar16,8);
  func_0x0001015f0dcc(lStack_80 + uStack_78 * 8,0,(uVar16 - uStack_78) * 8);
  uStack_78 = uVar16;
  iVar3 = nbits(param_1);
  uVar4 = (int)(iVar3 + 7 + (iVar3 + 7 >> 0x1f & 7U)) >> 3;
  uVar12 = CONCAT71((int7)(param_1 >> 8),1);
  uStack_d4 = (uint)uVar12;
  uStack_a8 = 0xffffffffffffffff;
  uVar16 = 0xffffffffffffffff;
  uStack_98 = 0xffffffffffffffff;
  uVar10 = 0;
  uStack_a0 = 0;
  uStack_d0 = 0;
  uStack_c8 = uVar4;
  bStack_d8 = getinf_flag(3,0x40);
  while( true ) {
    bVar2 = (byte)uVar12;
    plVar11 = (longlong *)(*param_3 + uVar20);
    if ((plVar11[4] == 0) || (plVar11[4] == plVar11[1])) {
      uVar16 = 0;
      if (bStack_d8 == 0) {
        iVar3 = 0;
      }
      else {
        iVar3 = uVar4 - 1;
      }
      uVar12 = (ulonglong)iVar3;
      if (uVar12 < (ulonglong)plVar11[1]) {
        uVar17 = uVar12;
        do {
          if (plVar11[4] == 0) {
            bVar2 = 0xff;
          }
          else {
            bVar2 = *(byte *)(uVar12 + plVar11[3]);
          }
          iVar3 = func_0x0001003b7850(bVar2);
          if (*(byte *)(uVar12 + *plVar11) == 0xff) {
            iVar5 = 0;
          }
          else {
            iVar5 = func_0x0001003b7850(*(byte *)(uVar12 + *plVar11) & bVar2);
          }
          uVar10 = (longlong)iVar5 + (longlong)iVar3 * 4;
          if (uVar16 < uVar10) {
            uVar16 = uVar10;
            uVar17 = uVar12;
          }
          uVar12 = uVar12 + (longlong)(int)uStack_c8;
        } while (uVar12 < (ulonglong)plVar11[1]);
        bVar2 = (byte)uStack_d4;
      }
      else {
        uVar17 = 0xffffffffffffffff;
        uStack_a0 = uVar10;
        uStack_d0 = uVar20;
      }
      uVar16 = uStack_98;
    }
    else {
      uVar17 = 0xffffffffffffffff;
      uStack_a0 = uVar10;
      uStack_d0 = uVar20;
    }
    *(ulonglong *)(lStack_80 + uStack_a0 * 8) = uVar17;
    uVar12 = (ulonglong)bVar2;
    if (plVar11[7] != 0) {
      uVar12 = 0;
    }
    uStack_d4 = (uint)uVar12;
    if ((ulonglong)plVar11[1] < uStack_a8) {
      uVar16 = uStack_a0;
      uStack_a8 = plVar11[1];
      uStack_98 = uStack_a0;
    }
    uVar10 = uStack_a0 + 1;
    uVar20 = uStack_d0 + 0x50;
    uStack_a0 = uVar10;
    uStack_d0 = uVar20;
    if (uStack_90 <= uVar10) break;
    uVar4 = uStack_c8;
  }
  uVar4 = param_4 & 0x10;
  uStack_d4 = uVar4;
  if (uStack_a8 == 0) {
    if (param_5 != (ulonglong *)0x0) {
      *param_5 = uVar16;
    }
    if (uVar4 == 0) {
      cVar1 = is_mapped(param_1);
      uVar7 = param_1;
      if ((cVar1 != '\0') || (uVar7 = next_addr(param_1), uVar7 < param_2))
      goto code_r0x0001001ed6a1;
    }
    else {
      uVar7 = param_2 - 1;
      cVar1 = is_mapped(uVar7);
      if (cVar1 == '\0') {
        uVar7 = func_0x00010007e420(uVar7);
      }
      if (param_1 <= uVar7) goto code_r0x0001001ed6a1;
    }
    uVar7 = 0xffffffffffffffff;
  }
  else {
    uVar19 = param_4 | 1;
    if ((char)uVar12 == '\0') {
      uVar19 = param_4;
    }
    uStack_d0 = CONCAT44((int)(uVar20 >> 0x20),uVar19);
    uStack_98 = CONCAT44(uStack_98._4_4_,uVar19) & 0xffffffff00000002;
    if ((uVar19 & 2) == 0) {
      (*_callui)(0x19);
    }
    uVar16 = uStack_78;
    uStack_68 = 0;
    plStack_c0 = (longlong *)0x0;
    uStack_b8 = 0;
    uStack_b0 = 0;
    if (uStack_78 != 0) {
      lVar18 = uStack_78 * 8;
      plStack_c0 = (longlong *)qalloc_or_throw(lVar18);
      uStack_b0 = uVar16;
      func_0x0001015f0de4(plStack_c0,lStack_80,lVar18);
      uStack_b8 = uVar16;
      uVar4 = uStack_d4;
    }
    lVar18 = lStack_88;
    uVar7 = 0xffffffffffffffff;
    uStack_a8 = 0xffffffffffffffff;
    uStack_60 = param_1;
    uStack_58 = param_2;
    uVar16 = FUN_1001e97a0(*(undefined8 *)(lStack_88 + 0x668),&uStack_60,uVar19,param_3,&plStack_c0,
                           &bStack_d8);
    if (uVar16 != 0xffffffffffffffff) {
      do {
        if (bStack_d8 != 0) {
          uVar7 = uVar16;
          break;
        }
        FUN_10006cba0(*(undefined8 *)(lVar18 + 0x668),abStack_d7,uVar16);
        uStack_a0 = CONCAT44(uStack_a0._4_4_,(uint)abStack_d7[0]);
        if ((uVar19 & 1) == 0) {
          uVar6 = toupper(abStack_d7[0]);
          uStack_a0 = CONCAT44(uStack_a0._4_4_,uVar6);
        }
        uVar12 = 0;
        uVar10 = uStack_90;
        if (uStack_90 != 0) {
          lVar18 = 0;
          do {
            uVar20 = plStack_c0[uVar12];
            if (uVar20 != 0xffffffffffffffff) {
              plVar11 = (longlong *)(*param_3 + lVar18);
              bVar2 = *(byte *)(uVar20 + *plVar11);
              if ((uVar19 & 1) == 0) {
                bVar2 = toupper(bVar2);
                uVar10 = uStack_90;
              }
              if ((plVar11[4] == 0) ||
                 ((bVar9 = *(byte *)((longlong)(int)uVar20 + plVar11[3]), (uStack_d0 & 0x20) == 0 &&
                  (bVar9 != 0)))) {
                bVar9 = 0xff;
              }
              if ((bVar9 & (bVar2 ^ (byte)uStack_a0)) == 0) {
                if ((uVar20 / uStack_c8 <= uVar16) &&
                   ((uVar20 = uVar16 - uVar20 / uStack_c8, uStack_d4 != 0 || (param_1 <= uVar20))))
                {
                  uVar17 = plVar11[1] + uVar20;
                  if (uStack_d4 == 0) {
                    if (uVar20 < uVar7) goto code_r0x0001001ed38d;
                  }
                  else {
                    if (param_2 < uVar17) goto code_r0x0001001ed3ee;
                    if (uVar20 <= uVar7) {
                      if (uVar7 != 0xffffffffffffffff) goto code_r0x0001001ed3da;
                    }
code_r0x0001001ed38d:
                    if (param_1 <= uVar20) {
                      if (uVar17 <= param_2) {
                        if (uVar20 < param_2) {
                          if (uVar20 < uVar17) {
                            lVar14 = 0;
                            if (plVar11[4] != 0) {
                              lVar14 = plVar11[3];
                            }
                            cVar1 = FUN_1001e8b50(*(undefined8 *)(lStack_88 + 0x668),uVar20,*plVar11
                                                  ,lVar14,plVar11[1],uStack_d0 & 0xffffffff);
                            uVar10 = uStack_90;
                            if (cVar1 == '\0') goto code_r0x0001001ed3ee;
                            uVar7 = uVar20;
                            uStack_a8 = uVar12;
                          }
                        }
                      }
                    }
                  }
code_r0x0001001ed3da:
                  plStack_c0[uVar12] = -1;
                  uVar10 = uStack_90;
                }
              }
            }
code_r0x0001001ed3ee:
            uVar12 = uVar12 + 1;
            lVar18 = lVar18 + 0x50;
          } while (uVar12 < uVar10);
          uVar4 = uStack_d4;
        }
        uVar12 = uStack_78;
        if (uVar4 == 0) {
          uVar20 = uVar16 + 1;
          uVar17 = param_2;
        }
        else {
          uVar20 = param_1;
          uVar17 = uVar16;
        }
        if (uVar7 != 0xffffffffffffffff) {
          iVar3 = 0;
          plVar11 = plStack_c0;
          if (plStack_c0 != plStack_c0 + uStack_b8) {
            do {
              iVar5 = iVar3 + 1;
              if (*plVar11 == -1) {
                iVar5 = iVar3;
              }
              plVar11 = plVar11 + 1;
              iVar3 = iVar5;
            } while (plVar11 != plStack_c0 + uStack_b8);
            if (iVar5 != 0) {
              uVar12 = 0;
              if (uVar4 == 0) {
                uVar17 = 0;
                if (uVar10 != 0) {
                  do {
                    if (plStack_c0[uVar12] != -1) {
                      uVar8 = plStack_c0[uVar12] + uVar7;
                      if (uVar17 < uVar8) {
                        uVar17 = uVar8;
                      }
                    }
                    uVar12 = uVar12 + 1;
                  } while (uVar12 < uVar10);
                  if (param_2 < uVar17) {
                    uVar17 = param_2;
                  }
                }
              }
              else {
                uVar20 = 0xffffffffffffffff;
                if (uVar10 != 0) {
                  do {
                    if (plStack_c0[uVar12] != -1) {
                      uVar8 = uVar7 + 1 + plStack_c0[uVar12];
                      if (uVar8 < uVar20) {
                        uVar20 = uVar8;
                      }
                    }
                    uVar12 = uVar12 + 1;
                  } while (uVar12 < uVar10);
                }
                if (uVar20 < param_1) {
                  uVar20 = param_1;
                }
              }
              goto code_r0x0001001ed547;
            }
          }
          uVar19 = (uint)uStack_d0;
          goto code_r0x0001001ed5ea;
        }
        plVar11 = (longlong *)0x0;
        uVar10 = 0;
        if (uStack_78 != 0) {
          lVar18 = uStack_78 * 8;
          plVar11 = (longlong *)qalloc_or_throw(lVar18);
          func_0x0001015f0de4(plVar11,lStack_80,lVar18);
          uVar10 = uVar12;
        }
        if (plStack_c0 != (longlong *)0x0) {
          uStack_b8 = 0;
          func_0x0001003afc60();
        }
        uVar4 = uStack_d4;
        plStack_c0 = plVar11;
        uStack_b8 = uVar10;
        uStack_b0 = uVar10;
code_r0x0001001ed547:
        uVar10 = uStack_d0;
        uVar19 = (uint)uStack_d0;
        if ((uStack_d0 & 8) == 0) {
          lVar18 = uVar16 - uStack_68;
          if (lVar18 < 0) {
            lVar18 = uStack_68 - uVar16;
          }
          if (0xffff < lVar18) {
            show_auto(uVar16,0);
            uStack_68 = uVar16;
          }
        }
        if ((int)uStack_98 == 0) {
          cVar1 = (*_callui)(0x1b);
          if (cVar1 != '\0') break;
        }
        lVar18 = lStack_88;
        uStack_60 = uVar20;
        uStack_58 = uVar17;
        uVar16 = FUN_1001e97a0(*(undefined8 *)(lStack_88 + 0x668),&uStack_60,uVar10 & 0xffffffff,
                               param_3,&plStack_c0,&bStack_d8);
      } while (uVar16 != 0xffffffffffffffff);
      if (uVar7 != 0xffffffffffffffff) {
code_r0x0001001ed5ea:
        if (param_5 != (ulonglong *)0x0) {
          iVar3 = 0;
          uVar16 = uStack_a8;
          if (uStack_a8 != 0) {
            uVar10 = 0;
            lVar18 = 0;
            do {
              uVar15 = 0;
              if ((ulonglong)param_3[1] <= uVar10) {
                uVar7 = 0xffffffffffffffff;
                goto code_r0x0001001ed684;
              }
              puVar13 = (undefined8 *)(*param_3 + lVar18);
              if (puVar13[1] + uVar7 <= param_2) {
                if (puVar13[4] != 0) {
                  uVar15 = puVar13[3];
                }
                cVar1 = FUN_1001e8b50(*(undefined8 *)(lStack_88 + 0x668),uVar7,*puVar13,uVar15,
                                      puVar13[1],uVar19);
                if (cVar1 != '\0') {
                  uVar16 = (ulonglong)iVar3;
                  break;
                }
                uVar16 = uStack_a8;
              }
              iVar3 = iVar3 + 1;
              uVar10 = uVar10 + 1;
              lVar18 = lVar18 + 0x50;
            } while ((ulonglong)(longlong)iVar3 < uVar16);
          }
          *param_5 = uVar16;
        }
      }
    }
code_r0x0001001ed684:
    if (plStack_c0 != (longlong *)0x0) {
      uStack_b8 = 0;
      func_0x0001003afc60();
      plStack_c0 = (longlong *)0x0;
      uStack_b0 = 0;
    }
  }
code_r0x0001001ed6a1:
  if (lStack_80 != 0) {
    uStack_78 = 0;
    func_0x0001003afc60();
  }
  return uVar7;
}

