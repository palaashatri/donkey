// requested: set_func_name_if_jumpfunc
// resolved: set_func_name_if_jumpfunc @ 1002243d0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void set_func_name_if_jumpfunc(undefined8 *param_1,undefined8 param_2)

{
  undefined8 uVar1;
  undefined8 uVar2;
  longlong *plVar3;
  char cVar4;
  uint uVar5;
  int iVar6;
  longlong lVar7;
  ulonglong uVar8;
  longlong lVar9;
  ulonglong uVar10;
  longlong lVar11;
  undefined1 auStack_228 [32];
  undefined4 uStack_208;
  longlong lStack_1f8;
  longlong alStack_1f0 [7];
  undefined1 auStack_1b8 [24];
  undefined2 uStack_1a0;
  ulonglong uStack_48;
  
                    /* 0x2243d0  1634  set_func_name_if_jumpfunc */
  plVar3 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)auStack_228;
  if (param_1 == (undefined8 *)0x0) goto code_r0x00010022128d;
  alStack_1f0[3] = 0;
  alStack_1f0[4] = 0;
  alStack_1f0[5] = 0;
  uVar1 = *param_1;
  lVar9 = *plVar3;
  lVar7 = FUN_100216f50(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_1,&lStack_1f8);
  if ((lVar7 == -1) && (lStack_1f8 == -1)) {
code_r0x00010022112f:
    uVar8 = FUN_10006dd90(plVar3,uVar1);
    uVar5 = FUN_1001da070(*plVar3,10);
    if (((uVar5 >> 0x1c & 1) != 0) &&
       (uVar10 = FUN_10006d8f0(plVar3,uVar1,4), (uVar10 >> 0xe & 1) == 0)) {
      uVar10 = 0x100000000;
      if (*(int *)(plVar3[3] + 0x18) == 8) {
        uVar10 = 0xffffffffffffffff;
      }
      if ((((uVar10 <= uVar8) || (uVar10 = FUN_10006d8f0(plVar3,uVar8,4), (uVar10 >> 0x10 & 1) == 0)
           ) || (iVar6 = is_align_insn(uVar8), iVar6 != 0)) &&
         (cVar4 = FUN_100091270(plVar3,uVar1,3), cVar4 != '\0')) {
        lVar9 = *(longlong *)(*plVar3 + 0x630);
        lVar7 = netnode_altval(*(undefined8 *)(lVar9 + 8),0,0x41);
        uStack_208 = 0x41;
        lStack_1f8 = lVar7 + 1;
        netnode_supset(*(undefined8 *)(lVar9 + 8),0,&lStack_1f8,8);
        FUN_10002cc20(alStack_1f0 + 3,&UNK_1019ad7f0,lVar7 + 1);
        cVar4 = FUN_100094aa0(plVar3,uVar1,alStack_1f0[3],0x20);
        if ((cVar4 != '\0') && (uVar5 = FUN_1001da070(*plVar3,10), (uVar5 >> 0x1a & 1) != 0)) {
          param_1[2] = param_1[2] | 0x40;
          FUN_1002220a0(plVar3,param_1,0);
        }
      }
    }
  }
  else {
    uVar2 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
    cVar4 = FUN_100217d60(uVar2,param_1,lVar7);
    if (cVar4 == '\0') {
      FUN_100217d60(uVar2,param_1,lStack_1f8);
    }
    cVar4 = FUN_100217c40(lVar9,param_1,lVar7,0);
    if (cVar4 == '\0') {
      FUN_100217c40(lVar9,param_1,lStack_1f8,0);
    }
    if (lVar7 != -1) {
      FUN_1000ee2f0(plVar3,lVar7,lVar7 + 1,0x23);
    }
    uVar5 = func_0x00010007c440(uVar1);
    lVar9 = lStack_1f8;
    if ((uVar5 >> 0xb & 1) == 0) {
      uVar5 = func_0x00010007c440(lVar7);
      if ((uVar5 >> 0xb & 1) == 0) {
        uVar5 = func_0x00010007c440(lVar9);
        if ((uVar5 >> 0xb & 1) == 0) goto code_r0x000100220e83;
        lVar11 = lVar9;
      }
      else {
        lVar11 = lVar7;
      }
      if (lVar11 != -1) {
        lStack_1f8 = 0;
        cVar4 = FUN_1002038c0(plVar3,&lStack_1f8,lVar11);
        if (cVar4 != '\0') {
          uVar5 = func_0x00010007c440(lVar11);
          FUN_100263ed0(plVar3,uVar1,&lStack_1f8,uVar5 >> 0x19 & 1);
        }
        clear_tinfo_t(&lStack_1f8);
      }
    }
code_r0x000100220e83:
    uVar5 = func_0x00010007c440(lVar7);
    if (((uVar5 >> 0x1a & 1) != 0) || (uVar5 = func_0x00010007c440(lVar9), (uVar5 >> 0x1a & 1) != 0)
       ) {
      func_0x00010007e680(uVar1,0x4000000);
    }
    uVar5 = FUN_1001da070(*plVar3,10);
    if ((uVar5 >> 0x1b & 1) == 0) goto code_r0x00010022112f;
    uVar8 = FUN_10006d8f0(plVar3,uVar1,4);
    if ((uVar8 >> 0xe & 1) == 0) {
      cVar4 = FUN_1002179b0(uVar1,lVar7);
      if ((cVar4 != '\0') || (cVar4 = FUN_1002179b0(uVar1,lVar9), cVar4 != '\0'))
      goto code_r0x000100221070;
      FUN_100094850(plVar3,0xffffffffffffffff,uVar1);
      lVar9 = FUN_10021b5c0(plVar3,uVar1);
      *(ulonglong *)(lVar9 + 0x10) = *(ulonglong *)(lVar9 + 0x10) | 0x80;
code_r0x00010022109e:
      FUN_1002220a0(plVar3,lVar9,0);
      FUN_10006c370(0x26,lVar9);
    }
    else {
      alStack_1f0[0] = 0;
      alStack_1f0[1] = 0;
      alStack_1f0[2] = 0;
      cVar4 = FUN_10021c7b0(alStack_1f0 + 3,lVar7,param_2);
      if ((cVar4 == '\0') && (cVar4 = FUN_10021c7b0(alStack_1f0 + 3,lVar9,param_2), cVar4 == '\0'))
      {
        if ((lVar9 == -1) && (uVar8 = FUN_10006d8f0(plVar3,lVar7,4), (uVar8 >> 0xe & 1) == 0)) {
          func_0x000100048a90(auStack_1b8);
          iVar6 = decode_insn(auStack_1b8,lVar7);
          if ((iVar6 == 0) ||
             ((cVar4 = FUN_100091170(plVar3,auStack_1b8,3), cVar4 == '\0' &&
              ((lVar9 = FUN_10004bce0(0x26,auStack_1b8), lVar9 == 1 ||
               ((lVar9 != 2 && (cVar4 = has_insn_feature(uStack_1a0,0x4000), cVar4 == '\0')))))))) {
            lVar9 = get_ea_name(alStack_1f0,uVar1,0,0);
            if (lVar9 < 1) goto code_r0x0001002210c3;
            cVar4 = FUN_100094aa0(plVar3,lVar7,alStack_1f0[0],0x1800);
            if (cVar4 != '\0') {
              uVar5 = FUN_10006d8f0(plVar3,uVar1,4);
              if ((uVar5 & 0xc000) == 0xc000) {
                FUN_100092190(plVar3,lVar7);
              }
              uVar5 = func_0x00010007c440(uVar1);
              if ((uVar5 >> 10 & 1) != 0) {
                func_0x00010007e680(lVar7,0x400);
              }
            }
          }
        }
code_r0x00010022105b:
        if (alStack_1f0[0] != 0) {
          alStack_1f0[1] = 0;
          func_0x0001003afc60();
        }
code_r0x000100221070:
        lVar9 = FUN_10021b5c0(plVar3,uVar1);
        *(ulonglong *)(lVar9 + 0x10) = *(ulonglong *)(lVar9 + 0x10) | 0x80;
        uVar5 = FUN_1001da070(*plVar3,10);
        if ((uVar5 >> 0x1a & 1) != 0) {
          *(ulonglong *)(lVar9 + 0x10) = *(ulonglong *)(lVar9 + 0x10) | 0x40;
        }
        goto code_r0x00010022109e;
      }
      lVar9 = get_ea_name(alStack_1f0,uVar1,0x200,0);
      if ((0 < lVar9) && (cVar4 = FUN_10021c320(alStack_1f0[0],alStack_1f0[3]), cVar4 != '\0'))
      goto code_r0x00010022105b;
code_r0x0001002210c3:
      if (alStack_1f0[0] != 0) {
        alStack_1f0[1] = 0;
        func_0x0001003afc60();
      }
    }
  }
  if (alStack_1f0[3] != 0) {
    alStack_1f0[4] = 0;
    func_0x0001003afc60();
  }
code_r0x00010022128d:
  FUN_1015efaf0(uStack_48 ^ (ulonglong)auStack_228);
  return;
}

