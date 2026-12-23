// requested: set_switch_info
// resolved: set_switch_info @ 1001e7f20


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void set_switch_info(undefined8 param_1,uint *param_2)

{
  longlong lVar1;
  code *pcVar2;
  longlong lVar3;
  undefined8 uVar4;
  uint uVar5;
  ulonglong uVar6;
  ulonglong uVar7;
  ulonglong uVar8;
  longlong lVar9;
  undefined1 auStack_108 [32];
  undefined4 uStack_e8;
  longlong lStack_d8;
  ulonglong uStack_d0;
  ulonglong uStack_c8;
  undefined1 auStack_c0 [8];
  undefined1 auStack_b8 [3];
  undefined1 auStack_b5 [5];
  longlong lStack_b0;
  undefined8 uStack_a8;
  undefined1 auStack_a0 [5];
  undefined1 auStack_9b [3];
  undefined1 auStack_98 [10];
  undefined1 auStack_8e [6];
  undefined1 auStack_88 [10];
  undefined1 auStack_7e [6];
  undefined1 auStack_78 [10];
  undefined1 auStack_6e [6];
  undefined1 auStack_68 [10];
  undefined1 auStack_5e [6];
  undefined1 auStack_58 [10];
  undefined1 auStack_4e [6];
  ulonglong uStack_48;
  
                    /* 0x1e7f20  1690  set_switch_info */
  lVar9 = lRam0000000101fddb40;
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)auStack_108;
  lStack_b0 = lRam0000000101fddb40;
  uStack_a8 = param_1;
  FUN_1001e3170(lRam0000000101fddb40,param_1);
  lStack_d8 = 0;
  uStack_d0 = 0;
  uStack_c8 = 0;
  lVar3 = pack_dd(auStack_a0,auStack_9b,*param_2);
  uVar8 = uStack_d0;
  lVar3 = lVar3 - (longlong)auStack_a0;
  if (lVar3 != 0) {
    uVar6 = lVar3 + uStack_d0;
    if (uVar6 < uStack_d0) {
      uVar6 = 0x7fffffffffffffff;
    }
    if (uStack_d0 < uVar6) {
      if (uStack_c8 < uVar6) {
        lStack_d8 = qvector_reserve(&lStack_d8,lStack_d8,uVar6,1);
      }
      func_0x0001015f0dcc(lStack_d8 + uStack_d0,0,uVar6 - uStack_d0);
      uStack_d0 = uVar6;
    }
    else if ((uVar6 != uStack_d0) && (uVar6 < uStack_d0)) {
      uStack_d0 = uVar6;
    }
    func_0x0001015f0de4(lStack_d8 + uVar8,auStack_a0,lVar3);
  }
  lVar3 = pack_dw(auStack_b8,auStack_b5,(short)param_2[1]);
  uVar8 = uStack_d0;
  lVar3 = lVar3 - (longlong)auStack_b8;
  if (lVar3 != 0) {
    uVar6 = lVar3 + uStack_d0;
    if (uVar6 < uStack_d0) {
      uVar6 = 0x7fffffffffffffff;
    }
    if (uStack_d0 < uVar6) {
      if (uStack_c8 < uVar6) {
        lStack_d8 = qvector_reserve(&lStack_d8,lStack_d8,uVar6,1);
      }
      func_0x0001015f0dcc(lStack_d8 + uStack_d0,0,uVar6 - uStack_d0);
      uStack_d0 = uVar6;
    }
    else if ((uVar6 != uStack_d0) && (uVar6 < uStack_d0)) {
      uStack_d0 = uVar6;
    }
    func_0x0001015f0de4(lStack_d8 + uVar8,auStack_b8,lVar3);
  }
  lVar3 = pack_dq(auStack_98,auStack_8e,*(undefined8 *)(param_2 + 2));
  uVar8 = uStack_d0;
  lVar3 = lVar3 - (longlong)auStack_98;
  if (lVar3 != 0) {
    uVar6 = uStack_d0 + lVar3;
    if (uVar6 < uStack_d0) {
      uVar6 = 0x7fffffffffffffff;
    }
    if (uStack_d0 < uVar6) {
      if (uStack_c8 < uVar6) {
        lStack_d8 = qvector_reserve(&lStack_d8,lStack_d8,uVar6,1);
      }
      func_0x0001015f0dcc(lStack_d8 + uStack_d0,0,uVar6 - uStack_d0);
      uStack_d0 = uVar6;
    }
    else if ((uVar6 != uStack_d0) && (uVar6 < uStack_d0)) {
      uStack_d0 = uVar6;
    }
    func_0x0001015f0de4(lStack_d8 + uVar8,auStack_98,lVar3);
  }
  lVar3 = pack_dq(auStack_88,auStack_7e,*(undefined8 *)(param_2 + 4));
  uVar8 = uStack_d0;
  lVar3 = lVar3 - (longlong)auStack_88;
  if (lVar3 != 0) {
    uVar6 = uStack_d0 + lVar3;
    if (uVar6 < uStack_d0) {
      uVar6 = 0x7fffffffffffffff;
    }
    if (uStack_d0 < uVar6) {
      if (uStack_c8 < uVar6) {
        lStack_d8 = qvector_reserve(&lStack_d8,lStack_d8,uVar6,1);
      }
      func_0x0001015f0dcc(lStack_d8 + uStack_d0,0,uVar6 - uStack_d0);
      uStack_d0 = uVar6;
    }
    else if ((uVar6 != uStack_d0) && (uVar6 < uStack_d0)) {
      uStack_d0 = uVar6;
    }
    func_0x0001015f0de4(lStack_d8 + uVar8,auStack_88,lVar3);
  }
  lVar3 = pack_dq(auStack_78,auStack_6e,*(undefined8 *)(param_2 + 6));
  uVar8 = uStack_d0;
  lVar3 = lVar3 - (longlong)auStack_78;
  if (lVar3 != 0) {
    uVar6 = uStack_d0 + lVar3;
    if (uVar6 < uStack_d0) {
      uVar6 = 0x7fffffffffffffff;
    }
    if (uStack_d0 < uVar6) {
      if (uStack_c8 < uVar6) {
        lStack_d8 = qvector_reserve(&lStack_d8,lStack_d8,uVar6,1);
      }
      func_0x0001015f0dcc(lStack_d8 + uStack_d0,0,uVar6 - uStack_d0);
      uStack_d0 = uVar6;
    }
    else if ((uVar6 != uStack_d0) && (uVar6 < uStack_d0)) {
      uStack_d0 = uVar6;
    }
    func_0x0001015f0de4(lStack_d8 + uVar8,auStack_78,lVar3);
  }
  lVar3 = pack_dq(auStack_68,auStack_5e,*(undefined8 *)(param_2 + 8));
  uVar8 = uStack_d0;
  lVar3 = lVar3 - (longlong)auStack_68;
  if (lVar3 != 0) {
    uVar6 = lVar3 + uStack_d0;
    if (uVar6 < uStack_d0) {
      uVar6 = 0x7fffffffffffffff;
    }
    if (uStack_d0 < uVar6) {
      if (uStack_c8 < uVar6) {
        lStack_d8 = qvector_reserve(&lStack_d8,lStack_d8,uVar6,1);
      }
      func_0x0001015f0dcc(lStack_d8 + uStack_d0,0,uVar6 - uStack_d0);
      uStack_d0 = uVar6;
    }
    else if ((uVar6 != uStack_d0) && (uVar6 < uStack_d0)) {
      uStack_d0 = uVar6;
    }
    func_0x0001015f0de4(lStack_d8 + uVar8,auStack_68,lVar3);
  }
  FUN_10004bdc0(&lStack_d8,param_2[10]);
  FUN_1000627d0(&lStack_d8,*(undefined8 *)(param_2 + 0xc));
  if ((*param_2 & 0x200) == 0) {
    uVar4 = 0;
  }
  else {
    uVar4 = *(undefined8 *)(param_2 + 0xe);
  }
  FUN_1000627d0(&lStack_d8,uVar4);
  FUN_10004bdc0(&lStack_d8,param_2[0x10]);
  uVar5 = param_2[0x11];
  if (uStack_c8 < uStack_d0 + 1) {
    lStack_d8 = qvector_reserve(&lStack_d8,lStack_d8,uStack_d0 + 1,1);
  }
  *(char *)(uStack_d0 + lStack_d8) = (char)uVar5;
  uStack_d0 = uStack_d0 + 1;
  FUN_1000627d0(&lStack_d8,*(undefined8 *)(param_2 + 0x12));
  if (((*param_2 & 0x800000) != 0) && (1 < (int)param_2[0x14])) {
    FUN_10004bdc0(&lStack_d8);
    FUN_1000627d0(&lStack_d8,*(longlong *)(param_2 + 0x16) + 1);
    lVar3 = *(longlong *)(param_2 + 8);
    uVar5 = param_2[0x1a];
    FUN_100101a00(&lStack_d8,uVar5 & 0xffff);
    if (0 < (int)uVar5) {
      lVar9 = 0;
      uVar8 = (ulonglong)uVar5;
      do {
        lVar1 = *(longlong *)(lVar9 + *(longlong *)(param_2 + 0x18));
        lVar3 = pack_dq(auStack_58,auStack_4e,lVar1 - lVar3);
        uVar6 = uStack_d0;
        lVar3 = lVar3 - (longlong)auStack_58;
        if (lVar3 != 0) {
          uVar7 = uStack_d0 + lVar3;
          if (uVar7 < uStack_d0) {
            uVar7 = 0x7fffffffffffffff;
          }
          if (uStack_d0 < uVar7) {
            if (uStack_c8 < uVar7) {
              lStack_d8 = qvector_reserve(&lStack_d8,lStack_d8,uVar7,1);
            }
            func_0x0001015f0dcc(lStack_d8 + uStack_d0,0,uVar7 - uStack_d0);
            uStack_d0 = uVar7;
          }
          else if ((uVar7 != uStack_d0) && (uVar7 < uStack_d0)) {
            uStack_d0 = uVar7;
          }
          func_0x0001015f0de4(lStack_d8 + uVar6,auStack_58,lVar3);
        }
        lVar9 = lVar9 + 8;
        uVar8 = uVar8 - 1;
        lVar3 = lVar1;
      } while (uVar8 != 0);
      param_1 = uStack_a8;
      lVar9 = lStack_b0;
    }
  }
  if (0x400 < uStack_d0) {
    if (under_debugger == '\0') {
      interr(0x5e1);
      pcVar2 = (code *)swi(3);
      (*pcVar2)();
      return;
    }
    pcVar2 = (code *)swi(3);
    (*pcVar2)();
    return;
  }
  uVar4 = ea2node(param_1);
  uStack_e8 = 0x53;
  netnode_supset(uVar4,8,lStack_d8,uStack_d0);
  if ((((*param_2 & 0x800000) != 0) && (1 < (int)param_2[0x14])) &&
     (uVar5 = 0, *(longlong *)(param_2 + 0x1a) != 0)) {
    uVar8 = 0;
    do {
      lVar3 = *(longlong *)(*(longlong *)(param_2 + 0x18) + uVar8 * 8);
      if (lVar3 != -1) {
        auStack_c0[0] = 3;
        uStack_e8 = 0x100;
        netnode_supset(*(undefined8 *)(*(longlong *)(lVar9 + 600) + 0x68),lVar3,auStack_c0,1);
      }
      uVar5 = uVar5 + 1;
      uVar8 = (ulonglong)uVar5;
    } while (uVar8 < *(ulonglong *)(param_2 + 0x1a));
  }
  if (lStack_d8 != 0) {
    uStack_d0 = 0;
    qfree();
  }
  FUN_1015efaf0(uStack_48 ^ (ulonglong)auStack_108);
  return;
}

