// requested: get_nice_colored_name
// resolved: get_nice_colored_name @ 1000978b0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void get_nice_colored_name(longlong *param_1,IMAGE_DOS_HEADER *param_2,uint param_3)

{
  bool bVar1;
  char cVar2;
  undefined1 uVar3;
  uint uVar4;
  int iVar5;
  IMAGE_DOS_HEADER *pIVar6;
  longlong *plVar7;
  longlong lVar8;
  longlong *plVar9;
  longlong *plVar10;
  ulonglong *puVar11;
  longlong lVar12;
  longlong lVar13;
  undefined8 uVar14;
  longlong *plVar15;
  ulonglong uVar16;
  undefined *puVar17;
  ulonglong uVar18;
  char cVar19;
  longlong *plVar20;
  undefined *puVar21;
  char *pcVar22;
  IMAGE_DOS_HEADER *pIVar23;
  IMAGE_DOS_HEADER *pIVar24;
  ulonglong uVar25;
  undefined1 auStack_538 [32];
  undefined8 uStack_518;
  undefined **ppuStack_510;
  char cStack_508;
  undefined1 uStack_507;
  longlong *plStack_500;
  ulonglong uStack_4f8;
  undefined8 uStack_4f0;
  int iStack_4e8;
  IMAGE_DOS_HEADER *pIStack_4e0;
  longlong *plStack_4d8;
  ulonglong uStack_4d0;
  undefined8 uStack_4c8;
  longlong *plStack_4c0;
  ulonglong uStack_4b8;
  undefined8 uStack_4b0;
  longlong *plStack_4a8;
  ulonglong uStack_4a0;
  ulonglong uStack_498;
  longlong lStack_490;
  longlong *plStack_488;
  undefined *puStack_480;
  longlong lStack_478;
  undefined8 uStack_470;
  longlong lStack_468;
  IMAGE_DOS_HEADER *pIStack_460;
  longlong *plStack_458;
  char cStack_448;
  char acStack_447 [1023];
  ulonglong uStack_48;
  
                    /* 0x978b0  715  get_nice_colored_name */
  plVar20 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)auStack_538;
  plStack_4a8 = (longlong *)0x0;
  uStack_4a0 = 0;
  uStack_498 = 0;
  plStack_4c0 = (longlong *)0x0;
  uStack_4b8 = 0;
  uStack_4b0 = 0;
  plStack_500 = (longlong *)0x0;
  uStack_4f8 = 0;
  uStack_4f0 = 0;
  lStack_490 = -1;
  cStack_508 = '\0';
  uStack_507 = 0xff;
  pIVar23 = (IMAGE_DOS_HEADER *)0xffffffffffffffff;
  pIVar24 = (IMAGE_DOS_HEADER *)0xffffffffffffffff;
  pIStack_4e0 = (IMAGE_DOS_HEADER *)0xffffffffffffffff;
  lStack_468 = 0;
  if (*(int *)(plVar20[3] + 0x18) == 8) {
    iStack_4e8 = 8;
  }
  else {
    iStack_4e8 = 2;
    if ((*(uint *)(plVar20[2] + 8) & 0x2002) != 0) {
      iStack_4e8 = 4;
    }
  }
  pIVar6 = &IMAGE_DOS_HEADER_100000000;
  if (*(int *)(plVar20[3] + 0x18) == 8) {
    pIVar6 = (IMAGE_DOS_HEADER *)0xffffffffffffffff;
  }
  plStack_488 = plVar20;
  pIStack_460 = param_2;
  plStack_458 = param_1;
  cVar19 = '\0';
  if ((param_2 < pIVar6) && (cVar2 = FUN_100070980(plVar20,param_2), cVar2 != '\0')) {
    uVar4 = FUN_10006d8f0(plVar20,param_2,4);
    pIVar23 = param_2;
    if ((uVar4 & 0x600) == 0x200) {
      pIVar23 = (IMAGE_DOS_HEADER *)FUN_100075170(plVar20,param_2);
    }
    if (((param_3 & 8) == 0) &&
       (plVar7 = (longlong *)FUN_10021b5c0(plVar20,pIVar23), plVar7 != (longlong *)0x0)) {
      pIVar24 = (IMAGE_DOS_HEADER *)*plVar7;
      uStack_518 = (undefined *)0x0;
      pIStack_4e0 = pIVar24;
      lVar8 = FUN_10008e150(*(undefined8 *)(lRam0000000101fddb40 + 0x668),&plStack_4c0,pIVar24,0x55)
      ;
      if (0 < lVar8) {
        lStack_490 = (longlong)param_2 - (longlong)pIVar24;
        cStack_508 = '\x01';
      }
    }
    if (((param_3 & 1) == 0) &&
       (((param_3 & 0x10) != 0 || (pIVar24 == (IMAGE_DOS_HEADER *)0xffffffffffffffff)))) {
      lVar8 = FUN_10013ab00(plVar20 + 0xa7,param_2);
      lStack_468 = func_0x0001000844f0(lVar8);
      if (lVar8 != 0) {
        if ((param_3 & 0x20) == 0) {
          FUN_100081510(plVar20,&plStack_4a8,lVar8,0);
        }
        else {
          uStack_518 = (undefined *)((ulonglong)uStack_518 & 0xffffffff00000000);
          b2a64(&cStack_448,0x400,lStack_468,2);
          lVar12 = func_0x0001015f0e20(&cStack_448);
          if (lVar12 == 0) {
            uStack_4a0 = 0;
          }
          else {
            uVar25 = lVar12 + 1;
            if (uStack_498 < uVar25) {
              plStack_4a8 = (longlong *)qvector_reserve(&plStack_4a8,plStack_4a8,uVar25,1);
            }
            uStack_4a0 = uVar25;
            func_0x0001015f0dc6(plStack_4a8,&cStack_448,lVar12);
            *(undefined1 *)((longlong)plStack_4a8 + lVar12) = 0;
            param_2 = pIStack_460;
          }
        }
        iVar5 = 1 << (*(char *)(lVar8 + 0x2b) + 4U & 0x1f);
        iStack_4e8 = (int)(iVar5 + (iVar5 >> 0x1f & 7U)) >> 3;
      }
    }
    pIVar24 = pIStack_4e0;
    if (((param_3 & 4) == 0) && (param_2 != pIStack_4e0)) {
      uStack_518 = (undefined *)0x0;
      lVar8 = FUN_10008e150(*(undefined8 *)(lRam0000000101fddb40 + 0x668),&plStack_500,pIVar23,0x55)
      ;
      if (0 < lVar8) {
        lStack_490 = (longlong)param_2 - (longlong)pIVar23;
        cStack_508 = '\x01';
      }
    }
    cVar19 = cStack_508;
    if (((param_3 >> 8 & 1) == 0) &&
       (((uStack_4b8 < 2 || ((param_3 >> 9 & 1) != 0)) && (uStack_4f8 < 2)))) {
      plVar7 = *(longlong **)(*(longlong *)(*plVar20 + 0x698) + 0x40);
      cVar2 = *(char *)(plVar7[1] + 0x19);
      plVar10 = plVar7;
      plVar9 = (longlong *)plVar7[1];
      while (cVar2 == '\0') {
        if ((IMAGE_DOS_HEADER *)plVar9[4] < pIVar23) {
          plVar15 = plVar9 + 2;
          plVar9 = plVar10;
        }
        else {
          plVar15 = plVar9;
        }
        plVar10 = plVar9;
        plVar9 = (longlong *)*plVar15;
        cVar2 = *(char *)(*plVar15 + 0x19);
      }
      if ((plVar10 == plVar7) || (pIVar23 < (IMAGE_DOS_HEADER *)plVar10[4])) {
        if (plVar10 != (longlong *)*plVar7) {
          if (*(char *)((longlong)plVar10 + 0x19) == '\0') {
            plVar9 = (longlong *)*plVar10;
            if (*(char *)((longlong)plVar9 + 0x19) == '\0') {
              cVar2 = *(char *)(plVar9[2] + 0x19);
              plVar10 = plVar9;
              plVar9 = (longlong *)plVar9[2];
              while (cVar2 == '\0') {
                cVar2 = *(char *)(plVar9[2] + 0x19);
                plVar10 = plVar9;
                plVar9 = (longlong *)plVar9[2];
              }
            }
            else {
              cVar2 = *(char *)(plVar10[1] + 0x19);
              plVar15 = (longlong *)plVar10[1];
              plVar9 = plVar10;
              while ((plVar10 = plVar15, cVar2 == '\0' && (plVar9 == (longlong *)*plVar10))) {
                cVar2 = *(char *)(plVar10[1] + 0x19);
                plVar15 = (longlong *)plVar10[1];
                plVar9 = plVar10;
              }
              if (*(char *)((longlong)plVar9 + 0x19) != '\0') {
                plVar10 = plVar9;
              }
            }
          }
          else {
            plVar10 = (longlong *)plVar10[2];
          }
          if (plVar10 != plVar7) goto code_r0x00010008fcc6;
        }
      }
      else {
code_r0x00010008fcc6:
        pIVar23 = (IMAGE_DOS_HEADER *)plVar10[4];
        lVar8 = plVar10[5];
        FUN_100049100(&plStack_500,lVar8);
        lVar12 = *(longlong *)(lVar8 + 8);
        lVar8 = lVar12 + -1;
        if (lVar12 == 0) {
          lVar8 = 0;
        }
        if (lVar8 < 1) {
          cVar19 = cStack_508;
        }
        else {
          puVar11 = (ulonglong *)FUN_10013ab00(plVar20 + 0xa7,param_2);
          if (((puVar11 == (ulonglong *)0x0) || (pIVar23 < (IMAGE_DOS_HEADER *)*puVar11)) ||
             ((IMAGE_DOS_HEADER *)puVar11[1] <= pIVar23)) {
            if (plStack_500 != (longlong *)0x0) {
              uStack_4f8 = 0;
              func_0x0001003afc60();
              plStack_500 = (longlong *)0x0;
              uStack_4f0 = 0;
            }
            cVar19 = cStack_508;
          }
          else {
            lStack_490 = (longlong)param_2 - (longlong)pIVar23;
            cVar19 = '\x01';
            cStack_508 = '\x01';
            plVar7 = (longlong *)&UNK_10198c24b;
            if (uStack_4f8 != 0) {
              plVar7 = plStack_500;
            }
            iVar5 = demangle_name(&plStack_500,plVar7,0,2);
            if (0 < iVar5) {
              lVar8 = *(longlong *)(*plVar20 + 0x698);
              if ((*(char *)(*(longlong *)(*plVar20 + 0x668) + 0x200) != '\0') && (1 < uStack_4f8))
              {
                do {
                  bVar1 = false;
                  lVar12 = *(longlong *)(lVar8 + 0xb8);
                  lVar13 = *(longlong *)(lVar8 + 0xc0);
                  if (lVar12 == lVar13) break;
                  do {
                    if (*(char *)(lVar12 + 0x50) != '\0') {
                      puStack_480 = (undefined *)0x0;
                      lStack_478 = 0;
                      uStack_470 = 0;
                      plStack_4d8 = (longlong *)0x0;
                      uStack_4d0 = 0;
                      uStack_4c8 = 0;
                      uStack_518 = &UNK_10198c24b;
                      if (*(longlong *)(lVar12 + 0x40) != 0) {
                        uStack_518 = *(undefined **)(lVar12 + 0x38);
                      }
                      plVar20 = (longlong *)&UNK_10198c24b;
                      if (uStack_4f8 != 0) {
                        plVar20 = plStack_500;
                      }
                      ppuStack_510 = &puStack_480;
                      iVar5 = FUN_1003d34b0(&plStack_4d8,lVar12,plVar20,0x200);
                      uVar14 = uStack_4f0;
                      uVar25 = uStack_4f8;
                      plVar20 = plStack_500;
                      if (iVar5 < 0) {
                        puVar21 = &UNK_10198c24b;
                        if (lStack_478 != 0) {
                          puVar21 = puStack_480;
                        }
                        puVar17 = &UNK_10198c24b;
                        if (*(longlong *)(lVar12 + 0x28) != 0) {
                          puVar17 = *(undefined **)(lVar12 + 0x20);
                        }
                        FUN_10004bc80(&UNK_1019941e8,puVar17,puVar21);
                        *(undefined1 *)(lVar12 + 0x50) = 0;
                        if (plStack_4d8 != (longlong *)0x0) {
                          uStack_4d0 = 0;
                          func_0x0001003afc60();
                          plStack_4d8 = (longlong *)0x0;
                          uStack_4c8 = 0;
                        }
                        if (puStack_480 != (undefined *)0x0) {
                          lStack_478 = 0;
                          func_0x0001003afc60();
                        }
                      }
                      else {
                        if (0 < iVar5) {
                          plStack_500 = plStack_4d8;
                          uStack_4f8 = uStack_4d0;
                          uStack_4f0 = uStack_4c8;
                          plStack_4d8 = plVar20;
                          uStack_4d0 = uVar25;
                          uStack_4c8 = uVar14;
                          bVar1 = true;
                        }
                        if (plStack_4d8 != (longlong *)0x0) {
                          uStack_4d0 = 0;
                          func_0x0001003afc60(plStack_4d8);
                          plStack_4d8 = (longlong *)0x0;
                          uStack_4c8 = 0;
                        }
                        if (puStack_480 != (undefined *)0x0) {
                          lStack_478 = 0;
                          func_0x0001003afc60();
                        }
                      }
                    }
                    lVar12 = lVar12 + 0x58;
                  } while (lVar12 != lVar13);
                } while (bVar1);
                param_1 = plStack_458;
                cVar19 = cStack_508;
              }
            }
            if (plStack_4c0 != (longlong *)0x0) {
              uStack_4b8 = 0;
              func_0x0001003afc60();
              plStack_4c0 = (longlong *)0x0;
              uStack_4b0 = 0;
            }
            pIVar24 = pIStack_4e0;
          }
        }
      }
    }
  }
  if ((((param_3 & 0x40) != 0) && (pIVar24 == (IMAGE_DOS_HEADER *)0xffffffffffffffff)) ||
     (((char)param_3 < '\0' && (cVar19 == '\0')))) goto code_r0x000100090544;
  if (1 < uStack_4a0) {
    if ((param_3 & 2) == 0) {
      lVar8 = param_1[1] + -1;
      if (param_1[1] == 0) {
        lVar8 = 0;
      }
      uVar25 = lVar8 + 2;
      if ((ulonglong)param_1[2] < uVar25) {
        lVar12 = qvector_reserve(param_1,*param_1,uVar25,1);
        *param_1 = lVar12;
      }
      param_1[1] = uVar25;
      *(undefined1 *)(lVar8 + *param_1) = 1;
      *(undefined1 *)(lVar8 + 1 + *param_1) = 0;
      lVar8 = param_1[1] + -1;
      if (param_1[1] == 0) {
        lVar8 = 0;
      }
      uVar25 = lVar8 + 2;
      if ((ulonglong)param_1[2] < uVar25) {
        lVar12 = qvector_reserve(param_1,*param_1,uVar25,1);
        *param_1 = lVar12;
      }
      param_1[1] = uVar25;
      *(undefined1 *)(lVar8 + *param_1) = 0x13;
      *(undefined1 *)(lVar8 + 1 + *param_1) = 0;
      uStack_507 = 0x13;
    }
    lVar8 = uStack_4a0 - 1;
    if (uStack_4a0 == 0) {
      lVar8 = 0;
    }
    if (lVar8 != 0) {
      lVar12 = param_1[1] + -1;
      if (param_1[1] == 0) {
        lVar12 = 0;
      }
      uVar25 = lVar12 + 1 + lVar8;
      if ((ulonglong)param_1[2] < uVar25) {
        lVar13 = qvector_reserve(param_1,*param_1,uVar25,1);
        *param_1 = lVar13;
      }
      param_1[1] = uVar25;
      *(undefined1 *)(lVar8 + lVar12 + *param_1) = 0;
      func_0x0001015f0de4(*param_1 + lVar12,plStack_4a8,lVar8);
    }
    FUN_10002e830(param_1,0x3a);
    if (((1 < uStack_4b8) || (1 < uStack_4f8)) && ((param_3 & 2) == 0)) {
      lVar8 = param_1[1] + -1;
      if (param_1[1] == 0) {
        lVar8 = 0;
      }
      uVar25 = lVar8 + 2;
      if ((ulonglong)param_1[2] < uVar25) {
        lVar12 = qvector_reserve(param_1,*param_1,uVar25,1);
        *param_1 = lVar12;
      }
      param_1[1] = uVar25;
      *(undefined1 *)(lVar8 + *param_1) = 2;
      *(undefined1 *)(lVar8 + 1 + *param_1) = 0;
      lVar8 = param_1[1] + -1;
      if (param_1[1] == 0) {
        lVar8 = 0;
      }
      uVar25 = lVar8 + 2;
      if ((ulonglong)param_1[2] < uVar25) {
        lVar12 = qvector_reserve(param_1,*param_1,uVar25,1);
        *param_1 = lVar12;
      }
      param_1[1] = uVar25;
      *(undefined1 *)(lVar8 + *param_1) = uStack_507;
      *(undefined1 *)(lVar8 + 1 + *param_1) = 0;
    }
  }
  if (uStack_4b8 < 2) {
code_r0x0001000902ab:
    if (1 < uStack_4f8) {
      if ((param_3 & 2) == 0) {
        uVar3 = FUN_10008e9a0(plStack_488,pIVar23,pIVar23);
        lVar8 = param_1[1] + -1;
        if (param_1[1] == 0) {
          lVar8 = 0;
        }
        uVar25 = lVar8 + 2;
        uStack_507 = uVar3;
        if ((ulonglong)param_1[2] < uVar25) {
          lVar12 = qvector_reserve(param_1,*param_1,uVar25,1);
          *param_1 = lVar12;
        }
        param_1[1] = uVar25;
        *(undefined1 *)(lVar8 + *param_1) = 1;
        *(undefined1 *)(lVar8 + 1 + *param_1) = 0;
        lVar8 = param_1[1] + -1;
        if (param_1[1] == 0) {
          lVar8 = 0;
        }
        uVar25 = lVar8 + 2;
        if ((ulonglong)param_1[2] < uVar25) {
          lVar12 = qvector_reserve(param_1,*param_1,uVar25,1);
          *param_1 = lVar12;
        }
        param_1[1] = uVar25;
        *(undefined1 *)(lVar8 + *param_1) = uVar3;
        *(undefined1 *)(lVar8 + 1 + *param_1) = 0;
      }
      lVar8 = uStack_4f8 - 1;
      if (uStack_4f8 == 0) {
        lVar8 = 0;
      }
      if (lVar8 != 0) {
        lVar12 = param_1[1] + -1;
        if (param_1[1] == 0) {
          lVar12 = 0;
        }
        uVar25 = lVar12 + 1 + lVar8;
        if ((ulonglong)param_1[2] < uVar25) {
          lVar13 = qvector_reserve(param_1,*param_1,uVar25,1);
          *param_1 = lVar13;
        }
        param_1[1] = uVar25;
        *(undefined1 *)(lVar12 + lVar8 + *param_1) = 0;
        func_0x0001015f0de4(*param_1 + lVar12,plStack_500,lVar8);
      }
    }
  }
  else {
    if ((param_3 & 2) == 0) {
      uVar3 = FUN_10008e9a0(plStack_488,pIStack_4e0,pIStack_4e0);
      lVar8 = param_1[1] + -1;
      if (param_1[1] == 0) {
        lVar8 = 0;
      }
      uVar25 = lVar8 + 2;
      uStack_507 = uVar3;
      if ((ulonglong)param_1[2] < uVar25) {
        lVar12 = qvector_reserve(param_1,*param_1,uVar25,1);
        *param_1 = lVar12;
      }
      param_1[1] = uVar25;
      *(undefined1 *)(lVar8 + *param_1) = 1;
      *(undefined1 *)(lVar8 + 1 + *param_1) = 0;
      lVar8 = param_1[1] + -1;
      if (param_1[1] == 0) {
        lVar8 = 0;
      }
      uVar25 = lVar8 + 2;
      if ((ulonglong)param_1[2] < uVar25) {
        lVar12 = qvector_reserve(param_1,*param_1,uVar25,1);
        *param_1 = lVar12;
      }
      param_1[1] = uVar25;
      *(undefined1 *)(lVar8 + *param_1) = uVar3;
      *(undefined1 *)(lVar8 + 1 + *param_1) = 0;
    }
    lVar8 = uStack_4b8 - 1;
    if (uStack_4b8 == 0) {
      lVar8 = 0;
    }
    if (lVar8 != 0) {
      lVar12 = param_1[1] + -1;
      if (param_1[1] == 0) {
        lVar12 = 0;
      }
      uVar25 = lVar8 + 1 + lVar12;
      if ((ulonglong)param_1[2] < uVar25) {
        lVar13 = qvector_reserve(param_1,*param_1,uVar25,1);
        *param_1 = lVar13;
      }
      param_1[1] = uVar25;
      *(undefined1 *)(lVar12 + lVar8 + *param_1) = 0;
      func_0x0001015f0de4(*param_1 + lVar12,plStack_4c0,lVar8);
    }
    if (1 < uStack_4f8) {
      FUN_10002e830(param_1,0x3a);
      if ((param_3 & 2) == 0) {
        FUN_10002e830(param_1,2);
        FUN_10002e830(param_1,uStack_507);
      }
      goto code_r0x0001000902ab;
    }
  }
  lVar8 = lStack_490;
  if (cStack_508 == '\0') {
    uVar18 = lStack_468 * 0x10;
    uVar25 = uVar18;
    if (uVar18 == *(ulonglong *)(plStack_488[3] + 0x10)) {
      uVar25 = 0xffffffffffffffff;
    }
    uVar16 = *(ulonglong *)(plStack_488[3] + 0x10) & uVar18;
    if (uVar25 == 0xffffffffffffffff) {
      uVar16 = uVar18;
    }
    uStack_518 = (undefined *)((ulonglong)uStack_518._4_4_ << 0x20);
    b2a64(&cStack_448,0x400,(longlong)pIStack_460 - uVar16,iStack_4e8);
    uVar14 = func_0x0001015f0e20(&cStack_448);
    FUN_10002b430(param_1,&cStack_448,uVar14);
  }
  else if (lStack_490 != 0) {
    lVar12 = -lStack_490;
    if (-lStack_490 < 0) {
      lVar12 = lStack_490;
    }
    uStack_518 = (undefined *)((ulonglong)uStack_518._4_4_ << 0x20);
    b2a64(&cStack_448,0x400,lVar12,0);
    pcVar22 = &cStack_448;
    while (cStack_448 == '0') {
      pcVar22 = pcVar22 + 1;
      cStack_448 = *pcVar22;
    }
    FUN_10002b590(param_1,&UNK_101994010,(int)(lVar8 >> 0x3f) * -2 + 0x2b);
  }
  if ((param_3 & 2) == 0) {
    lVar8 = param_1[1] + -1;
    if (param_1[1] == 0) {
      lVar8 = 0;
    }
    uVar25 = lVar8 + 2;
    if ((ulonglong)param_1[2] < uVar25) {
      lVar12 = qvector_reserve(param_1,*param_1,uVar25,1);
      *param_1 = lVar12;
    }
    param_1[1] = uVar25;
    *(undefined1 *)(lVar8 + *param_1) = 2;
    *(undefined1 *)(lVar8 + 1 + *param_1) = 0;
    lVar8 = param_1[1] + -1;
    if (param_1[1] == 0) {
      lVar8 = 0;
    }
    uVar25 = lVar8 + 2;
    if ((ulonglong)param_1[2] < uVar25) {
      lVar12 = qvector_reserve(param_1,*param_1,uVar25,1);
      *param_1 = lVar12;
    }
    param_1[1] = uVar25;
    *(undefined1 *)(lVar8 + *param_1) = uStack_507;
    *(undefined1 *)(*param_1 + 1 + lVar8) = 0;
  }
code_r0x000100090544:
  if (plStack_500 != (longlong *)0x0) {
    uStack_4f8 = 0;
    func_0x0001003afc60();
    plStack_500 = (longlong *)0x0;
    uStack_4f0 = 0;
  }
  if (plStack_4c0 != (longlong *)0x0) {
    uStack_4b8 = 0;
    func_0x0001003afc60();
    plStack_4c0 = (longlong *)0x0;
    uStack_4b0 = 0;
  }
  if (plStack_4a8 != (longlong *)0x0) {
    uStack_4a0 = 0;
    func_0x0001003afc60();
  }
  FUN_1015efaf0(uStack_48 ^ (ulonglong)auStack_538);
  return;
}

