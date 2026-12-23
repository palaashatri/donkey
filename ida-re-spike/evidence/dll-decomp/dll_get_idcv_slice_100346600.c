// requested: get_idcv_slice
// resolved: get_idcv_slice @ 100346600


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void get_idcv_slice(undefined4 *param_1,char *param_2,ulonglong param_3,ulonglong param_4,
                   byte param_5)

{
  longlong lVar1;
  undefined4 uVar2;
  undefined4 uVar3;
  undefined8 uVar4;
  undefined8 uVar5;
  char cVar6;
  int iVar7;
  ulonglong uVar8;
  undefined2 *puVar9;
  longlong lVar10;
  longlong lVar11;
  undefined8 uVar12;
  ulonglong uVar13;
  undefined *puVar14;
  longlong *plVar15;
  ulonglong uVar16;
  longlong *plVar17;
  char *pcVar18;
  longlong *plVar19;
  char *pcVar20;
  ulonglong uVar21;
  undefined1 auStack_f8 [32];
  undefined2 *puStack_d8;
  longlong lStack_d0;
  undefined8 uStack_c8;
  undefined4 uStack_c0;
  undefined4 uStack_bc;
  undefined8 uStack_b8;
  undefined8 uStack_b0;
  undefined8 uStack_a8;
  longlong *plStack_a0;
  ulonglong uStack_98;
  ulonglong uStack_90;
  longlong lStack_88;
  longlong lStack_80;
  undefined8 uStack_78;
  undefined1 auStack_70 [32];
  ulonglong uStack_50;
  
                    /* 0x346600  658  get_idcv_slice */
  uStack_50 = _DAT_101fb7140 ^ (ulonglong)auStack_f8;
  uStack_98 = param_3;
  if ((param_1 == (undefined4 *)0x0) || (param_2 == (char *)0x0)) {
code_r0x000100346ab5:
    func_0x0001003b4090(0x620);
  }
  else {
    cVar6 = *param_2;
    while (cVar6 != '\x05') {
      if (cVar6 == '\a') {
        uVar21 = *(longlong *)(param_2 + 0x10) - 1;
        if (*(longlong *)(param_2 + 0x10) == 0) {
          uVar21 = 0;
        }
        uVar8 = param_3 + uVar21;
        if (-1 < (longlong)param_3) {
          uVar8 = param_3;
        }
        uVar16 = 0;
        if (-1 < (longlong)uVar8) {
          uVar16 = uVar8;
        }
        if (uVar21 < uVar16) {
          uVar16 = uVar21;
        }
        if ((param_5 & 1) != 0) {
          param_4 = uVar16 + 1;
        }
        uVar8 = uVar21 + param_4;
        if (-1 < (longlong)param_4) {
          uVar8 = param_4;
        }
        uVar13 = 0;
        if (-1 < (longlong)uVar8) {
          uVar13 = uVar8;
        }
        if (uVar21 < uVar13) {
          uVar13 = uVar21;
        }
        uVar21 = uVar16;
        if (uVar16 <= uVar13) {
          uVar21 = uVar13;
        }
        lVar10 = uVar21 - uVar16;
        lVar1 = *(longlong *)(param_2 + 8);
        puStack_d8 = (undefined2 *)0x0;
        lStack_d0 = 0;
        uStack_c8 = 0;
        if (lVar10 != 0) {
          lVar11 = lVar10 + 1;
          if (lVar11 != 0) {
            puStack_d8 = (undefined2 *)qvector_reserve(&puStack_d8,0,lVar11,1);
          }
          lStack_d0 = lVar11;
          func_0x0001015f0dc6(puStack_d8,uVar16 + lVar1,lVar10);
          *(undefined1 *)((longlong)puStack_d8 + lVar10) = 0;
        }
        free_idcv(param_1);
        *(undefined1 *)param_1 = 7;
        *(undefined2 **)(param_1 + 2) = puStack_d8;
        *(longlong *)(param_1 + 4) = lStack_d0;
        *(undefined8 *)(param_1 + 6) = uStack_c8;
        goto code_r0x000100346abf;
      }
      if (cVar6 != '\n') goto code_r0x000100346ab5;
      param_2 = (char *)deref_idcv(param_2,0);
      if (param_2 == (char *)0x0) {
        func_0x0001003b3dc0();
        goto code_r0x000100346abf;
      }
      cVar6 = *param_2;
    }
    if ((param_5 & 1) == 0) {
      uStack_c0._1_3_ = (undefined3)((uint)uStack_c0 >> 8);
      uStack_c0._0_1_ = 2;
      uStack_b0 = 0;
      uStack_a8 = 0;
      uStack_b8 = 0;
      free_idcv(&uStack_c0);
      uStack_c0 = CONCAT31(uStack_c0._1_3_,5);
      uStack_90 = FUN_1015ef998(0x18);
      if (uStack_90 == 0) {
        uStack_b8 = 0;
      }
      else {
        uStack_b8 = FUN_100348ac0(uStack_90,0);
      }
      plVar17 = *(longlong **)(param_2 + 8);
      puStack_d8 = (undefined2 *)0x0;
      lStack_d0 = 0;
      uStack_c8 = 0;
      plStack_a0 = plVar17;
      puVar9 = (undefined2 *)qvector_reserve(&puStack_d8,0,3,1);
      lStack_d0 = 3;
      *puVar9 = 0xff2f;
      *(undefined1 *)(puVar9 + 1) = 0;
      plVar17 = (longlong *)*plVar17;
      plVar19 = (longlong *)plVar17[1];
      puStack_d8 = puVar9;
      if (*(char *)((longlong)plVar19 + 0x19) == '\0') {
        do {
          puVar14 = &UNK_10198c24b;
          if (plVar19[5] != 0) {
            puVar14 = (undefined *)plVar19[4];
          }
          iVar7 = func_0x0001015f0e32(puVar14,puVar9);
          plVar15 = plVar19 + 2;
          if (-1 < iVar7) {
            plVar15 = plVar19;
            plVar17 = plVar19;
          }
          plVar19 = (longlong *)*plVar15;
        } while (*(char *)((longlong)plVar19 + 0x19) == '\0');
        param_3 = uStack_98;
      }
      if (puVar9 != (undefined2 *)0x0) {
        lStack_d0 = 0;
        func_0x0001003afc60(puVar9);
        puStack_d8 = (undefined2 *)0x0;
        uStack_c8 = 0;
      }
      if (plVar17 != (longlong *)*plStack_a0) {
        while( true ) {
          pcVar18 = "";
          if (plVar17[5] != 0) {
            pcVar18 = (char *)plVar17[4];
          }
          iVar7 = func_0x0001015f0e32(pcVar18,&UNK_1019bfa64);
          if (-1 < iVar7) break;
          cVar6 = *pcVar18;
          if (cVar6 != '\0') {
            if (cVar6 == '0') {
              if (pcVar18[1] != '\0') goto code_r0x000100346a23;
            }
            else {
              pcVar20 = pcVar18;
              do {
                if ((cVar6 < '\0') || (iVar7 = isdigit(cVar6), iVar7 == 0))
                goto code_r0x000100346a23;
                pcVar20 = pcVar20 + 1;
                cVar6 = *pcVar20;
              } while (cVar6 != '\0');
            }
            qsscanf(pcVar18,&UNK_10198f768,&uStack_90);
            if ((param_3 <= uStack_90) && ((param_4 == 0x7fffffff || (uStack_90 < param_4)))) {
              qsnprintf(auStack_70,0x20,&UNK_10198f768,uStack_90 - param_3);
              if ((char)uStack_c0 == '\x05') {
                lStack_88 = 0;
                lStack_80 = 0;
                uStack_78 = 0;
                lVar10 = func_0x0001015f0e20(auStack_70);
                lVar1 = lVar10 + 1;
                lVar11 = 0;
                if (lVar1 != 0) {
                  lVar11 = qvector_reserve(&lStack_88,0,lVar1,1);
                  lStack_88 = lVar11;
                }
                lStack_80 = lVar1;
                func_0x0001015f0dc6(lVar11,auStack_70,lVar10);
                *(undefined1 *)(lStack_88 + lVar10) = 0;
                uVar12 = FUN_10033d690(uStack_b8,&lStack_88);
                copy_idcv(uVar12,plVar17 + 7);
                if (lStack_88 != 0) {
                  lStack_80 = 0;
                  func_0x0001003afc60();
                }
              }
              else {
                iVar7 = func_0x0001003b4090(0x5fc);
                if (iVar7 != 0) {
                  free_idcv(&uStack_c0);
                  goto code_r0x000100346abf;
                }
              }
            }
          }
code_r0x000100346a23:
          plVar19 = (longlong *)plVar17[2];
          if (*(char *)((longlong)plVar19 + 0x19) == '\0') {
            cVar6 = *(char *)(*plVar19 + 0x19);
            plVar17 = plVar19;
            plVar19 = (longlong *)*plVar19;
            while (cVar6 == '\0') {
              cVar6 = *(char *)(*plVar19 + 0x19);
              plVar17 = plVar19;
              plVar19 = (longlong *)*plVar19;
            }
          }
          else {
            cVar6 = *(char *)(plVar17[1] + 0x19);
            plVar15 = (longlong *)plVar17[1];
            plVar19 = plVar17;
            while ((plVar17 = plVar15, cVar6 == '\0' && (plVar19 == (longlong *)plVar17[2]))) {
              cVar6 = *(char *)(plVar17[1] + 0x19);
              plVar15 = (longlong *)plVar17[1];
              plVar19 = plVar17;
            }
          }
          if (plVar17 == (longlong *)*plStack_a0) break;
          param_3 = uStack_98;
        }
      }
      uVar2 = *param_1;
      uVar3 = param_1[1];
      uVar12 = *(undefined8 *)(param_1 + 2);
      uVar4 = *(undefined8 *)(param_1 + 4);
      uVar5 = *(undefined8 *)(param_1 + 6);
      *param_1 = uStack_c0;
      param_1[1] = uStack_bc;
      param_1[2] = (undefined4)uStack_b8;
      param_1[3] = uStack_b8._4_4_;
      param_1[4] = (undefined4)uStack_b0;
      param_1[5] = uStack_b0._4_4_;
      param_1[6] = (undefined4)uStack_a8;
      param_1[7] = uStack_a8._4_4_;
      uStack_c0 = uVar2;
      uStack_bc = uVar3;
      uStack_b8 = uVar12;
      uStack_b0 = uVar4;
      uStack_a8 = uVar5;
      free_idcv(&uStack_c0);
    }
    else {
      qsnprintf(auStack_70,0x20,&UNK_10198f768,param_3);
      get_idcv_attr(param_1,param_2,auStack_70,0);
    }
  }
code_r0x000100346abf:
  FUN_1015efaf0(uStack_50 ^ (ulonglong)auStack_f8);
  return;
}

