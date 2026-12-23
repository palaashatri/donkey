// requested: trim_jtable
// resolved: trim_jtable @ 100148770


void trim_jtable(uint *param_1,undefined8 param_2,char param_3)

{
  longlong lVar1;
  char cVar2;
  uint uVar3;
  longlong lVar4;
  undefined8 uVar5;
  ulonglong uVar6;
  ulonglong uVar7;
  ulonglong uVar8;
  ulonglong uVar9;
  ulonglong uVar10;
  ulonglong uVar11;
  uint uVar12;
  
                    /* 0x148770  1805  trim_jtable */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  uVar3 = *param_1 & 0x404;
  if (uVar3 == 0) {
    uVar12 = 2;
  }
  else if (uVar3 == 4) {
    uVar12 = 4;
  }
  else {
    uVar12 = 8;
    if (uVar3 == 0x400) {
      uVar12 = 1;
    }
  }
  uVar9 = *(ulonglong *)(param_1 + 2);
  uVar10 = *(ulonglong *)(param_1 + 6);
  uVar11 = (ushort)param_1[1] * uVar12 + uVar9;
  if (((uVar10 != 0xffffffffffffffff) && (uVar9 < uVar10)) && (uVar10 < uVar11)) {
    uVar11 = uVar10;
  }
  lVar4 = FUN_10013ab00(lVar1 + 0x538);
  if (lVar4 != 0) {
    if ((*param_1 & 0x200) == 0) {
      uVar5 = get_segm_base(lVar4);
    }
    else {
      uVar5 = *(undefined8 *)(param_1 + 0xe);
    }
    uVar10 = uVar9;
    uVar6 = uVar11;
    if (uVar9 < uVar11) {
      do {
        uVar3 = get_flags_ex(uVar10,4);
        uVar6 = uVar10;
        if ((uVar3 & 0x600) == 0x200) {
          uVar6 = prev_not_tail(uVar10);
        }
        cVar2 = is_problem_present(0xd,uVar6);
        uVar6 = uVar10;
        if (cVar2 == '\0') {
          uVar7 = FUN_10006d8f0(lVar1,uVar10,1);
          if (((uVar7 & 0x100) != 0) && (uVar3 = (uint)uVar7 & 0x600, uVar3 != 0x600)) {
            if (uVar3 == 0x200) {
              uVar3 = FUN_10006d8f0(lVar1,uVar10,4);
              uVar8 = uVar10;
              if ((uVar3 & 0x600) == 0x200) {
                uVar8 = FUN_100075170(lVar1);
              }
              if (uVar8 != uVar9) goto code_r0x0001001479e1;
            }
            if ((param_3 != '\0') || ((uVar7 >> 0xc & 1) == 0)) goto code_r0x0001001479f9;
          }
code_r0x0001001479e1:
          if ((uVar10 != uVar9) || ((uVar7 & 0x100) == 0)) break;
        }
code_r0x0001001479f9:
        uVar7 = FUN_100141880(lVar1,param_1,uVar10,uVar5,lVar4);
        uVar3 = get_flags_ex(uVar7,4);
        if ((uVar3 & 0x600) == 0x200) {
          prev_not_tail(uVar7);
        }
        cVar2 = is_problem_present(0xd);
        if ((cVar2 == '\0') &&
           (((uVar8 = FUN_10006d8f0(lVar1,uVar7,1), (uVar8 >> 8 & 1) == 0 ||
             (uVar3 = (uint)uVar8 & 0x600, uVar3 == 0x400)) || (uVar3 == 0x200)))) break;
        if (uVar7 < uVar11) {
          if (uVar7 < uVar10) {
            if (uVar7 < uVar9) goto code_r0x000100147a98;
            break;
          }
          uVar10 = uVar9;
          uVar11 = uVar7;
        }
        else {
code_r0x000100147a98:
          uVar10 = uVar10 + uVar12;
        }
        uVar6 = uVar11;
        if (uVar11 <= uVar10) break;
      } while( true );
    }
    uVar9 = (uVar6 - uVar9) / (ulonglong)uVar12;
    if ((uint)uVar9 != (uint)(ushort)param_1[1]) {
      *(short *)(param_1 + 1) = (short)uVar9;
    }
  }
  return;
}

