// requested: metadata_visitor_t__visit
// resolved: metadata_visitor_t__visit @ 100399a00


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void metadata_visitor_t__visit(longlong *param_1)

{
  int iVar1;
  uint uVar2;
  undefined8 uVar3;
  ulonglong uVar4;
  ulonglong uVar5;
  longlong lVar6;
  longlong lVar7;
  ulonglong uVar8;
  int iVar9;
  longlong lVar10;
  undefined1 auStack_978 [32];
  ulonglong uStack_958;
  undefined1 uStack_950;
  undefined1 uStack_948;
  ulonglong uStack_940;
  longlong lStack_938;
  ulonglong uStack_930;
  longlong lStack_928;
  longlong lStack_920;
  undefined8 uStack_918;
  undefined8 uStack_910;
  longlong lStack_908;
  longlong lStack_900;
  undefined8 uStack_8f8;
  ulonglong uStack_8f0;
  undefined1 *puStack_8e8;
  ulonglong uStack_8e0;
  undefined1 auStack_8d8 [2216];
  ulonglong uStack_30;
  
  uStack_30 = _DAT_101fb7140 ^ (ulonglong)auStack_978;
  lStack_908 = 0;
  lStack_900 = 0;
  uStack_8f8 = 0;
  iVar9 = 0;
  while( true ) {
    iVar1 = unpack_dd(param_1 + 2,param_1[3]);
    *(int *)(param_1 + 6) = iVar1;
    if (iVar1 == 0) break;
    uVar5 = param_1[3];
    uVar2 = unpack_dd(param_1 + 2,uVar5);
    uVar4 = param_1[2];
    uVar8 = uVar2 + uVar4;
    if ((uVar8 < uVar4) || (uVar5 < uVar8)) {
      param_1[4] = 0;
      break;
    }
    param_1[2] = uVar8;
    param_1[4] = uVar4;
    if (uVar4 == 0) break;
    lVar6 = uVar8 - uVar4;
    param_1[5] = lVar6;
    switch((int)param_1[6]) {
    default:
      (**(code **)(*param_1 + 0x48))(param_1);
      break;
    case 1:
      uStack_940 = uStack_940 & 0xffffffffffffff00;
      lStack_938 = 0;
      uStack_930 = 0;
      lStack_928 = 0;
      lStack_920 = 0;
      uStack_918 = 0;
      uStack_910 = 0;
      extract_type_from_metadata(&uStack_940,uVar4);
      (**(code **)(*param_1 + 8))(param_1,&uStack_940);
      if (lStack_920 != 0) {
        uStack_918 = 0;
        func_0x0001003afc60();
        lStack_920 = 0;
        uStack_910 = 0;
      }
      if (lStack_938 != 0) {
        uStack_930 = 0;
        func_0x0001003afc60();
      }
      break;
    case 2:
      uStack_8f0 = uVar4;
      uVar3 = unpack_dq(&uStack_8f0,uVar8);
      (**(code **)(*param_1 + 0x10))(param_1,uVar3);
      break;
    case 3:
    case 4:
      uStack_940 = 0;
      lStack_938 = 0;
      uStack_930 = 0;
      if (lVar6 != 0) {
        lVar7 = lVar6 + 1;
        if (lVar7 != 0) {
          uStack_940 = qvector_reserve(&uStack_940,0,lVar7,1);
        }
        lStack_938 = lVar7;
        func_0x0001015f0dc6(uStack_940,uVar4,lVar6);
        *(undefined1 *)(uStack_940 + lVar6) = 0;
      }
      (**(code **)(*param_1 + 0x18))(param_1,&uStack_940,(int)param_1[6] == 4);
      if (uStack_940 != 0) {
        lStack_938 = 0;
        func_0x0001003afc60();
      }
      break;
    case 5:
    case 6:
      uStack_940 = 0;
      lStack_938 = 0;
      uStack_930 = 0;
      extract_insn_cmts_from_metadata(&uStack_940,uVar4);
      (**(code **)(*param_1 + 0x20))(param_1,&uStack_940,(int)param_1[6] == 6);
      if (uStack_940 != 0) {
        uVar5 = uStack_940;
        if (lStack_938 != 0) {
          lVar7 = 0;
          lVar6 = lStack_938;
          do {
            if (*(longlong *)(lVar7 + 8 + uVar5) != 0) {
              *(undefined8 *)(lVar7 + 0x10 + uVar5) = 0;
              func_0x0001003afc60();
              *(undefined8 *)(lVar7 + 8 + uVar5) = 0;
              *(undefined8 *)(lVar7 + 0x18 + uVar5) = 0;
              uVar5 = uStack_940;
            }
            lVar7 = lVar7 + 0x20;
            lVar6 = lVar6 + -1;
          } while (lVar6 != 0);
        }
        lStack_938 = 0;
        func_0x0001003afc60(uVar5);
      }
      break;
    case 7:
      uStack_940 = 0;
      lStack_938 = 0;
      uStack_930 = 0;
      extract_extra_cmts_from_metadata(&uStack_940,uVar4);
      (**(code **)(*param_1 + 0x28))(param_1,&uStack_940);
      if (uStack_940 != 0) {
        if (lStack_938 != 0) {
          lVar7 = 0;
          lVar6 = lStack_938;
          do {
            lVar10 = uStack_940 + lVar7;
            if (*(longlong *)(lVar10 + 0x20) != 0) {
              *(undefined8 *)(lVar10 + 0x28) = 0;
              func_0x0001003afc60();
              *(undefined8 *)(lVar10 + 0x20) = 0;
              *(undefined8 *)(lVar10 + 0x30) = 0;
            }
            if (*(longlong *)(lVar10 + 8) != 0) {
              *(undefined8 *)(lVar10 + 0x10) = 0;
              func_0x0001003afc60();
              *(undefined8 *)(lVar10 + 8) = 0;
              *(undefined8 *)(lVar10 + 0x18) = 0;
            }
            lVar7 = lVar7 + 0x38;
            lVar6 = lVar6 + -1;
          } while (lVar6 != 0);
        }
        lStack_938 = 0;
        func_0x0001003afc60(uStack_940);
      }
      break;
    case 8:
      uStack_940 = 0;
      lStack_938 = 0;
      uStack_930 = 0;
      extract_user_stkpnts_from_metadata(&uStack_940,uVar4);
      (**(code **)(*param_1 + 0x30))(param_1,&uStack_940);
      if (uStack_940 != 0) {
        lStack_938 = 0;
        func_0x0001003afc60();
      }
      break;
    case 9:
      uStack_940 = 0;
      lStack_938 = -1;
      uStack_930 = uStack_930 & 0xffffffffffff0000;
      lStack_928 = 0;
      lStack_920 = 0;
      uStack_918 = 0;
      extract_frame_desc_from_metadata(&uStack_940,uVar4);
      (**(code **)(*param_1 + 0x38))(param_1,&uStack_940);
      if (lStack_928 != 0) {
        if (lStack_920 != 0) {
          lVar7 = 0;
          lVar6 = lStack_920;
          do {
            lVar10 = lStack_928;
            if (*(longlong *)(lVar7 + 0x60 + lStack_928) != 0) {
              *(undefined8 *)(lVar7 + 0x68 + lStack_928) = 0;
              func_0x0001003afc60();
              *(undefined8 *)(lVar7 + 0x60 + lVar10) = 0;
              *(undefined8 *)(lVar7 + 0x70 + lVar10) = 0;
            }
            if (*(longlong *)(lVar7 + 0x48 + lVar10) != 0) {
              *(undefined8 *)(lVar7 + 0x50 + lVar10) = 0;
              func_0x0001003afc60();
              *(undefined8 *)(lVar7 + 0x48 + lVar10) = 0;
              *(undefined8 *)(lVar7 + 0x58 + lVar10) = 0;
            }
            if (*(longlong *)(lVar7 + 0x30 + lVar10) != 0) {
              *(undefined8 *)(lVar7 + 0x38 + lVar10) = 0;
              func_0x0001003afc60();
              *(undefined8 *)(lVar7 + 0x30 + lVar10) = 0;
              *(undefined8 *)(lVar7 + 0x40 + lVar10) = 0;
            }
            if (*(longlong *)(lVar7 + 0x18 + lVar10) != 0) {
              *(undefined8 *)(lVar7 + 0x20 + lVar10) = 0;
              func_0x0001003afc60();
              *(undefined8 *)(lVar7 + 0x18 + lVar10) = 0;
              *(undefined8 *)(lVar7 + 0x28 + lVar10) = 0;
            }
            if (*(longlong *)(lVar7 + lVar10) != 0) {
              *(undefined8 *)(lVar7 + 8 + lVar10) = 0;
              func_0x0001003afc60();
              *(undefined8 *)(lVar7 + lVar10) = 0;
              *(undefined8 *)(lVar7 + 0x10 + lVar10) = 0;
            }
            lVar7 = lVar7 + 0x1a0;
            lVar6 = lVar6 + -1;
          } while (lVar6 != 0);
        }
        lStack_920 = 0;
        func_0x0001003afc60(lStack_928);
      }
      break;
    case 10:
      iVar9 = iVar9 + 1;
      extract_insn_opreprs_from_metadata(&lStack_908,uVar4);
      break;
    case 0xb:
      iVar9 = iVar9 + 1;
      extract_insn_opreprs_from_metadata_ex(&lStack_908,uVar4);
    }
  }
  lVar6 = lStack_908;
  if (0 < iVar9) {
    if (iVar9 == 2) {
      lVar10 = lStack_900 * 0x890 + lStack_908;
      lVar7 = (lVar10 - lStack_908) +
              SUB168(SEXT816(-0x10d148e03bcbadc7) * SEXT816(lVar10 - lStack_908),8);
      lVar7 = (lVar7 >> 0xb) - (lVar7 >> 0x3f);
      if (lVar7 < 0x21) {
        FUN_1003964c0(lStack_908,lVar10,uStack_948);
      }
      else {
        uVar4 = lVar7 - lVar7 / 2;
        uVar5 = 0x7fffffffffffffff;
        if ((longlong)uVar4 < 0x7fffffffffffffff) {
          uVar5 = uVar4;
        }
        if (1 < uVar4) {
          if ((uVar5 < 0x1de5d6e3f8868b) && (0 < (longlong)uVar5)) {
            do {
              puStack_8e8 = (undefined1 *)FUN_1015f0a0c(uVar5 * 0x890,&UNK_101d44ba0);
              if (puStack_8e8 != (undefined1 *)0x0) {
                if (1 < uVar5) goto code_r0x00010039813c;
                goto code_r0x000100398127;
              }
              uVar5 = uVar5 >> 1;
            } while (uVar5 != 0);
          }
          puStack_8e8 = (undefined1 *)0x0;
code_r0x000100398127:
          func_0x0001015f0a04(puStack_8e8);
          uVar4 = 1;
        }
        uVar5 = uVar4;
        puStack_8e8 = auStack_8d8;
code_r0x00010039813c:
        uStack_950 = uStack_948;
        uStack_958 = uVar5;
        uStack_8e0 = uVar5;
        FUN_100396850(lVar6,lVar10,lVar7);
        if (1 < uStack_8e0) {
          func_0x0001015f0a04(puStack_8e8);
        }
      }
    }
    (**(code **)(*param_1 + 0x40))(param_1,&lStack_908);
  }
  if (lStack_908 != 0) {
    lStack_900 = 0;
    func_0x0001003afc60();
  }
  FUN_1015efaf0(uStack_30 ^ (ulonglong)auStack_978);
  return;
}

