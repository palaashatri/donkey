// requested: launch_process
// resolved: launch_process @ 1003b9840


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void launch_process(ulonglong *param_1,undefined8 *param_2)

{
  uint uVar1;
  undefined4 *puVar2;
  code *pcVar3;
  char cVar4;
  char cVar5;
  int iVar6;
  uint uVar7;
  undefined4 uVar8;
  longlong lVar9;
  undefined *puVar10;
  ulonglong uVar11;
  longlong lVar12;
  undefined *puVar13;
  undefined8 uVar14;
  uint uVar15;
  longlong lVar16;
  char *pcVar17;
  ulonglong uVar18;
  uint uVar19;
  undefined *puVar20;
  ulonglong uVar21;
  undefined1 auStack_648 [32];
  char *pcStack_628;
  undefined8 uStack_620;
  longlong lStack_618;
  longlong lStack_610;
  undefined4 *puStack_608;
  undefined8 *puStack_600;
  undefined *puStack_5f8;
  longlong lStack_5f0;
  undefined8 uStack_5e8;
  undefined *puStack_5e0;
  ulonglong uStack_5d8;
  ulonglong uStack_5d0;
  undefined *puStack_5c8;
  longlong lStack_5c0;
  ulonglong uStack_5b8;
  longlong lStack_5b0;
  longlong lStack_5a8;
  undefined8 uStack_5a0;
  uint uStack_598;
  undefined *puStack_590;
  longlong lStack_588;
  undefined8 uStack_580;
  longlong lStack_578;
  ulonglong uStack_570;
  undefined8 uStack_568;
  longlong lStack_560;
  longlong lStack_558;
  undefined8 uStack_550;
  longlong alStack_548 [6];
  char *pcStack_518;
  undefined8 uStack_510;
  undefined8 uStack_508;
  undefined8 uStack_500;
  undefined8 *puStack_4f8;
  undefined4 uStack_4e8;
  undefined8 uStack_4e4;
  undefined8 uStack_4dc;
  undefined8 uStack_4d4;
  undefined8 uStack_4cc;
  undefined8 uStack_4c4;
  undefined8 uStack_4bc;
  undefined8 uStack_4b4;
  ulonglong uStack_4ac;
  undefined8 uStack_4a4;
  undefined4 uStack_49c;
  undefined4 uStack_498;
  undefined4 uStack_494;
  undefined4 uStack_490;
  undefined4 uStack_48c;
  undefined4 uStack_488;
  undefined4 uStack_484;
  undefined1 auStack_478 [272];
  undefined1 auStack_368 [272];
  char acStack_258 [528];
  ulonglong uStack_48;
  
                    /* 0x3b9840  1048  launch_process */
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)auStack_648;
  puStack_4f8 = param_2;
  if ((_debug & 0x4000000) != 0) {
    FUN_10004bc80(&UNK_1019c8168,param_1[2],param_1[3]);
  }
  uStack_4e4 = 0;
  uStack_4dc = 0;
  uStack_4d4 = 0;
  uStack_4cc = 0;
  uStack_4c4 = 0;
  uStack_4bc = 0;
  uStack_4b4 = 0;
  uStack_4ac = 0;
  uStack_4a4 = 0;
  uStack_49c = 0;
  uStack_498 = 0;
  uStack_494 = 0;
  uStack_490 = 0;
  uStack_48c = 0;
  uStack_488 = 0;
  uStack_484 = 0;
  uStack_4e8 = 0x68;
  uStack_510 = 0;
  uStack_508 = 0;
  uStack_500 = 0;
  cVar5 = '\0';
  uVar11 = param_1[2];
  puStack_5c8 = (undefined *)0x0;
  lStack_5c0 = 0;
  uStack_5b8 = 0;
  if (uVar11 != 0) {
    lVar9 = func_0x0001015f0e20(uVar11);
    lVar12 = lVar9 + 1;
    puVar10 = (undefined *)0x0;
    if (lVar12 != 0) {
      puVar10 = (undefined *)qvector_reserve(&puStack_5c8,0,lVar12,1);
      puStack_5c8 = puVar10;
    }
    lStack_5c0 = lVar12;
    func_0x0001015f0dc6(puVar10,uVar11,lVar9);
    puStack_5c8[lVar9] = 0;
  }
  if ((param_1[1] & 8) != 0) {
    lStack_5c0 = 0;
    cVar4 = qgetenv(&UNK_1019c8190,&puStack_5c8);
    if (cVar4 == '\0') {
      if (uStack_5b8 < 8) {
        puStack_5c8 = (undefined *)qvector_reserve(&puStack_5c8,puStack_5c8,8,1);
      }
      lStack_5c0 = 8;
      func_0x0001015f0dc6(puStack_5c8,&UNK_1019c8198,7);
      puStack_5c8[7] = 0;
    }
  }
  puVar10 = &UNK_10198c24b;
  puVar20 = &UNK_10198c24b;
  if (lStack_5c0 != 0) {
    puVar20 = puStack_5c8;
  }
  cVar4 = qfileexist(puVar20);
  puVar20 = puStack_5c8;
  if (cVar4 == '\0') {
    lVar12 = get_file_ext(puStack_5c8);
    if (lVar12 == 0) {
      set_file_ext(auStack_478,0x104,puVar20,&UNK_1019ae538);
    }
    else {
      qstrncpy(auStack_478,puVar20,0x104);
    }
  }
  else {
    puVar20 = &UNK_10198c24b;
    if (lStack_5c0 != 0) {
      puVar20 = puStack_5c8;
    }
    qstrncpy(auStack_478,puVar20,0x104);
  }
  cVar4 = qisabspath(auStack_478);
  if (cVar4 == '\0') {
    if (((param_1[1] & 2) == 0) || (cVar4 = qfileexist(auStack_478), cVar4 == '\0')) {
      FUN_1003b6d70(&lStack_578,auStack_478);
      if (uStack_570 < 2) {
        if (under_debugger == '\0') {
          interr(0x5ac);
          pcVar3 = (code *)swi(3);
          (*pcVar3)();
          return;
        }
        pcVar3 = (code *)swi(3);
        (*pcVar3)();
        return;
      }
      uStack_620 = 0;
      pcStack_628 = acStack_258;
      iVar6 = SearchPathW(0,lStack_578,&UNK_1019c81a0,0x104);
      if (iVar6 == 0) {
        lVar12 = getsysfile(auStack_368,0x104,auStack_478,0);
        if (lVar12 != 0) {
          qstrncpy(auStack_478,auStack_368,0x104);
          cVar5 = '\x01';
        }
      }
      else {
        puStack_590 = (undefined *)0x0;
        lStack_588 = 0;
        uStack_580 = 0;
        cVar4 = utf16_utf8(&puStack_590,acStack_258,0xffffffff);
        if (cVar4 != '\0') {
          puVar20 = &UNK_10198c24b;
          if (lStack_588 != 0) {
            puVar20 = puStack_590;
          }
          qstrncpy(auStack_478,puVar20,0x104);
          cVar5 = '\x01';
        }
        if (puStack_590 != (undefined *)0x0) {
          lStack_588 = 0;
          func_0x0001003afc60();
        }
      }
      if (lStack_578 != 0) {
        uStack_570 = 0;
        func_0x0001003afc60();
      }
      goto code_r0x0001003b9b8c;
    }
    qmake_full_path(auStack_368,0x104,auStack_478);
    qstrncpy(auStack_478,auStack_368,0x104);
code_r0x0001003b9b95:
    if (((param_1[4] != 0xffffffffffffffff) || (param_1[5] != 0xffffffffffffffff)) ||
       (param_1[6] != 0xffffffffffffffff)) {
      uVar11 = param_1[5];
      if (uVar11 == 0xffffffffffffffff) {
        uVar11 = GetStdHandle(0xfffffff5);
      }
      uStack_490 = (undefined4)uVar11;
      uStack_48c = (undefined4)(uVar11 >> 0x20);
      uVar11 = param_1[4];
      if (uVar11 == 0xffffffffffffffff) {
        uVar11 = GetStdHandle(0xfffffff6);
      }
      uStack_498 = (undefined4)uVar11;
      uStack_494 = (undefined4)(uVar11 >> 0x20);
      uVar11 = param_1[6];
      if (uVar11 == 0xffffffffffffffff) {
        uVar11 = GetStdHandle(0xfffffff4);
      }
      uStack_488 = (undefined4)uVar11;
      uStack_484 = (undefined4)(uVar11 >> 0x20);
      uStack_4ac = uStack_4ac | 0x100;
    }
    puVar20 = &UNK_10198f3cf;
    pcVar17 = "";
    if ((char *)param_1[3] != (char *)0x0) {
      pcVar17 = (char *)param_1[3];
    }
    puStack_5e0 = (undefined *)0x0;
    uStack_5d8 = 0;
    uStack_5d0 = 0;
    if (pcVar17 != (char *)0x0) {
      lVar12 = func_0x0001015f0e20(pcVar17);
      uVar11 = lVar12 + 1;
      puVar13 = (undefined *)0x0;
      if (uVar11 != 0) {
        puVar13 = (undefined *)qvector_reserve(&puStack_5e0,0,uVar11,1);
        puStack_5e0 = puVar13;
      }
      uStack_5d8 = uVar11;
      func_0x0001015f0dc6(puVar13,pcVar17,lVar12);
      puStack_5e0[lVar12] = 0;
    }
    if ((param_1[1] & 8) == 0) {
      if ((param_1[1] & 4) == 0) goto code_r0x0001003b9c9e;
    }
    else {
      if (*pcVar17 != '\0') {
        puVar20 = &UNK_1019c81ac;
      }
code_r0x0001003b9c9e:
      lVar12 = func_0x0001015f0dd2(auStack_478,0x20);
      puVar13 = &UNK_1019c81b0;
      if (lVar12 == 0) {
        puVar13 = &UNK_1019c81c0;
      }
      pcStack_628 = pcVar17;
      FUN_10002cc20(&puStack_5e0,puVar13,auStack_478,puVar20);
    }
    uStack_598 = 0;
    uVar7 = 0;
    if (*param_1 < 0x41) {
      pcStack_518 = (char *)0x0;
    }
    else {
      pcStack_518 = (char *)param_1[8];
    }
    lStack_578 = 0;
    uStack_570 = 0;
    uStack_568 = 0;
    if ((0x38 < *param_1) && (param_1[7] != 0)) {
      FUN_1003b8b50(&lStack_578,param_1[7],
                    CONCAT31((uint3)(param_1[1] >> 8) >> 0xb,~(byte)((uint)param_1[1] >> 0xb)) &
                    0xffffff01);
      uStack_598 = 0x400;
    }
    lStack_560 = 0;
    lStack_558 = 0;
    uStack_550 = 0;
    lStack_5b0 = 0;
    lStack_5a8 = 0;
    uStack_5a0 = 0;
    puVar20 = &UNK_10198c24b;
    if (uStack_5d8 != 0) {
      puVar20 = puStack_5e0;
    }
    parse_command_line(&lStack_560,&lStack_5b0,puVar20,4);
    if (lStack_5a8 == 0) {
code_r0x0001003b9e8c:
      uVar11 = uStack_4ac;
      uVar1 = (uint)param_1[1];
      uVar15 = uStack_598 | 0x10;
      if ((uVar1 & 1) == 0) {
        uVar15 = uStack_598;
      }
      uVar19 = uVar15 | 0x23;
      if ((uVar1 & 2) == 0) {
        uVar19 = uVar15;
      }
      if ((uVar1 >> 8 & 1) != 0) {
        uStack_4ac._0_4_ = (uint)uStack_4ac | 1;
        uStack_4ac._6_2_ = SUB82(uVar11,6);
        uStack_4ac._0_6_ = (uint6)(uint)uStack_4ac;
      }
      FUN_1003b6d70(&puStack_590,auStack_478);
      alStack_548[3] = 0;
      alStack_548[4] = 0;
      alStack_548[5] = 0;
      if (1 < uStack_5d8) {
        utf8_utf16(alStack_548 + 3,puStack_5e0,0xffffffff);
      }
      alStack_548[0] = 0;
      alStack_548[1] = 0;
      alStack_548[2] = 0;
      if ((pcStack_518 != (char *)0x0) && (*pcStack_518 != '\0')) {
        utf8_utf16(alStack_548,pcStack_518,0xffffffff);
      }
      puStack_600 = &uStack_510;
      puStack_608 = &uStack_4e8;
      lStack_610 = alStack_548[0];
      lStack_618 = lStack_578;
      uStack_620 = CONCAT44(uStack_620._4_4_,uVar19);
      pcStack_628 = (char *)CONCAT44(pcStack_628._4_4_,(uint)((uint)uStack_4ac != 0));
      iVar6 = CreateProcessW(puStack_590,alStack_548[3],0,0);
      if (iVar6 == 0) {
        puStack_5f8 = (undefined *)0x0;
        lStack_5f0 = 0;
        uStack_5e8 = 0;
        uVar8 = GetLastError();
        uVar14 = winerr(uVar8);
        FUN_10002cc20(&puStack_5f8,&UNK_1019c8218,auStack_478,uVar14);
        if ((_debug & 0x4000000) != 0) {
          if (lStack_5f0 != 0) {
            puVar10 = puStack_5f8;
          }
          FUN_10004bc80(&UNK_10198f5c8,puVar10);
        }
        if (param_2 != (undefined8 *)0x0) {
          puVar10 = (undefined *)*param_2;
          lVar12 = param_2[1];
          uVar14 = param_2[2];
          *param_2 = puStack_5f8;
          param_2[1] = lStack_5f0;
          param_2[2] = uStack_5e8;
          puStack_5f8 = puVar10;
          lStack_5f0 = lVar12;
          uStack_5e8 = uVar14;
        }
        if (puStack_5f8 != (undefined *)0x0) {
          lStack_5f0 = 0;
          func_0x0001003afc60(puStack_5f8);
        }
      }
      if ((uVar7 & 1) != 0) {
        CloseHandle(CONCAT44(uStack_494,uStack_498));
      }
      if ((uVar7 & 2) != 0) {
        CloseHandle(CONCAT44(uStack_48c,uStack_490));
      }
      if ((uVar7 & 4) != 0) {
        CloseHandle(CONCAT44(uStack_484,uStack_488));
      }
      if (iVar6 == 0) {
        if (alStack_548[0] != 0) {
          alStack_548[1] = 0;
          func_0x0001003afc60();
          alStack_548[0] = 0;
          alStack_548[2] = 0;
        }
        if (alStack_548[3] != 0) {
          alStack_548[4] = 0;
          func_0x0001003afc60();
          alStack_548[3] = 0;
          alStack_548[5] = 0;
        }
        if (puStack_590 != (undefined *)0x0) {
          lStack_588 = 0;
          func_0x0001003afc60();
          puStack_590 = (undefined *)0x0;
          uStack_580 = 0;
        }
        if (lStack_5b0 != 0) {
          lVar12 = lStack_5b0;
          if (lStack_5a8 != 0) {
            lVar16 = 0;
            lVar9 = lStack_5a8;
            do {
              if (*(longlong *)(lVar16 + 8 + lVar12) != 0) {
                *(undefined8 *)(lVar16 + 0x10 + lVar12) = 0;
                func_0x0001003afc60();
                *(undefined8 *)(lVar16 + 8 + lVar12) = 0;
                *(undefined8 *)(lVar16 + 0x18 + lVar12) = 0;
                lVar12 = lStack_5b0;
              }
              lVar16 = lVar16 + 0x30;
              lVar9 = lVar9 + -1;
            } while (lVar9 != 0);
          }
          lStack_5a8 = 0;
          func_0x0001003afc60(lVar12);
          lStack_5b0 = 0;
          uStack_5a0 = 0;
        }
        if (lStack_560 != 0) {
          lVar12 = lStack_560;
          if (lStack_558 != 0) {
            lVar16 = 0;
            lVar9 = lStack_558;
            do {
              if (*(longlong *)(lVar16 + lVar12) != 0) {
                *(undefined8 *)(lVar16 + 8 + lVar12) = 0;
                func_0x0001003afc60();
                *(undefined8 *)(lVar16 + lVar12) = 0;
                *(undefined8 *)(lVar16 + 0x10 + lVar12) = 0;
                lVar12 = lStack_560;
              }
              lVar16 = lVar16 + 0x18;
              lVar9 = lVar9 + -1;
            } while (lVar9 != 0);
          }
          lStack_558 = 0;
          func_0x0001003afc60(lVar12);
          lStack_560 = 0;
          uStack_550 = 0;
        }
        if (lStack_578 != 0) {
          uStack_570 = 0;
          func_0x0001003afc60();
          lStack_578 = 0;
          uStack_568 = 0;
        }
        if (puStack_5e0 == (undefined *)0x0) goto code_r0x0001003ba3a1;
        uStack_5d8 = 0;
        puVar10 = puStack_5e0;
        goto code_r0x0001003ba398;
      }
      if ((*param_1 < 0x49) || (puVar2 = (undefined4 *)param_1[9], puVar2 == (undefined4 *)0x0)) {
        CloseHandle(uStack_508);
      }
      else {
        *puVar2 = (undefined4)uStack_510;
        puVar2[1] = uStack_510._4_4_;
        puVar2[2] = (undefined4)uStack_508;
        puVar2[3] = uStack_508._4_4_;
        *(undefined8 *)(puVar2 + 4) = uStack_500;
      }
      if (alStack_548[0] != 0) {
        alStack_548[1] = 0;
        func_0x0001003afc60();
        alStack_548[0] = 0;
        alStack_548[2] = 0;
      }
      if (alStack_548[3] != 0) {
        alStack_548[4] = 0;
        func_0x0001003afc60();
        alStack_548[3] = 0;
        alStack_548[5] = 0;
      }
      if (puStack_590 != (undefined *)0x0) {
        lStack_588 = 0;
        func_0x0001003afc60();
        puStack_590 = (undefined *)0x0;
        uStack_580 = 0;
      }
    }
    else {
      iVar6 = (int)lStack_5a8 + -1;
      lVar12 = (longlong)iVar6;
      if (-1 < iVar6) {
        lVar9 = lVar12 * 0x30;
        uVar11 = uStack_5d8;
        do {
          lVar16 = (longlong)*(int *)(lStack_5b0 + 0x28 + lVar9);
          uVar18 = (ulonglong)*(int *)(lStack_5b0 + 0x24 + lVar9);
          uVar21 = uVar11 - 1;
          if (uVar11 == 0) {
            uVar21 = 0;
          }
          if ((uVar18 < uVar21) && (lVar16 != 0)) {
            uVar11 = lVar16 + uVar18;
            if (uVar11 < uVar21) {
              func_0x0001015f0dc6(puStack_5e0 + uVar18,puStack_5e0 + uVar11,uVar21 - uVar11);
              uVar18 = uVar18 + (uVar21 - uVar11);
            }
            uVar11 = uVar18 + 1;
            if (uStack_5d0 < uVar11) {
              puStack_5e0 = (undefined *)qvector_reserve(&puStack_5e0,puStack_5e0,uVar11,1);
            }
            puStack_5e0[uVar18] = 0;
            uStack_5d8 = uVar11;
          }
          lVar9 = lVar9 + -0x30;
          lVar12 = lVar12 + -1;
        } while (-1 < lVar12);
        param_2 = puStack_4f8;
      }
      uVar7 = FUN_1003b9070(&lStack_5b0,param_2,&uStack_4e8);
      if (uVar7 != 0xffffffff) goto code_r0x0001003b9e8c;
      if ((_debug & 0x4000000) != 0) {
        if (param_2 == (undefined8 *)0x0) {
          puVar10 = &UNK_1019c81c8;
        }
        else if (param_2[1] != 0) {
          puVar10 = (undefined *)*param_2;
        }
        FUN_10004bc80(&UNK_1019c81e8,puVar10);
      }
    }
    if (lStack_5b0 != 0) {
      lVar12 = lStack_5b0;
      if (lStack_5a8 != 0) {
        lVar16 = 0;
        lVar9 = lStack_5a8;
        do {
          if (*(longlong *)(lVar16 + 8 + lVar12) != 0) {
            *(undefined8 *)(lVar16 + 0x10 + lVar12) = 0;
            func_0x0001003afc60();
            *(undefined8 *)(lVar16 + 8 + lVar12) = 0;
            *(undefined8 *)(lVar16 + 0x18 + lVar12) = 0;
            lVar12 = lStack_5b0;
          }
          lVar16 = lVar16 + 0x30;
          lVar9 = lVar9 + -1;
        } while (lVar9 != 0);
      }
      lStack_5a8 = 0;
      func_0x0001003afc60(lVar12);
      lStack_5b0 = 0;
      uStack_5a0 = 0;
    }
    if (lStack_560 != 0) {
      lVar12 = lStack_560;
      if (lStack_558 != 0) {
        lVar16 = 0;
        lVar9 = lStack_558;
        do {
          if (*(longlong *)(lVar16 + lVar12) != 0) {
            *(undefined8 *)(lVar16 + 8 + lVar12) = 0;
            func_0x0001003afc60();
            *(undefined8 *)(lVar16 + lVar12) = 0;
            *(undefined8 *)(lVar16 + 0x10 + lVar12) = 0;
            lVar12 = lStack_560;
          }
          lVar16 = lVar16 + 0x18;
          lVar9 = lVar9 + -1;
        } while (lVar9 != 0);
      }
      lStack_558 = 0;
      func_0x0001003afc60(lVar12);
      lStack_560 = 0;
      uStack_550 = 0;
    }
    if (lStack_578 != 0) {
      uStack_570 = 0;
      func_0x0001003afc60();
      lStack_578 = 0;
      uStack_568 = 0;
    }
    if (puStack_5e0 != (undefined *)0x0) {
      uStack_5d8 = 0;
      func_0x0001003afc60();
    }
  }
  else {
    cVar5 = qfileexist(auStack_478);
code_r0x0001003b9b8c:
    if (cVar5 != '\0') goto code_r0x0001003b9b95;
    puStack_5f8 = (undefined *)0x0;
    lStack_5f0 = 0;
    uStack_5e8 = 0;
    FUN_10002cc20(&puStack_5f8,&UNK_1019c8238,auStack_478);
    if ((_debug & 0x4000000) != 0) {
      if (lStack_5f0 != 0) {
        puVar10 = puStack_5f8;
      }
      FUN_10004bc80(&UNK_10198f5c8,puVar10);
    }
    if (param_2 != (undefined8 *)0x0) {
      puVar10 = (undefined *)*param_2;
      lVar12 = param_2[1];
      uVar14 = param_2[2];
      *param_2 = puStack_5f8;
      param_2[1] = lStack_5f0;
      param_2[2] = uStack_5e8;
      puStack_5f8 = puVar10;
      lStack_5f0 = lVar12;
      uStack_5e8 = uVar14;
    }
    if (puStack_5f8 == (undefined *)0x0) goto code_r0x0001003ba3a1;
    lStack_5f0 = 0;
    puVar10 = puStack_5f8;
code_r0x0001003ba398:
    func_0x0001003afc60(puVar10);
  }
code_r0x0001003ba3a1:
  if (puStack_5c8 != (undefined *)0x0) {
    lStack_5c0 = 0;
    func_0x0001003afc60();
  }
  FUN_1015efaf0(uStack_48 ^ (ulonglong)auStack_648);
  return;
}

