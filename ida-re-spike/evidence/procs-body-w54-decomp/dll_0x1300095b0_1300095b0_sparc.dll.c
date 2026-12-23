// requested: 0x1300095b0
// resolved: FUN_1300095b0 @ 1300095b0


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

ulonglong FUN_1300095b0(longlong param_1,longlong param_2,longlong *param_3)

{
  undefined8 *puVar1;
  undefined4 *puVar2;
  int *piVar3;
  code *pcVar4;
  char *pcVar5;
  longlong lVar6;
  char cVar7;
  byte bVar8;
  bool bVar9;
  undefined2 uVar10;
  undefined4 uVar11;
  uint uVar12;
  int iVar13;
  longlong lVar14;
  size_t _Size;
  char *pcVar15;
  longlong lVar16;
  undefined7 extraout_var;
  undefined8 uVar17;
  undefined6 extraout_var_00;
  ulonglong uVar18;
  ushort uVar19;
  char *_Str1;
  undefined *puVar20;
  longlong *plVar21;
  undefined1 auStack_a8 [32];
  char *local_78;
  longlong local_70;
  undefined8 local_68;
  char local_58 [16];
  ulonglong local_48;
  
  local_48 = DAT_1300130c0 ^ (ulonglong)auStack_a8;
  uVar18 = 0;
  if (0x7d4 < param_2) {
    if (param_2 != 0x7d6) {
      if (param_2 == 0x7d9) {
        uVar18 = FUN_1300047f0((longlong *)*param_3);
        return (uVar18 & 0xff) * 2 - 1;
      }
      if (param_2 == 0x7df) {
        piVar3 = (int *)*param_3;
        iVar13 = FUN_130008080(param_1,param_3[1],(longlong *)param_3[2]);
        *piVar3 = iVar13;
        return 1;
      }
      if (param_2 == 3000) {
        pcVar15 = (char *)*param_3;
        netnode_supset(*(undefined8 *)(param_1 + 0x78),0xffffffffffffffff,pcVar15,0);
        plVar21 = (longlong *)(param_1 + 0x80);
        if (*plVar21 != 0) {
          FUN_130009f40(plVar21,0);
          qfree(*plVar21);
          *plVar21 = 0;
          *(undefined8 *)(param_1 + 0x90) = 0;
        }
        if ((pcVar15 != (char *)0x0) && (*pcVar15 != '\0')) {
          read_ioports(plVar21,0,pcVar15,0);
        }
      }
      else if (param_2 == 0xbb9) {
        uVar19 = *(ushort *)(param_1 + 0xa0) | 8;
        if ((char)*param_3 == '\0') {
          uVar19 = *(ushort *)(param_1 + 0xa0) & 0xfff7;
        }
        *(ushort *)(param_1 + 0xa0) = uVar19;
        goto LAB_130009798;
      }
    }
    goto switchD_13000961a_caseD_3;
  }
  if (param_2 == 0x7d4) {
    piVar3 = (int *)*param_3;
    if (((int)param_3[1] == 0x70) || (((int)param_3[1] - 0x80U & 0xffffffef) == 0)) {
      *piVar3 = 0;
      if (*(longlong *)(piVar3 + 2) != 0) {
        piVar3[4] = 0;
        piVar3[5] = 0;
        qfree();
        piVar3[2] = 0;
        piVar3[3] = 0;
        piVar3[6] = 0;
        piVar3[7] = 0;
      }
      if (*(longlong *)(piVar3 + 8) != 0) {
        piVar3[10] = 0;
        piVar3[0xb] = 0;
        qfree();
        piVar3[8] = 0;
        piVar3[9] = 0;
        piVar3[0xc] = 0;
        piVar3[0xd] = 0;
      }
      piVar3[1] = piVar3[4];
      if ((*piVar3 == 2) || ((*piVar3 - 4U & 0xfffffffd) == 0)) {
        piVar3[1] = piVar3[4] + piVar3[10];
      }
      goto LAB_130009c8a;
    }
    goto switchD_13000961a_caseD_3;
  }
  switch(param_2) {
  case 0:
    netnode_check(param_1 + 0x78,"$ sparc",0,1);
    uVar10 = register_custom_fixup(param_1 + 0xe8);
    *(undefined2 *)(param_1 + 0x120) = uVar10;
    uVar10 = register_custom_fixup(param_1 + 0xb0);
    *(undefined2 *)(param_1 + 0x122) = uVar10;
    uVar11 = register_custom_refinfo(&DAT_13000feb8);
    *(undefined4 *)(param_1 + 0x124) = uVar11;
    uVar12 = register_custom_refinfo(&DAT_13000ff20);
    *(uint *)(param_1 + 0x128) = uVar12;
    *(uint *)(param_1 + 0x100) = *(uint *)(param_1 + 0x124) | 0x40;
    *(uint *)(param_1 + 200) = uVar12 | 0x40;
    goto switchD_13000961a_caseD_3;
  case 1:
    *(undefined4 *)(param_1 + 0x100) = 0x40;
    *(undefined4 *)(param_1 + 200) = 0x40;
    unregister_custom_refinfo(*(undefined4 *)(param_1 + 0x128));
    unregister_custom_refinfo(*(undefined4 *)(param_1 + 0x124));
    unregister_custom_fixup(*(undefined2 *)(param_1 + 0x122));
    unregister_custom_fixup(*(undefined2 *)(param_1 + 0x120));
    if (*(longlong *)(param_1 + 0x80) != 0) {
      FUN_130009f40((longlong *)(param_1 + 0x80),0);
      qfree(*(undefined8 *)(param_1 + 0x80));
      *(undefined8 *)(param_1 + 0x80) = 0;
      *(undefined8 *)(param_1 + 0x90) = 0;
    }
    clr_module_data(DAT_1300131e0);
    goto switchD_13000961a_caseD_3;
  case 2:
    lVar16 = *param_3;
    *(int *)(param_1 + 0xac) = (int)lVar16;
    if ((char)param_3[1] == '\0') {
      setinf_flag(3,0x20,CONCAT71(0x1300000,(int)lVar16 != 0));
    }
  default:
    goto switchD_13000961a_caseD_3;
  case 4:
    if (*(longlong *)(param_1 + 0x88) != 0) {
      lVar16 = 0;
      do {
        uVar17 = *(undefined8 *)(lVar16 + *(longlong *)(param_1 + 0x80));
        cVar7 = is_mapped(uVar17);
        if ((cVar7 != '\0') && (uVar12 = get_flags_ex(uVar17,4), (uVar12 & 0xc000) != 0x4000)) {
          puVar20 = &DAT_13000ed99;
          if (*(longlong *)(lVar16 + 0x10 + *(longlong *)(param_1 + 0x80)) != 0) {
            puVar20 = *(undefined **)(lVar16 + 8 + *(longlong *)(param_1 + 0x80));
          }
          set_name(uVar17,puVar20,0x1000);
        }
        uVar12 = (int)uVar18 + 1;
        uVar18 = (ulonglong)uVar12;
        lVar16 = lVar16 + 0x58;
      } while ((ulonglong)(longlong)(int)uVar12 < *(ulonglong *)(param_1 + 0x88));
    }
LAB_130009798:
    FUN_13000a080(param_1);
    goto switchD_13000961a_caseD_3;
  case 8:
    plVar21 = (longlong *)param_3[3];
    lVar16 = FUN_13000a0c0(param_1,(char *)*param_3,(int)param_3[1],param_3[2],(char)param_3[4]);
    if (lVar16 != 0) {
      if (plVar21 != (longlong *)0x0) {
        *plVar21 = lVar16;
      }
      return 0xffffffffffffffff;
    }
LAB_130009c8a:
    uVar18 = 1;
    break;
  case 10:
    uVar18 = FUN_130003820(param_1,*param_3);
    uVar18 = (ulonglong)(int)uVar18;
    break;
  case 0xb:
    uVar17 = FUN_1300075e0(param_1,*param_3);
    uVar18 = 0xffffffffffffffff;
    if ((int)uVar17 != 0) {
      uVar18 = 1;
    }
    break;
  case 0xc:
    FUN_130008c10((longlong *)*param_3);
    uVar18 = 1;
    break;
  case 0xd:
    FUN_130008b30(param_1,(longlong *)*param_3);
    uVar18 = 1;
    break;
  case 0xe:
    FUN_130008c30(param_1,(longlong *)*param_3,param_3[1]);
    uVar18 = 1;
    break;
  case 0xf:
    _guard_check_icall();
    uVar18 = 1;
    break;
  case 0x11:
    FUN_130008350((longlong *)*param_3);
    uVar18 = 1;
    break;
  case 0x12:
    thunk_FUN_130008840((longlong *)*param_3);
    uVar18 = 1;
    break;
  case 0x13:
    uVar18 = thunk_FUN_130008410((longlong *)*param_3,(undefined1 *)param_3[1]);
    uVar18 = (uVar18 & 0xff) * 2 - 1;
    break;
  case 0x20:
    uVar17 = FUN_130006130(param_1,*param_3);
    uVar18 = 0xffffffffffffffff;
    if ((int)uVar17 == 1) {
      uVar18 = 1;
    }
    break;
  case 0x24:
    lVar16 = FUN_130004ee0((undefined8 *)*param_3);
    if (0 < lVar16) {
      uVar18 = 100;
    }
    break;
  case 0x25:
    bVar8 = FUN_130007f90(*param_3,(char)param_3[1]);
    uVar18 = (ulonglong)bVar8 * 2 - 1;
    break;
  case 0x2b:
    uVar10 = FUN_130008240(*param_3);
    uVar18 = (ulonglong)(int)CONCAT62(extraout_var_00,uVar10);
    break;
  case 0x2e:
    puVar2 = (undefined4 *)*param_3;
    bVar9 = FUN_1300061e0(param_3[1],param_3[2]);
    *puVar2 = (int)CONCAT71(extraout_var,bVar9);
    uVar18 = 1;
    break;
  case 0x2f:
    if ((*(char *)(*param_3 + 1) == '\0') || (uVar18 = 1, *(char *)(*param_3 + 1) == '\x01')) {
      uVar18 = 0xffffffffffffffff;
    }
    break;
  case 0x37:
    uVar17 = FUN_130005ee0(*param_3,(undefined8 *)param_3[1]);
    uVar18 = (ulonglong)(int)uVar17;
    break;
  case 0x3b:
    FUN_130004c50((undefined8 *)*param_3);
    uVar18 = 1;
    break;
  case 0x3c:
    puVar2 = (undefined4 *)*param_3;
    uVar17 = FUN_130007f80();
    *puVar2 = (int)uVar17;
    uVar18 = 1;
    break;
  case 0x56:
    lVar16 = *(longlong *)(param_1 + 0x10);
    lVar14 = getinf_buf(1,local_58,0x10);
    if (lVar14 == 0) {
      local_58[0] = '\0';
    }
    local_78 = (char *)0x0;
    local_70 = 0;
    local_68 = 0;
    _Size = strlen(local_58);
    lVar14 = _Size + 1;
    pcVar15 = (char *)0x0;
    if (lVar14 != 0) {
      pcVar15 = (char *)qvector_reserve(&local_78,0,lVar14,1);
      local_78 = pcVar15;
    }
    local_70 = lVar14;
    memmove(pcVar15,local_58,_Size);
    lVar6 = local_70;
    pcVar5 = local_78;
    local_78[_Size] = '\0';
    lVar14 = 0;
    puVar1 = *(undefined8 **)(lVar16 + 0x18);
    pcVar15 = (char *)*puVar1;
    while( true ) {
      if (pcVar15 == (char *)0x0) {
        if (*under_debugger_exref == (code)0x0) {
                    /* WARNING: Subroutine does not return */
          interr(0x2860);
        }
        pcVar4 = (code *)swi(3);
        uVar18 = (*pcVar4)();
        return uVar18;
      }
      if (*pcVar15 == '-') {
        pcVar15 = pcVar15 + 1;
      }
      _Str1 = "";
      if (lVar6 != 0) {
        _Str1 = pcVar5;
      }
      iVar13 = strcmp(_Str1,pcVar15);
      if (iVar13 == 0) break;
      lVar14 = lVar14 + 1;
      pcVar15 = (char *)puVar1[lVar14];
    }
    if (pcVar5 != (char *)0x0) {
      local_70 = 0;
      qfree(pcVar5);
    }
    *(int *)(param_1 + 0xac) = (int)lVar14;
    setinf_flag(3,0x20,(int)lVar14 != 0);
  case 5:
    uVar10 = netnode_altval(*(undefined8 *)(param_1 + 0x78),0xffffffffffffffff,0x41);
    *(undefined2 *)(param_1 + 0xa0) = uVar10;
    cVar7 = getinf_flag(0xb,4);
    if (cVar7 != '\0') {
      *(ushort *)(param_1 + 0xa0) = *(ushort *)(param_1 + 0xa0) | 2;
    }
    local_78 = (char *)0x0;
    local_70 = 0;
    local_68 = 0;
    lVar16 = netnode_qsupstr(*(undefined8 *)(param_1 + 0x78),&local_78,0xffffffffffffffff,0x53);
    if (0 < lVar16) {
      pcVar15 = "";
      if (local_70 != 0) {
        pcVar15 = local_78;
      }
      plVar21 = (longlong *)(param_1 + 0x80);
      if (*plVar21 != 0) {
        FUN_130009f40(plVar21,0);
        qfree(*plVar21);
        *plVar21 = 0;
        *(undefined8 *)(param_1 + 0x90) = 0;
      }
      if ((pcVar15 != (char *)0x0) && (*pcVar15 != '\0')) {
        read_ioports(plVar21,0,pcVar15,0);
      }
    }
    if (local_78 != (char *)0x0) {
      local_70 = 0;
      qfree();
    }
    goto switchD_13000961a_caseD_3;
  case 0x5e:
    FUN_13000a320(*param_3);
    goto switchD_13000961a_caseD_3;
  case 0x5f:
    netnode_check(param_1 + 0x78,"$ sparc",0,1);
switchD_13000961a_caseD_3:
    uVar18 = 0;
    break;
  case 0x60:
    if ((*(int *)(*(longlong *)((longlong)ThreadLocalStoragePointer + (ulonglong)_tls_index * 8) + 4
                 ) < DAT_130013218) && (FUN_13000a990(&DAT_130013218), DAT_130013218 == -1)) {
      _DAT_1300131e8 = *(undefined8 *)(param_1 + 0x78);
      _DAT_1300131f0 = 0x53;
      _DAT_1300131f8 = 0xffffffffffffffff;
      _DAT_130013200 = *(undefined8 *)(param_1 + 0x78);
      _DAT_130013208 = 0x241;
      _DAT_130013210 = 0xffffffffffffffff;
      _Init_thread_footer(&DAT_130013218);
    }
    iVar13 = cvt64_node_supval_for_event(param_3,&DAT_1300131e8,2);
    uVar18 = (ulonglong)iVar13;
  }
  return uVar18;
}

