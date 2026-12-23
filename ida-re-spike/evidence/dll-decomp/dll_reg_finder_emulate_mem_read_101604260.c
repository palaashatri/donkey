// requested: reg_finder_emulate_mem_read
// resolved: reg_finder_emulate_mem_read @ 101604260


undefined8
reg_finder_emulate_mem_read
          (longlong *param_1,longlong param_2,longlong *param_3,int param_4,undefined1 param_5,
          longlong *param_6)

{
  longlong *plVar1;
  longlong *plVar2;
  longlong *plVar3;
  code *pcVar4;
  longlong *plVar5;
  char cVar6;
  undefined1 uVar7;
  ulonglong uVar8;
  longlong lVar9;
  longlong *plVar10;
  longlong *plVar11;
  undefined8 uVar12;
  uint uVar13;
  ulonglong uVar14;
  ulonglong uVar15;
  longlong *plVar16;
  undefined8 uStackX_18;
  int iStackX_20;
  longlong *plStack_78;
  undefined8 uStack_70;
  undefined2 uStack_68;
  undefined2 uStack_66;
  longlong lStack_58;
  undefined8 uStack_50;
  ulonglong uStack_48;
  
  cVar6 = (char)param_3[3];
                    /* 0x1604260  1521  reg_finder_emulate_mem_read */
  iStackX_20 = param_4;
  if ((cVar6 == '\n') || (cVar6 == '\v')) {
    if (cVar6 != '\r') {
      plVar16 = (longlong *)*param_3;
      plVar1 = plVar16 + param_3[1] * 3;
      lStack_58 = 0;
      uStack_50 = 0;
      uStack_48 = 0;
      lVar9 = (param_3[1] * 0x18) / 0x18;
      if (lVar9 != 0) {
        lStack_58 = qvector_reserve(&lStack_58,0,lVar9,8);
      }
      while( true ) {
        if (plVar16 == plVar1) {
          *(undefined1 *)(param_2 + 0x18) = 10;
          FUN_1015fb0f0(param_2,&lStack_58,param_6);
          if (lStack_58 == 0) {
            return 1;
          }
          uStack_50 = 0;
          qfree();
          return 1;
        }
        uVar14 = *param_6 * 0x10 + *plVar16;
        uVar15 = *(ulonglong *)(*(longlong *)(param_1[1] + 0x20) + 0x10);
        uVar8 = uVar14;
        if (uVar14 == uVar15) {
          uVar8 = 0xffffffffffffffff;
        }
        uVar15 = uVar15 & uVar14;
        if (uVar8 == 0xffffffffffffffff) {
          uVar15 = uVar14;
        }
        cVar6 = FUN_1015fbe10(uVar15);
        if ((cVar6 == '\0') &&
           (cVar6 = (**(code **)(*param_1 + 0x20))(param_1,uVar15), cVar6 == '\0')) break;
        lVar9 = 0x100000000;
        if (*(int *)(*(longlong *)(param_1[1] + 0x20) + 0x18) == 8) {
          lVar9 = -1;
        }
        if ((ulonglong)(lVar9 - param_4) < uVar15) break;
        cVar6 = get_data_value(&uStackX_18,uVar15);
        if (cVar6 == '\0') {
          if (lStack_58 != 0) {
            uStack_50 = 0;
            qfree();
            lStack_58 = 0;
            uStack_48 = 0;
          }
          goto code_r0x0001015ff2d5;
        }
        if ((*(byte *)((longlong)param_1 + 0x14) & 2) == 0) {
          cVar6 = FUN_101600bf0(uVar15);
          if (cVar6 != '\0') {
            if (lStack_58 != 0) {
              uStack_50 = 0;
              qfree();
              lStack_58 = 0;
              uStack_48 = 0;
            }
            goto code_r0x0001015ff2d5;
          }
        }
        else {
          plVar2 = (longlong *)param_1[0x1d];
          plVar3 = (longlong *)*plVar2;
          plStack_78 = (longlong *)plVar3[1];
          uVar13 = 0;
          plVar11 = plVar3;
          if (*(char *)((longlong)plStack_78 + 0x19) == '\0') {
            plVar5 = plStack_78;
            do {
              plStack_78 = plVar5;
              if ((ulonglong)plStack_78[4] < uVar15) {
                plVar10 = plStack_78 + 2;
              }
              else {
                plVar10 = plStack_78;
                plVar11 = plStack_78;
              }
              uVar13 = (uint)(uVar15 <= (ulonglong)plStack_78[4]);
              plVar5 = (longlong *)*plVar10;
            } while (*(char *)(*plVar10 + 0x19) == '\0');
          }
          uStack_70 = CONCAT44(uStack_50._4_4_,uVar13);
          if ((*(char *)((longlong)plVar11 + 0x19) != '\0') || (uVar15 < (ulonglong)plVar11[4])) {
            if (plVar2[1] == 0x555555555555555) {
              FUN_10002b360();
              pcVar4 = (code *)swi(3);
              uVar12 = (*pcVar4)();
              return uVar12;
            }
            plVar11 = (longlong *)FUN_1015ef998(0x30);
            plVar11[4] = uVar15;
            *(undefined1 *)(plVar11 + 5) = 0;
            *plVar11 = (longlong)plVar3;
            plVar11[1] = (longlong)plVar3;
            plVar11[2] = (longlong)plVar3;
            *(undefined2 *)(plVar11 + 3) = 0;
            plVar11 = (longlong *)func_0x00010002b020(plVar2,&plStack_78,plVar11);
            uVar7 = FUN_101600bf0(uVar15);
            *(undefined1 *)(plVar11 + 5) = uVar7;
          }
          if ((char)plVar11[5] != '\0') {
            if (lStack_58 != 0) {
              uStack_50 = 0;
              qfree();
              lStack_58 = 0;
              uStack_48 = 0;
            }
            goto code_r0x0001015ff2d5;
          }
          param_4 = iStackX_20;
        }
        uVar12 = extend_sign(uStackX_18,param_4,param_5);
        uStackX_18 = uVar12;
        if (uStack_48 < uStack_50 + 1U) {
          lStack_58 = qvector_reserve(&lStack_58,lStack_58,uStack_50 + 1U,8);
        }
        *(undefined8 *)(lStack_58 + uStack_50 * 8) = uVar12;
        uStack_50 = uStack_50 + 1;
        plVar16 = plVar16 + 3;
      }
      if (lStack_58 != 0) {
        uStack_50 = 0;
        qfree();
        lStack_58 = 0;
        uStack_48 = 0;
      }
    }
  }
  else if (1 < (byte)(cVar6 - 0xcU)) {
    return 0;
  }
code_r0x0001015ff2d5:
  *(undefined1 *)(param_2 + 0x18) = 4;
  *(undefined8 *)(param_2 + 8) = 0;
  plStack_78 = (longlong *)0xffffffffffffffff;
  uStack_70 = param_6[2];
  uStack_68 = (undefined2)param_6[3];
  if ((*(char *)((longlong)param_6 + 0x51) == '\x05') &&
     (*(char *)((longlong)param_6 + 0x79) == '\0')) {
    uStack_66 = 1;
  }
  else {
    uStack_66 = 0;
  }
  FUN_101602310(param_2,&plStack_78);
  return 1;
}

