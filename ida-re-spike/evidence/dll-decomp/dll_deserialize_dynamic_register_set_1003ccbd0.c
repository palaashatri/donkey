// requested: deserialize_dynamic_register_set
// resolved: deserialize_dynamic_register_set @ 1003ccbd0


void deserialize_dynamic_register_set(longlong *param_1,ulonglong *param_2)

{
  longlong *plVar1;
  ulonglong uVar2;
  undefined8 *puVar3;
  longlong *plVar4;
  char cVar5;
  char *pcVar6;
  undefined1 *puVar7;
  undefined1 uVar8;
  uint uVar9;
  undefined4 uVar10;
  longlong lVar11;
  ulonglong uVar12;
  longlong lVar13;
  longlong lVar14;
  char *pcVar15;
  uint uVar16;
  undefined8 uVar17;
  char *pcVar18;
  ulonglong *puVar19;
  undefined *puVar20;
  ulonglong uVar21;
  longlong lStackX_20;
  ulonglong uStack_98;
  undefined1 auStack_80 [8];
  longlong lStack_78;
  ulonglong uStack_70;
  longlong lStack_68;
  undefined8 uStack_60;
  undefined8 uStack_58;
  undefined8 uStack_50;
  
                    /* 0x3ccbd0  326  deserialize_dynamic_register_set */
  if (param_1 != (longlong *)0x0) {
    if (*param_1 != 0) {
      param_1[1] = 0;
      func_0x0001003afc60();
      *param_1 = 0;
      param_1[2] = 0;
    }
    if (param_1[3] != 0) {
      FUN_100036860(param_1 + 3,0);
      func_0x0001003afc60(param_1[3]);
      param_1[3] = 0;
      param_1[5] = 0;
    }
    if (param_1[6] != 0) {
      param_1[7] = 0;
      func_0x0001003afc60();
      param_1[6] = 0;
      param_1[8] = 0;
    }
    if (param_1[9] != 0) {
      FUN_10010ab10(param_1 + 9,0);
      func_0x0001003afc60(param_1[9]);
      param_1[9] = 0;
      param_1[0xb] = 0;
    }
    if (*param_2 < param_2[1]) {
      uVar9 = unpack_dd(param_2);
      uVar16 = uVar9 & 0xff;
      if ((uVar9 & 0xffffff00) != 0xffffff00) {
        uVar16 = 0;
      }
      if (uVar16 != 0) {
        uVar9 = unpack_dd(param_2,param_2[1]);
      }
      uVar21 = (ulonglong)uVar9;
      if (uVar9 != 0) {
        do {
          if ((ulonglong)param_1[5] < param_1[4] + 1U) {
            lVar11 = qvector_reserve(param_1 + 3,param_1[3],param_1[4] + 1U,0x18);
            param_1[3] = lVar11;
          }
          puVar3 = (undefined8 *)(param_1[3] + param_1[4] * 0x18);
          *puVar3 = 0;
          puVar3[1] = 0;
          puVar3[2] = 0;
          param_1[4] = param_1[4] + 1;
          pcVar6 = (char *)*param_2;
          pcVar15 = pcVar6;
          do {
            if ((char *)param_2[1] <= pcVar15) goto code_r0x0001003ccd47;
            cVar5 = *pcVar15;
            pcVar15 = pcVar15 + 1;
          } while (cVar5 != '\0');
          *param_2 = (ulonglong)pcVar15;
          if ((pcVar6 == (char *)0x0) || (lVar11 = func_0x0001015f0e20(pcVar6), lVar11 == 0)) {
code_r0x0001003ccd47:
            puVar3[1] = 0;
          }
          else {
            FUN_10002b4d0(puVar3,pcVar6,lVar11);
          }
          if (puVar3[1] == 0) {
            puVar20 = &UNK_10198c24b;
          }
          else {
            puVar20 = (undefined *)*puVar3;
          }
          lVar11 = param_1[6];
          if ((ulonglong)param_1[8] < param_1[7] + 1U) {
            lVar11 = qvector_reserve(param_1 + 6,lVar11,param_1[7] + 1U,8);
            param_1[6] = lVar11;
          }
          *(undefined **)(lVar11 + param_1[7] * 8) = puVar20;
          param_1[7] = param_1[7] + 1;
          uVar21 = uVar21 - 1;
        } while (uVar21 != 0);
      }
      lVar11 = param_1[6];
      if ((ulonglong)param_1[8] < param_1[7] + 1U) {
        lVar11 = qvector_reserve(param_1 + 6,lVar11,param_1[7] + 1U,8);
        param_1[6] = lVar11;
      }
      *(undefined8 *)(lVar11 + param_1[7] * 8) = 0;
      param_1[7] = param_1[7] + 1;
      uVar9 = unpack_dd(param_2,param_2[1]);
      uStack_98 = (ulonglong)uVar9;
      uVar21 = param_1[10];
      if (uStack_98 != uVar21) {
        uStack_60 = 0;
        uStack_58 = 0;
        uStack_50 = 0;
        if (uStack_98 < uVar21) {
          FUN_10010ab10(param_1 + 9,uStack_98);
        }
        else if (uVar21 < uStack_98) {
          if ((&uStack_60 < (undefined8 *)param_1[9]) ||
             ((undefined8 *)param_1[9] + param_1[0xb] * 3 <= &uStack_60)) {
            FUN_1003cc880(param_1 + 9,uStack_98,&uStack_60);
          }
          else {
            lStack_78 = 0;
            uStack_70 = 0;
            lStack_68 = 0;
            FUN_1003cc880(param_1 + 9,uStack_98,&lStack_78);
          }
        }
      }
      if (uStack_98 != 0) {
        plVar1 = param_1 + 3;
        lStackX_20 = 0;
        do {
          puVar19 = (ulonglong *)(param_1[9] + lStackX_20);
          uVar9 = unpack_dd(param_2,param_2[1]);
          uVar21 = (ulonglong)uVar9;
          if (uVar21 < puVar19[1]) {
code_r0x0001003ccf5f:
            puVar19[1] = uVar21;
          }
          else if (puVar19[1] < uVar21) {
            puVar7 = (undefined1 *)*puVar19;
            if ((auStack_80 < puVar7) || (puVar7 + puVar19[2] * 8 <= auStack_80)) {
              if (puVar19[2] < uVar21) {
                uVar12 = qvector_reserve(puVar19,puVar7,uVar21,8);
                *puVar19 = uVar12;
              }
              for (uVar12 = puVar19[1]; uVar12 < uVar21; uVar12 = uVar12 + 1) {
                *(undefined8 *)(*puVar19 + uVar12 * 8) = 0;
              }
            }
            else {
              if (puVar19[2] < uVar21) {
                uVar12 = qvector_reserve(puVar19,puVar7,uVar9,8);
                *puVar19 = uVar12;
              }
              for (uVar12 = puVar19[1]; uVar12 < uVar21; uVar12 = uVar12 + 1) {
                *(undefined8 *)(*puVar19 + uVar12 * 8) = 0;
              }
            }
            goto code_r0x0001003ccf5f;
          }
          uVar12 = 0;
          if (uVar21 != 0) {
            do {
              pcVar18 = (char *)0x0;
              pcVar6 = (char *)*param_2;
              pcVar15 = pcVar6;
              do {
                if ((char *)param_2[1] <= pcVar15) goto code_r0x0001003ccfa7;
                cVar5 = *pcVar15;
                pcVar15 = pcVar15 + 1;
              } while (cVar5 != '\0');
              *param_2 = (ulonglong)pcVar15;
              pcVar18 = pcVar6;
code_r0x0001003ccfa7:
              lStack_78 = 0;
              uStack_70 = 0;
              lStack_68 = 0;
              if (pcVar18 != (char *)0x0) {
                lVar11 = func_0x0001015f0e20(pcVar18);
                uVar2 = lVar11 + 1;
                lVar13 = 0;
                if (uVar2 != 0) {
                  lVar13 = qvector_reserve(&lStack_78,0,uVar2,1);
                  lStack_78 = lVar13;
                }
                uStack_70 = uVar2;
                func_0x0001015f0dc6(lVar13,pcVar18,lVar11);
                *(undefined1 *)(lStack_78 + lVar11) = 0;
              }
              if (1 < uStack_70) {
                if ((ulonglong)param_1[5] < param_1[4] + 1U) {
                  lVar11 = qvector_reserve(plVar1,*plVar1,param_1[4] + 1U,0x18);
                  *plVar1 = lVar11;
                }
                plVar4 = (longlong *)(*plVar1 + param_1[4] * 0x18);
                *plVar4 = 0;
                plVar4[1] = 0;
                plVar4[2] = 0;
                param_1[4] = param_1[4] + 1;
                lVar11 = *plVar4;
                uVar2 = plVar4[1];
                lVar13 = plVar4[2];
                *plVar4 = lStack_78;
                plVar4[1] = uStack_70;
                plVar4[2] = lStack_68;
                puVar20 = &UNK_10198c24b;
                if (plVar4[1] != 0) {
                  puVar20 = (undefined *)*plVar4;
                }
                *(undefined **)(*puVar19 + uVar12 * 8) = puVar20;
                lStack_78 = lVar11;
                uStack_70 = uVar2;
                lStack_68 = lVar13;
              }
              if (lStack_78 != 0) {
                uStack_70 = 0;
                func_0x0001003afc60();
              }
              uVar12 = uVar12 + 1;
            } while (uVar12 < uVar21);
          }
          lStackX_20 = lStackX_20 + 0x18;
          uStack_98 = uStack_98 - 1;
        } while (uStack_98 != 0);
      }
      uVar9 = unpack_dd(param_2,param_2[1]);
      for (uVar21 = (ulonglong)uVar9; uVar21 != 0; uVar21 = uVar21 - 1) {
        if ((ulonglong)param_1[2] < param_1[1] + 1U) {
          lVar11 = qvector_reserve(param_1,*param_1,param_1[1] + 1U,0x20);
          *param_1 = lVar11;
        }
        lVar13 = param_1[1] * 0x20;
        lVar11 = *param_1;
        param_1[1] = param_1[1] + 1;
        if ((ulonglong)param_1[5] < param_1[4] + 1U) {
          lVar14 = qvector_reserve(param_1 + 3,param_1[3],param_1[4] + 1U,0x18);
          param_1[3] = lVar14;
        }
        puVar3 = (undefined8 *)(param_1[3] + param_1[4] * 0x18);
        *puVar3 = 0;
        puVar3[1] = 0;
        puVar3[2] = 0;
        param_1[4] = param_1[4] + 1;
        pcVar6 = (char *)*param_2;
        pcVar15 = pcVar6;
        do {
          if ((char *)param_2[1] <= pcVar15) goto code_r0x0001003cd1bc;
          cVar5 = *pcVar15;
          pcVar15 = pcVar15 + 1;
        } while (cVar5 != '\0');
        *param_2 = (ulonglong)pcVar15;
        if ((pcVar6 == (char *)0x0) || (lVar14 = func_0x0001015f0e20(pcVar6), lVar14 == 0)) {
code_r0x0001003cd1bc:
          puVar3[1] = 0;
        }
        else {
          FUN_10002b4d0(puVar3,pcVar6,lVar14);
        }
        puVar20 = &UNK_10198c24b;
        if (puVar3[1] != 0) {
          puVar20 = (undefined *)*puVar3;
        }
        *(undefined **)(lVar13 + lVar11) = puVar20;
        uVar10 = unpack_dd(param_2,param_2[1]);
        *(undefined4 *)(lVar13 + 8 + lVar11) = uVar10;
        uVar8 = unpack_dd(param_2,param_2[1]);
        *(undefined1 *)(lVar13 + 0xc + lVar11) = uVar8;
        uVar8 = unpack_dd(param_2,param_2[1]);
        *(undefined1 *)(lVar13 + 0xd + lVar11) = uVar8;
        uVar9 = unpack_dd(param_2);
        uVar12 = (ulonglong)uVar9;
        if ((uVar12 == 0) || ((ulonglong)param_1[10] < uVar12)) {
          uVar17 = 0;
        }
        else {
          uVar17 = *(undefined8 *)(param_1[9] + -0x18 + uVar12 * 0x18);
        }
        *(undefined8 *)(lVar13 + 0x10 + lVar11) = uVar17;
        lVar14 = unpack_dq(param_2,param_2[1]);
        *(longlong *)(lVar13 + 0x18 + lVar11) = lVar14 + -1;
      }
      if (uVar16 != 0) {
        uVar10 = unpack_dd(param_2,param_2[1]);
        *(undefined4 *)(param_1 + 0xc) = uVar10;
      }
    }
  }
  return;
}

