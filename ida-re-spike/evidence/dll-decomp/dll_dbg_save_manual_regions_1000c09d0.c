// requested: dbg_save_manual_regions
// resolved: dbg_save_manual_regions @ 1000c09d0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void dbg_save_manual_regions(longlong *param_1)

{
  undefined1 uVar1;
  code *pcVar2;
  longlong lVar3;
  ulonglong uVar4;
  ulonglong uVar5;
  ulonglong uVar6;
  undefined *puVar7;
  undefined8 *puVar8;
  longlong *plVar9;
  int iVar10;
  undefined1 auStack_e8 [32];
  undefined8 uStack_c8;
  undefined4 uStack_c0;
  longlong lStack_b8;
  ulonglong uStack_b0;
  ulonglong uStack_a8;
  undefined8 uStack_a0;
  longlong lStack_98;
  longlong *plStack_90;
  undefined8 *puStack_88;
  undefined1 auStack_80 [5];
  undefined1 auStack_7b [3];
  undefined1 auStack_78 [5];
  undefined1 auStack_73 [3];
  undefined1 auStack_70 [10];
  undefined1 auStack_66 [6];
  undefined1 auStack_60 [10];
  undefined1 auStack_56 [6];
  undefined1 auStack_50 [10];
  undefined1 auStack_46 [6];
  ulonglong uStack_40;
  
                    /* 0xc09d0  259  dbg_save_manual_regions */
  puVar8 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  uStack_40 = _DAT_101fb7140 ^ (ulonglong)auStack_e8;
  uStack_a0 = 0xffffffffffffffff;
  plStack_90 = param_1;
  puStack_88 = puVar8;
  FUN_100363aa0(&uStack_a0,*puVar8,&UNK_101996278,0);
  if (param_1[1] == 0) {
    func_0x000100363860(&uStack_a0,*puVar8,0,0x52);
  }
  else {
    lStack_b8 = 0;
    uStack_b0 = 0;
    uStack_a8 = 0;
    FUN_10004bdc0(&lStack_b8);
    iVar10 = 0;
    if (param_1[1] != 0) {
      lStack_98 = 0;
      do {
        plVar9 = (longlong *)(*param_1 + lStack_98);
        lVar3 = pack_dq(auStack_70,auStack_66,*plVar9);
        uVar4 = uStack_b0;
        lVar3 = lVar3 - (longlong)auStack_70;
        if (lVar3 != 0) {
          uVar5 = lVar3 + uStack_b0;
          if (uVar5 < uStack_b0) {
            uVar5 = 0x7fffffffffffffff;
          }
          if (uStack_b0 < uVar5) {
            if (uStack_a8 < uVar5) {
              lStack_b8 = qvector_reserve(&lStack_b8,lStack_b8,uVar5,1);
            }
            func_0x0001015f0dcc(lStack_b8 + uStack_b0,0,uVar5 - uStack_b0);
            uStack_b0 = uVar5;
          }
          else if ((uVar5 != uStack_b0) && (uVar5 < uStack_b0)) {
            uStack_b0 = uVar5;
          }
          func_0x0001015f0de4(lStack_b8 + uVar4,auStack_70,lVar3);
        }
        lVar3 = pack_dq(auStack_60,auStack_56,plVar9[1] - *plVar9);
        uVar4 = uStack_b0;
        lVar3 = lVar3 - (longlong)auStack_60;
        if (lVar3 != 0) {
          uVar5 = lVar3 + uStack_b0;
          if (uVar5 < uStack_b0) {
            uVar5 = 0x7fffffffffffffff;
          }
          if (uStack_b0 < uVar5) {
            if (uStack_a8 < uVar5) {
              lStack_b8 = qvector_reserve(&lStack_b8,lStack_b8,uVar5,1);
            }
            func_0x0001015f0dcc(lStack_b8 + uStack_b0,0,uVar5 - uStack_b0);
            uStack_b0 = uVar5;
          }
          else if ((uVar5 != uStack_b0) && (uVar5 < uStack_b0)) {
            uStack_b0 = uVar5;
          }
          func_0x0001015f0de4(lStack_b8 + uVar4,auStack_60,lVar3);
        }
        lVar3 = pack_dq(auStack_50,auStack_46,plVar9[8]);
        uVar4 = uStack_b0;
        lVar3 = lVar3 - (longlong)auStack_50;
        if (lVar3 != 0) {
          uVar5 = lVar3 + uStack_b0;
          if (uVar5 < uStack_b0) {
            uVar5 = 0x7fffffffffffffff;
          }
          if (uStack_b0 < uVar5) {
            if (uStack_a8 < uVar5) {
              lStack_b8 = qvector_reserve(&lStack_b8,lStack_b8,uVar5,1);
            }
            func_0x0001015f0dcc(lStack_b8 + uStack_b0,0,uVar5 - uStack_b0);
            uStack_b0 = uVar5;
          }
          else if ((uVar5 != uStack_b0) && (uVar5 < uStack_b0)) {
            uStack_b0 = uVar5;
          }
          func_0x0001015f0de4(lStack_b8 + uVar4,auStack_50,lVar3);
        }
        if (plVar9[3] == 0) {
          puVar7 = &UNK_10198c24b;
        }
        else {
          puVar7 = &UNK_10198f3cf;
          if ((undefined *)plVar9[2] != (undefined *)0x0) {
            puVar7 = (undefined *)plVar9[2];
          }
        }
        uVar4 = func_0x0001015f0e20(puVar7);
        if (0xffffffff < uVar4) {
code_r0x0001000bfaad:
          if (under_debugger == '\0') {
            interr(4);
            pcVar2 = (code *)swi(3);
            (*pcVar2)();
            return;
          }
          pcVar2 = (code *)swi(3);
          (*pcVar2)();
          return;
        }
        lVar3 = pack_dd(auStack_80,auStack_7b,uVar4 & 0xffffffff);
        uVar5 = uStack_b0;
        lVar3 = lVar3 - (longlong)auStack_80;
        if (lVar3 != 0) {
          uVar6 = lVar3 + uStack_b0;
          if (uVar6 < uStack_b0) {
            uVar6 = 0x7fffffffffffffff;
          }
          if (uStack_b0 < uVar6) {
            if (uStack_a8 < uVar6) {
              lStack_b8 = qvector_reserve(&lStack_b8,lStack_b8,uVar6,1);
            }
            func_0x0001015f0dcc(lStack_b8 + uStack_b0,0,uVar6 - uStack_b0);
            uStack_b0 = uVar6;
          }
          else if ((uVar6 != uStack_b0) && (uVar6 < uStack_b0)) {
            uStack_b0 = uVar6;
          }
          func_0x0001015f0de4(lStack_b8 + uVar5,auStack_80,lVar3);
        }
        uVar5 = uStack_b0;
        if (uVar4 != 0) {
          uVar6 = uVar4 + uStack_b0;
          if (uVar6 < uStack_b0) {
            uVar6 = 0x7fffffffffffffff;
          }
          if (uStack_b0 < uVar6) {
            if (uStack_a8 < uVar6) {
              lStack_b8 = qvector_reserve(&lStack_b8,lStack_b8,uVar6,1);
            }
            func_0x0001015f0dcc(lStack_b8 + uStack_b0,0,uVar6 - uStack_b0);
            uStack_b0 = uVar6;
          }
          else if ((uVar6 != uStack_b0) && (uVar6 < uStack_b0)) {
            uStack_b0 = uVar6;
          }
          func_0x0001015f0de4(lStack_b8 + uVar5,puVar7,uVar4);
        }
        if (plVar9[6] == 0) {
          puVar7 = &UNK_10198c24b;
        }
        else {
          puVar7 = &UNK_10198f3cf;
          if ((undefined *)plVar9[5] != (undefined *)0x0) {
            puVar7 = (undefined *)plVar9[5];
          }
        }
        uVar4 = func_0x0001015f0e20(puVar7);
        if (0xffffffff < uVar4) goto code_r0x0001000bfaad;
        lVar3 = pack_dd(auStack_78,auStack_73,uVar4 & 0xffffffff);
        uVar5 = uStack_b0;
        lVar3 = lVar3 - (longlong)auStack_78;
        if (lVar3 != 0) {
          uVar6 = uStack_b0 + lVar3;
          if (uVar6 < uStack_b0) {
            uVar6 = 0x7fffffffffffffff;
          }
          if (uStack_b0 < uVar6) {
            if (uStack_a8 < uVar6) {
              lStack_b8 = qvector_reserve(&lStack_b8,lStack_b8,uVar6,1);
            }
            func_0x0001015f0dcc(lStack_b8 + uStack_b0,0,uVar6 - uStack_b0);
            uStack_b0 = uVar6;
          }
          else if ((uVar6 != uStack_b0) && (uVar6 < uStack_b0)) {
            uStack_b0 = uVar6;
          }
          func_0x0001015f0de4(lStack_b8 + uVar5,auStack_78,lVar3);
        }
        uVar5 = uStack_b0;
        if (uVar4 != 0) {
          uVar6 = uStack_b0 + uVar4;
          if (uVar6 < uStack_b0) {
            uVar6 = 0x7fffffffffffffff;
          }
          if (uStack_b0 < uVar6) {
            if (uStack_a8 < uVar6) {
              lStack_b8 = qvector_reserve(&lStack_b8,lStack_b8,uVar6,1);
            }
            func_0x0001015f0dcc(lStack_b8 + uStack_b0,0,uVar6 - uStack_b0);
            uStack_b0 = uVar6;
          }
          else if ((uVar6 != uStack_b0) && (uVar6 < uStack_b0)) {
            uStack_b0 = uVar6;
          }
          func_0x0001015f0de4(lStack_b8 + uVar5,puVar7,uVar4);
        }
        uVar1 = *(undefined1 *)((longlong)plVar9 + 0x49);
        if (uStack_a8 < uStack_b0 + 1) {
          lStack_b8 = qvector_reserve(&lStack_b8,lStack_b8,uStack_b0 + 1,1);
        }
        *(undefined1 *)(uStack_b0 + lStack_b8) = uVar1;
        lVar3 = plVar9[9];
        uVar4 = uStack_b0 + 2;
        if (uStack_a8 < uVar4) {
          uStack_b0 = uStack_b0 + 1;
          lStack_b8 = qvector_reserve(&lStack_b8,lStack_b8,uVar4,1);
        }
        else {
          uStack_b0 = uStack_b0 + 1;
        }
        *(char *)(uStack_b0 + lStack_b8) = (char)lVar3;
        uStack_b0 = uStack_b0 + 1;
        iVar10 = iVar10 + 1;
        lStack_98 = lStack_98 + 0x50;
        param_1 = plStack_90;
      } while ((ulonglong)(longlong)iVar10 < (ulonglong)plStack_90[1]);
      puVar8 = puStack_88;
    }
    uStack_c0 = 0x52;
    uStack_c8 = 0;
    func_0x000100363910(&uStack_a0,*puVar8,lStack_b8,uStack_b0);
    if (lStack_b8 != 0) {
      uStack_b0 = 0;
      func_0x0001003afc60();
    }
  }
  FUN_1015efaf0(uStack_40 ^ (ulonglong)auStack_e8);
  return;
}

