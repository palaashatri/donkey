// requested: apply_callee_tinfo
// resolved: apply_callee_tinfo @ 100270790


ulonglong apply_callee_tinfo(longlong param_1,undefined8 param_2)

{
  ushort uVar1;
  longlong *plVar2;
  longlong lVar3;
  int iVar4;
  char cVar5;
  byte bVar6;
  uint uVar7;
  undefined4 uVar8;
  ulonglong uVar9;
  longlong *plVar10;
  longlong lVar11;
  longlong lVar12;
  int iVar13;
  int iVar14;
  int *piVar15;
  longlong lVar16;
  int *piVar17;
  longlong lVar18;
  uint auStackX_20 [2];
  longlong lStack_118;
  longlong lStack_110;
  undefined8 uStack_108;
  longlong lStack_100;
  undefined8 uStack_f8;
  longlong lStack_f0;
  longlong lStack_e8;
  undefined8 uStack_e0;
  undefined *puStack_d8;
  longlong *plStack_d0;
  int *piStack_c8;
  undefined8 uStack_c0;
  longlong lStack_b8;
  int *piStack_a8;
  ulonglong uStack_a0;
  undefined8 uStack_98;
  undefined8 uStack_90;
  undefined8 uStack_88;
  undefined4 auStack_80 [2];
  undefined8 uStack_78;
  longlong lStack_70;
  longlong lStack_68;
  undefined8 uStack_60;
  undefined8 uStack_58;
  undefined1 uStack_50;
  longlong lStack_48;
  
                    /* 0x270790  53  apply_callee_tinfo */
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  lVar18 = 0;
  uVar9 = getinf(10);
  if ((uVar9 & 0xc00) == 0) {
code_r0x000100263348:
    return uVar9 & 0xffffffffffffff00;
  }
  plVar10 = (longlong *)get_func(param_1);
  uVar9 = 0;
  if (plVar10 == (longlong *)0x0) goto code_r0x000100263348;
  FUN_1000d85f0(&uStack_f8,param_2);
  piStack_a8 = (int *)0x0;
  uStack_a0 = 0;
  uStack_98 = 0;
  uStack_90 = 0;
  uStack_88 = 0;
  auStack_80[0] = 0;
  uStack_78 = 0;
  lStack_70 = 0;
  lStack_68 = 0;
  uStack_60 = 0;
  uStack_58 = 0;
  uStack_50 = 0x10;
  cVar5 = get_tinfo_details(uStack_f8,0xc,&piStack_a8);
  if ((cVar5 == '\0') || (uStack_a0 == 0)) {
    bVar6 = 0;
    goto code_r0x0001002632c6;
  }
  iVar14 = 0;
  uVar9 = 0;
  do {
    FUN_10026e030(piStack_a8 + uVar9 * 0x14 + 0x10);
    iVar14 = iVar14 + 1;
    uVar9 = (ulonglong)iVar14;
  } while (uVar9 < uStack_a0);
  lStack_118 = 0;
  lStack_110 = 0;
  uStack_108 = 0;
  uVar7 = FUN_1001da070(*plVar2,10);
  if ((uVar7 >> 0xb & 1) != 0) {
    puStack_d8 = &UNK_1019b3358;
    plStack_d0 = &lStack_118;
    piStack_c8 = (int *)0x0;
    uStack_c0 = CONCAT44(uStack_c0._4_4_,0xffffffff);
    if (uStack_a0 != 0) {
      lVar16 = 0;
      uVar9 = uStack_a0;
      do {
        piVar15 = (int *)((longlong)piStack_a8 + lVar16);
        if (*piVar15 != 1) {
          iVar14 = *piVar15;
          piVar17 = piVar15;
          piStack_c8 = piVar15;
          if (iVar14 == 2) {
            if ((*(undefined8 **)(piVar15 + 2))[1] != 0) {
              piVar17 = (int *)**(undefined8 **)(piVar15 + 2);
              iVar14 = *piVar17;
              goto code_r0x000100262e1a;
            }
code_r0x000100262e24:
            uStack_c0 = CONCAT44(uStack_c0._4_4_,0xffffffff);
          }
          else {
code_r0x000100262e1a:
            if (iVar14 == 3) {
code_r0x000100262e4b:
              uVar1 = *(ushort *)(piVar17 + 2);
            }
            else {
              if (iVar14 != 4) goto code_r0x000100262e24;
              cVar5 = getinf_flag(3,0x20);
              if (cVar5 == '\0') goto code_r0x000100262e4b;
              uVar1 = *(ushort *)((longlong)piVar17 + 10);
            }
            uStack_c0 = CONCAT44(uStack_c0._4_4_,(uint)uVar1);
          }
          uVar8 = func_0x0001000e1ea0(0,*(undefined8 *)(piVar15 + 0x10),0);
          for_all_arglocs(&puStack_d8,piVar15,uVar8,0);
        }
        lVar16 = lVar16 + 0x50;
        uVar9 = uVar9 - 1;
      } while (uVar9 != 0);
    }
  }
  if ((lStack_110 == 0) && (uVar7 = FUN_1001da070(*plVar2,10), (uVar7 >> 10 & 1) == 0)) {
    bVar6 = 0;
  }
  else {
    FUN_10026c1c0(&lStack_f0,&piStack_a8);
    if ((*(uint *)(plVar2[2] + 8) & 0x200000) == 0) {
code_r0x000100262f47:
      lStack_48 = lStack_70;
      iVar14 = FUN_1002664e0(*plVar2,param_1);
      lVar16 = FUN_100253320(plVar2,plVar10,param_1);
      lVar16 = iVar14 + lVar16;
      puStack_d8 = (undefined *)0x0;
      plStack_d0 = (longlong *)CONCAT44(plStack_d0._4_4_,0xffffffff);
      piStack_c8 = (int *)0x0;
      uStack_c0 = 0;
      if (param_1 == -1) {
        lStack_b8 = *plVar10;
      }
      else {
        lStack_b8 = param_1;
      }
      lStack_100 = lVar16;
      cVar5 = func_tail_iterator_set(&puStack_d8,plVar10,param_1);
      if (cVar5 != '\0') {
        while ((lStack_110 != 0 || (uVar7 = FUN_1001da070(*plVar2,10), (uVar7 >> 10 & 1) != 0))) {
          lVar12 = lStack_b8;
          lVar11 = FUN_1002532d0(plVar2,plVar10,lStack_b8);
          lVar12 = FUN_100253320(plVar2,plVar10,lVar12);
          if ((lStack_48 <= lVar12 - lVar16) && (lStack_110 == 0)) break;
          cVar5 = func_item_iterator_prev(&puStack_d8,&UNK_10006b550,0);
          lVar3 = lStack_b8;
          if (cVar5 == '\0') break;
          if (lVar11 < 1) {
            if (lVar11 == 0) {
              lVar16 = *plVar2;
              for (; lStack_110 != 0; lStack_110 = lStack_110 + -1) {
                lVar11 = FUN_10004bce0(0x7df,auStackX_20,lVar3,&lStack_118);
                if ((lVar11 != 1) || (auStackX_20[0] == 0xffffffff)) break;
                if (auStackX_20[0] == 0xfffffffe) {
                  if (lStack_118 != 0) {
                    if (lStack_110 != 0) {
                      lVar11 = 0;
                      lVar16 = lStack_110;
                      do {
                        FUN_1000c54f0(lStack_118 + lVar11);
                        lVar11 = lVar11 + 0x50;
                        lVar16 = lVar16 + -1;
                      } while (lVar16 != 0);
                    }
                    lStack_110 = 0;
                    func_0x0001003afc60();
                    lStack_118 = 0;
                    uStack_108 = 0;
                  }
                  break;
                }
                if ((int)auStackX_20[0] < 0) {
                  auStackX_20[0] = auStackX_20[0] & 0x7fffffff;
                }
                FUN_1002625d0(lVar16,&lStack_f0,lVar3,
                              (longlong)(int)auStackX_20[0] * 0x50 + lStack_118);
                lVar11 = (longlong)(int)auStackX_20[0] * 0x50 + lStack_118;
                FUN_1000c54f0(lVar11);
                func_0x0001015f0dc6(lVar11,lVar11 + 0x50,
                                    (((lStack_110 * 0x50 - lVar11) + lStack_118) / 0x50 + -1) * 0x50
                                   );
              }
            }
            else if (lVar18 < 1) {
              iVar14 = 0;
              if (uStack_a0 != 0) {
                piVar15 = piStack_a8;
                do {
                  if ((*piVar15 == 1) && (*(longlong *)(piVar15 + 2) == lVar12 - lVar16)) {
                    if ((char)piVar15[0x10] != '\0') {
                      lVar16 = FUN_10004bce0(0x7de,lStack_b8,piVar15);
                      if (lVar16 < 1) {
                        FUN_1002625d0(*plVar2,&lStack_f0,lVar3,piVar15);
                      }
                      clear_tinfo_t(piVar15 + 0x10);
                    }
                    break;
                  }
                  iVar14 = iVar14 + 1;
                  piVar15 = piVar15 + 0x14;
                } while ((ulonglong)(longlong)iVar14 < uStack_a0);
              }
            }
            else {
              lVar11 = lVar11 + lVar18;
              lVar18 = 0;
              if (-1 < lVar11) {
                lVar18 = lVar11;
              }
            }
          }
          else {
            lVar18 = lVar18 + lVar11;
          }
          lVar16 = lStack_100;
        }
      }
      if (puStack_d8 != (undefined *)0x0) {
        func_0x0001002242a0(puStack_d8,0);
      }
    }
    else {
      iVar14 = 0;
      iVar13 = 0;
      if (uStack_a0 != 0) {
        piVar15 = piStack_a8;
        do {
          iVar4 = iVar14 + 1;
          if (*piVar15 == 1) {
            iVar4 = iVar14;
          }
          iVar14 = iVar4;
          iVar13 = iVar13 + 1;
          piVar15 = piVar15 + 0x14;
        } while ((ulonglong)(longlong)iVar13 < uStack_a0);
      }
      *(longlong **)(*(longlong *)(*plVar2 + 0x650) + 0x48) = &lStack_f0;
      FUN_10004bce0(0x7e0,param_1,&piStack_a8,&lStack_118);
      *(undefined8 *)(*(longlong *)(*plVar2 + 0x650) + 0x48) = 0;
      if (((longlong)iVar14 != uStack_a0) || (lStack_110 != 0)) goto code_r0x000100262f47;
    }
    bVar6 = FUN_10026e3d0(param_1,&uStack_f8,&lStack_f0);
    if (lStack_f0 != 0) {
      if (lStack_e8 != 0) {
        lVar16 = 0;
        lVar18 = lStack_e8;
        do {
          func_0x000100260f00(lStack_f0 + lVar16);
          lVar16 = lVar16 + 0x18;
          lVar18 = lVar18 + -1;
        } while (lVar18 != 0);
      }
      lStack_e8 = 0;
      func_0x0001003afc60();
      lStack_f0 = 0;
      uStack_e0 = 0;
    }
  }
  if (lStack_118 != 0) {
    if (lStack_110 != 0) {
      lVar16 = 0;
      lVar18 = lStack_110;
      do {
        FUN_1000c54f0(lStack_118 + lVar16);
        lVar16 = lVar16 + 0x50;
        lVar18 = lVar18 + -1;
      } while (lVar18 != 0);
    }
    lStack_110 = 0;
    func_0x0001003afc60();
    lStack_118 = 0;
    uStack_108 = 0;
  }
code_r0x0001002632c6:
  if (lStack_68 != 0) {
    uStack_60 = 0;
    func_0x0001003afc60();
    lStack_68 = 0;
    uStack_58 = 0;
  }
  func_0x000100260f00(auStack_80);
  clear_tinfo_t(&uStack_88);
  if (piStack_a8 != (int *)0x0) {
    if (uStack_a0 != 0) {
      lVar18 = 0;
      uVar9 = uStack_a0;
      do {
        FUN_1000c54f0((longlong)piStack_a8 + lVar18);
        lVar18 = lVar18 + 0x50;
        uVar9 = uVar9 - 1;
      } while (uVar9 != 0);
    }
    uStack_a0 = 0;
    func_0x0001003afc60();
    piStack_a8 = (int *)0x0;
    uStack_98 = 0;
  }
  clear_tinfo_t(&uStack_f8);
  return (ulonglong)bVar6;
}

