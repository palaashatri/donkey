// requested: get_tinfo_attrs
// resolved: get_tinfo_attrs @ 1000e1d30


ulonglong get_tinfo_attrs(ulonglong param_1,undefined8 *param_2,char param_3)

{
  ulonglong uVar1;
  int iVar2;
  longlong lVar3;
  ulonglong *puVar4;
  ulonglong *puVar5;
  undefined8 *puVar6;
  undefined8 uVar7;
  undefined8 *puVar8;
  undefined *puVar9;
  undefined *puVar10;
  longlong *plVar11;
  undefined8 *puVar12;
  longlong lVar13;
  undefined8 *puVar14;
  longlong lVar15;
  longlong lVar16;
  bool bVar17;
  undefined8 *puStack_68;
  longlong lStack_60;
  ulonglong uStack_58;
  undefined8 *puStack_50;
  longlong lStack_48;
  ulonglong uStack_40;
  
                    /* 0xe1d30  814  get_tinfo_attrs */
  puVar4 = (ulonglong *)**(longlong **)(lRam0000000101fddb40 + 0x668);
  puVar8 = (undefined8 *)puVar4[0xe0];
  if (param_1 < 0x100) goto code_r0x0001000d2945;
  lVar3 = FUN_1000d2390(puVar8);
  puVar4 = (ulonglong *)FUN_1000d2390(puVar8,param_1);
  puVar5 = puVar4;
  if ((*(byte *)((longlong)puVar4 + 0x44) & 0x70) == 0x70) {
    if (0xff < *puVar4) {
      puVar5 = (ulonglong *)FUN_1000d2390(puVar8);
      goto code_r0x0001000d25a4;
    }
    puVar5 = (ulonglong *)0x0;
  }
  else {
code_r0x0001000d25a4:
    puVar4 = (ulonglong *)0x0;
    if ((puVar5 != (ulonglong *)0x0) &&
       (puVar4 = (ulonglong *)FUN_1000d7d90(puVar5,*puVar8,param_1 & 0xff,1), (char)puVar4 == '\0'))
    goto code_r0x0001000d2945;
  }
  if (lVar3 != 0) {
    puStack_68 = (undefined8 *)0x0;
    lStack_60 = 0;
    uStack_58 = 0;
    if (param_3 == '\0') {
      if (*(longlong *)(lVar3 + 0x28) != 0) {
        FUN_1000c45d0(&puStack_50);
        if (puStack_68 != (undefined8 *)0x0) {
          if (lStack_60 != 0) {
            lVar13 = 0;
            lVar3 = lStack_60;
            do {
              plVar11 = (longlong *)((longlong)puStack_68 + lVar13);
              if (plVar11[3] != 0) {
                plVar11[4] = 0;
                func_0x0001003afc60();
                plVar11[3] = 0;
                plVar11[5] = 0;
              }
              if (*plVar11 != 0) {
                plVar11[1] = 0;
                func_0x0001003afc60();
                *plVar11 = 0;
                plVar11[2] = 0;
              }
              lVar13 = lVar13 + 0x30;
              lVar3 = lVar3 + -1;
            } while (lVar3 != 0);
          }
          lStack_60 = 0;
          func_0x0001003afc60(puStack_68);
        }
        puStack_68 = puStack_50;
        lStack_60 = lStack_48;
        uStack_58 = uStack_40;
      }
    }
    else {
      if ((puVar5 != (ulonglong *)0x0) && (puVar5[5] != 0)) {
        FUN_1000c45d0(&puStack_50);
        if (puStack_68 != (undefined8 *)0x0) {
          if (lStack_60 != 0) {
            lVar15 = 0;
            lVar13 = lStack_60;
            do {
              plVar11 = (longlong *)((longlong)puStack_68 + lVar15);
              if (plVar11[3] != 0) {
                plVar11[4] = 0;
                func_0x0001003afc60();
                plVar11[3] = 0;
                plVar11[5] = 0;
              }
              if (*plVar11 != 0) {
                plVar11[1] = 0;
                func_0x0001003afc60();
                *plVar11 = 0;
                plVar11[2] = 0;
              }
              lVar15 = lVar15 + 0x30;
              lVar13 = lVar13 + -1;
            } while (lVar13 != 0);
          }
          lStack_60 = 0;
          func_0x0001003afc60(puStack_68);
        }
        puStack_68 = puStack_50;
        lStack_60 = lStack_48;
        uStack_58 = uStack_40;
      }
      puVar8 = *(undefined8 **)(lVar3 + 0x28);
      if (puVar8 != (undefined8 *)0x0) {
        puVar14 = (undefined8 *)*puVar8;
        puVar6 = puVar14 + puVar8[1] * 6;
        lVar13 = (longlong)(int)lStack_60;
        puVar8 = puStack_68;
        lVar3 = lStack_60;
        for (; puStack_68 = puVar8, lStack_60 = lVar3, puVar14 != puVar6; puVar14 = puVar14 + 6) {
          lVar15 = 0;
          if (0 < lVar13) {
            lVar16 = puVar14[1];
            puVar12 = puVar8;
            do {
              puVar10 = &UNK_10198c24b;
              if (lVar16 != 0) {
                puVar10 = (undefined *)*puVar14;
              }
              puVar9 = &UNK_10198c24b;
              if (puVar12[1] != 0) {
                puVar9 = (undefined *)*puVar12;
              }
              iVar2 = func_0x0001015f0e32(puVar9,puVar10);
              if (iVar2 == 0) goto code_r0x0001000d2711;
              lVar15 = lVar15 + 1;
              puVar12 = puVar12 + 6;
            } while (lVar15 < lVar13);
          }
          if (lVar15 == lVar13) {
            if (uStack_58 < lVar3 + 1U) {
              puVar8 = (undefined8 *)qvector_reserve(&puStack_68,puVar8,lVar3 + 1U,0x30);
              lVar3 = lStack_60;
              puStack_68 = puVar8;
            }
            puVar8 = puVar8 + lVar3 * 6;
            *puVar8 = 0;
            puVar8[1] = 0;
            puVar8[2] = 0;
            puVar8[3] = 0;
            puVar8[4] = 0;
            puVar8[5] = 0;
            lStack_60 = lStack_60 + 1;
            if (puVar8 != puVar14) {
              lVar3 = puVar14[1] + -1;
              if (puVar14[1] == 0) {
                lVar3 = 0;
              }
              if (lVar3 == 0) {
                puVar8[1] = 0;
              }
              else {
                FUN_10002b4d0(puVar8,*puVar14);
              }
            }
            uVar7 = 0;
            lVar3 = puVar14[4];
            lVar15 = 0;
            if (lVar3 != 0) {
              uVar7 = qalloc_or_throw(lVar3);
              func_0x0001015f0de4(uVar7,puVar14[3],lVar3);
              lVar15 = lVar3;
            }
            if (puVar8[3] != 0) {
              puVar8[4] = 0;
              func_0x0001003afc60();
            }
            puVar8[3] = uVar7;
            puVar8[4] = lVar15;
            puVar8[5] = lVar15;
          }
          else {
code_r0x0001000d2711:
            uVar7 = 0;
            lVar3 = puVar14[4];
            lVar16 = 0;
            if (lVar3 != 0) {
              uVar7 = qalloc_or_throw(lVar3);
              func_0x0001015f0de4(uVar7,puVar14[3],lVar3);
              lVar16 = lVar3;
            }
            if (puVar8[lVar15 * 6 + 3] != 0) {
              puVar8[lVar15 * 6 + 4] = 0;
              func_0x0001003afc60();
            }
            puVar8[lVar15 * 6 + 3] = uVar7;
            puVar8[lVar15 * 6 + 4] = lVar16;
            puVar8[lVar15 * 6 + 5] = lVar16;
          }
          puVar8 = puStack_68;
          lVar3 = lStack_60;
        }
      }
    }
    bVar17 = lStack_60 != 0;
    if (param_2 != (undefined8 *)0x0) {
      puVar8 = (undefined8 *)*param_2;
      lVar3 = param_2[1];
      uVar1 = param_2[2];
      *param_2 = puStack_68;
      param_2[1] = lStack_60;
      param_2[2] = uStack_58;
      puStack_68 = puVar8;
      lStack_60 = lVar3;
      uStack_58 = uVar1;
    }
    if (puStack_68 != (undefined8 *)0x0) {
      FUN_1000d95a0(&puStack_68,0);
      func_0x0001003afc60(puStack_68);
    }
    return (ulonglong)bVar17;
  }
code_r0x0001000d2945:
  return (ulonglong)puVar4 & 0xffffffffffffff00;
}

