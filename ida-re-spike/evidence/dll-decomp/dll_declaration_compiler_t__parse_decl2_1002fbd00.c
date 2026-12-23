// requested: declaration_compiler_t__parse_decl2
// resolved: declaration_compiler_t__parse_decl2 @ 1002fbd00


ulonglong declaration_compiler_t__parse_decl2
                    (longlong param_1,undefined8 *param_2,longlong *param_3,longlong *param_4,
                    undefined8 param_5,undefined8 param_6,uint param_7)

{
  undefined8 uVar1;
  longlong lVar2;
  longlong lVar3;
  ulonglong uVar4;
  longlong lVar5;
  ulonglong uVar6;
  longlong *plVar7;
  longlong *plVar8;
  longlong lVar9;
  uint uVar10;
  longlong lStack_68;
  longlong lStack_60;
  longlong lStack_58;
  longlong lStack_50;
  longlong lStack_48;
  longlong lStack_40;
  undefined8 auStack_38 [2];
  
                    /* 0x2fbd00  266  declaration_compiler_t__parse_decl2 */
  FUN_1002cc390(*(undefined8 *)(param_1 + 0x20),0,param_5,param_6,param_7);
  lVar2 = *(longlong *)(param_1 + 8);
  lVar5 = *(longlong *)(param_1 + 0x10) * 0x40 + lVar2;
  for (; lVar2 != lVar5; lVar2 = lVar2 + 0x40) {
    if (*(char *)(lVar2 + 0x38) == '\0') goto code_r0x0001002fc113;
  }
  lStack_68 = 0;
  lStack_60 = 0;
  uVar10 = param_7 | 0xc;
  if ((param_7 & 0xc) != 0) {
    uVar10 = param_7;
  }
  auStack_38[0] = 0;
  lStack_58 = 0;
  lStack_50 = 0;
  lStack_48 = 0;
  lStack_40 = 0;
  if ((uVar10 & 4) != 0) {
    lVar2 = *(longlong *)(param_1 + 0x20);
    lVar5 = *(longlong *)(lVar2 + 0x1b0);
    if (lVar5 != 0) {
      lVar9 = lVar5 << 6;
      do {
        if ((*(int *)(lVar9 + -8 + *(longlong *)(lVar2 + 0x1a8)) == 0) &&
           (lVar3 = get_tinfo_property(*(undefined8 *)(lVar9 + -0x10 + *(longlong *)(lVar2 + 0x1a8))
                                       ,5), lVar3 == 0)) {
          plVar8 = (longlong *)(lVar5 * 0x40 + *(longlong *)(lVar2 + 0x1a8) + -0x40);
          if (&lStack_68 != plVar8) {
            lVar2 = plVar8[1] + -1;
            if (plVar8[1] == 0) {
              lVar2 = 0;
            }
            if (lVar2 != 0) {
              FUN_10002b4d0(&lStack_68,*plVar8);
            }
          }
          if (&lStack_50 != plVar8 + 3) {
            lVar2 = plVar8[4] + -1;
            if (plVar8[4] == 0) {
              lVar2 = 0;
            }
            if (lVar2 == 0) {
              lStack_48 = 0;
            }
            else {
              FUN_10002b4d0(&lStack_50,plVar8[3]);
            }
          }
          copy_tinfo_t(auStack_38,plVar8 + 6);
          break;
        }
        lVar9 = lVar9 + -0x40;
        lVar5 = lVar5 + -1;
      } while (lVar5 != 0);
    }
    if ((((char)auStack_38[0] == '\0') &&
        (*(longlong *)(*(longlong *)(param_1 + 0x20) + 0x1b0) == 1)) &&
       (plVar8 = *(longlong **)(*(longlong *)(param_1 + 0x20) + 0x1a8), (int)plVar8[7] == 2)) {
      if (&lStack_68 != plVar8) {
        lVar2 = plVar8[1] + -1;
        if (plVar8[1] == 0) {
          lVar2 = 0;
        }
        if (lVar2 == 0) {
          lStack_60 = 0;
        }
        else {
          FUN_10002b4d0(&lStack_68,*plVar8);
        }
      }
      if (&lStack_50 != plVar8 + 3) {
        lVar2 = plVar8[4] + -1;
        if (plVar8[4] == 0) {
          lVar2 = 0;
        }
        if (lVar2 == 0) {
          lStack_48 = 0;
        }
        else {
          FUN_10002b4d0(&lStack_50,plVar8[3]);
        }
      }
      copy_tinfo_t(auStack_38,plVar8 + 6);
    }
  }
  if ((char)auStack_38[0] == '\0') {
    plVar8 = *(longlong **)(*(longlong *)(param_1 + 0x20) + 0x1a8);
    plVar7 = plVar8 + *(longlong *)(*(longlong *)(param_1 + 0x20) + 0x1b0) * 8;
    for (; plVar8 != plVar7; plVar8 = plVar8 + 8) {
      if ((int)plVar8[7] == 1) {
        if (&lStack_68 != plVar8) {
          lVar2 = plVar8[1] + -1;
          if (plVar8[1] == 0) {
            lVar2 = 0;
          }
          if (lVar2 == 0) {
            lStack_60 = 0;
          }
          else {
            FUN_10002b4d0(&lStack_68,*plVar8);
          }
        }
        if (&lStack_50 != plVar8 + 3) {
          lVar2 = plVar8[4] + -1;
          if (plVar8[4] == 0) {
            lVar2 = 0;
          }
          if (lVar2 == 0) {
            lStack_48 = 0;
          }
          else {
            FUN_10002b4d0(&lStack_50,plVar8[3]);
          }
        }
        copy_tinfo_t(auStack_38,plVar8 + 6);
        break;
      }
    }
    if ((char)auStack_38[0] == '\0') {
      if ((uVar10 >> 0xd & 1) == 0) {
        if ((uVar10 & 1) != 0) goto code_r0x0001002fc063;
        FUN_10004c210(&UNK_1019b3298);
        lVar2 = FUN_1002fa3c0(param_1 + 8);
        FUN_10002b4d0(lVar2 + 0x20,&UNK_1019b3298,0x26);
        uVar4 = 1;
      }
      else {
        uVar4 = 0;
      }
      clear_tinfo_t(auStack_38);
      if (lStack_50 != 0) {
        lStack_48 = 0;
        func_0x0001003afc60();
        lStack_50 = 0;
        lStack_40 = 0;
      }
      if (lStack_68 != 0) {
        lStack_60 = 0;
        func_0x0001003afc60();
      }
      return uVar4;
    }
  }
code_r0x0001002fc063:
  if (param_2 != (undefined8 *)0x0) {
    uVar1 = *param_2;
    *param_2 = auStack_38[0];
    auStack_38[0] = uVar1;
  }
  if (param_3 != (longlong *)0x0) {
    lVar2 = *param_3;
    lVar5 = param_3[1];
    lVar9 = param_3[2];
    *param_3 = lStack_68;
    param_3[1] = lStack_60;
    param_3[2] = lStack_58;
    lStack_68 = lVar2;
    lStack_60 = lVar5;
    lStack_58 = lVar9;
  }
  if (param_4 != (longlong *)0x0) {
    lVar2 = *param_4;
    lVar5 = param_4[1];
    lVar9 = param_4[2];
    *param_4 = lStack_50;
    param_4[1] = lStack_48;
    param_4[2] = lStack_40;
    lStack_50 = lVar2;
    lStack_48 = lVar5;
    lStack_40 = lVar9;
  }
  clear_tinfo_t(auStack_38);
  if (lStack_50 != 0) {
    lStack_48 = 0;
    func_0x0001003afc60();
    lStack_50 = 0;
    lStack_40 = 0;
  }
  if (lStack_68 != 0) {
    lStack_60 = 0;
    func_0x0001003afc60();
  }
code_r0x0001002fc113:
  uVar4 = *(ulonglong *)(param_1 + 8);
  uVar6 = *(longlong *)(param_1 + 0x10) * 0x40 + uVar4;
  while( true ) {
    if (uVar4 == uVar6) {
      return CONCAT71((int7)(uVar4 >> 8),1);
    }
    if (*(char *)(uVar4 + 0x38) == '\0') break;
    uVar4 = uVar4 + 0x40;
  }
  return uVar4 & 0xffffffffffffff00;
}

