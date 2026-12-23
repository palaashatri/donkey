// requested: 0x130009dc0
// resolved: FUN_130009dc0 @ 130009dc0


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

ulonglong FUN_130009dc0(longlong param_1,longlong param_2,longlong *param_3,undefined8 param_4)

{
  undefined4 *puVar1;
  longlong *plVar2;
  ulonglong *puVar3;
  uint *puVar4;
  code *pcVar5;
  char *pcVar6;
  longlong lVar7;
  bool bVar8;
  char cVar9;
  undefined2 uVar10;
  ushort uVar11;
  int iVar12;
  undefined4 uVar13;
  int iVar14;
  uint uVar15;
  undefined8 *puVar16;
  longlong lVar17;
  size_t _Size;
  char *pcVar18;
  undefined8 uVar19;
  undefined4 extraout_var_00;
  undefined6 extraout_var;
  longlong lVar20;
  char *_Str1;
  IMAGE_DOS_HEADER *pIVar21;
  ulonglong uVar22;
  undefined1 auStackY_218 [32];
  char *local_1e8;
  longlong local_1e0;
  undefined8 local_1d8;
  longlong local_1c8 [3];
  short local_1b0;
  char local_58 [16];
  ulonglong local_48;
  
  local_48 = DAT_1300211c0 ^ (ulonglong)auStackY_218;
  iVar14 = 0;
  if (1000 < param_2) {
    if (param_2 < 0xbb9) {
      if (param_2 == 3000) {
        if (*(longlong *)(param_1 + 0xa0) == -1) {
          return ((ulonglong)(~(uint)*(ushort *)(param_1 + 0xb8) & 2) | 4) >> 1;
        }
        return 1;
      }
      if (param_2 < 0x7d9) {
        if (param_2 == 0x7d8) {
          uVar22 = FUN_13000dd40(param_1,(undefined4 *)*param_3,(undefined8 *)param_3[1]);
          return (uVar22 & 0xff) * 2 - 1;
        }
        if (param_2 == 0x3e9) {
          puVar3 = (ulonglong *)*param_3;
          uVar22 = FUN_130006d30(param_1,param_3[1]);
          *puVar3 = uVar22;
          return 1;
        }
        if (param_2 == 0x3ef) {
          uVar22 = FUN_1300070e0(param_1,*param_3,param_3[1],*(uint *)(param_3 + 2),
                                 (undefined *)param_3[4],param_3[5]);
          return uVar22 & 0xff;
        }
        if (param_2 == 0x3f0) {
          uVar22 = FUN_130007270(param_1,(ulonglong *)*param_3,(undefined4 *)param_3[1],
                                 (char *)param_3[2]);
          return (uVar22 & 0xff) * 2 - 1;
        }
        if (param_2 == 0x7d1) {
          FUN_1300097f0((longlong *)*param_3,(longlong *)param_3[1]);
          return 1;
        }
        if (param_2 == 0x7d4) {
          uVar22 = FUN_13000de40(param_1,(undefined4 *)*param_3,(int)param_3[1]);
          cVar9 = (char)uVar22;
          goto joined_r0x00013000a474;
        }
      }
      else {
        if (param_2 == 0x7d9) {
          iVar14 = 0;
LAB_13000a593:
          uVar22 = FUN_13000db80(param_1,(longlong *)*param_3,iVar14);
          return (uVar22 & 0xff) * 2 - 1;
        }
        if (param_2 == 0x7da) {
          iVar14 = (int)param_3[3];
          goto LAB_13000a593;
        }
        if (param_2 == 0x7dc) {
          FUN_13000dfd0(param_1,(longlong *)*param_3,(longlong *)param_3[1]);
          return 1;
        }
        if (param_2 == 0x7df) {
          puVar4 = (uint *)*param_3;
          uVar15 = FUN_13000eb20(param_1,param_3[1],(longlong *)param_3[2]);
          *puVar4 = uVar15;
          return 1;
        }
        if (param_2 == 0x7e0) {
          FUN_13000eaf0(param_1);
          return 1;
        }
      }
      goto switchD_130009e35_caseD_3;
    }
    switch(param_2) {
    case 0xbb9:
      uVar19 = 0x84;
      goto LAB_13000a606;
    case 0xbba:
      FUN_13000af50(param_1,(longlong *)(param_1 + 0xa0),2,(ushort *)0x84,(int *)param_3);
      break;
    case 0xbbb:
      if (*(longlong *)(param_1 + 0xa8) == -1) {
        return ((ulonglong)(~(uint)*(ushort *)(param_1 + 0xb8) & 4) | 8) >> 2;
      }
      return 1;
    case 0xbbc:
      uVar19 = 0x85;
      goto LAB_13000a606;
    case 0xbbd:
      FUN_13000af50(param_1,(longlong *)(param_1 + 0xa8),4,(ushort *)0x85,(int *)param_3);
      break;
    case 0xbbe:
      if (*(longlong *)(param_1 + 0xb0) == -1) {
        return ((ulonglong)(~(uint)*(ushort *)(param_1 + 0xb8) & 8) | 0x10) >> 3;
      }
      return 1;
    case 0xbbf:
      uVar19 = 0x87;
LAB_13000a606:
      puVar16 = (undefined8 *)*param_3;
      uVar19 = get_sreg(param_3[1],uVar19);
      *puVar16 = uVar19;
      return 1;
    case 0xbc0:
      FUN_13000af50(param_1,(longlong *)(param_1 + 0xb0),8,(ushort *)0x87,(int *)param_3);
      break;
    case 0xbc1:
      return (ulonglong)(~(uint)(*(ushort *)(param_1 + 0xb8) >> 4) & 1) + 2;
    case 0xbc2:
      uVar11 = *(ushort *)(param_1 + 0xb8) | 0x10;
      if ((int)*param_3 == 3) {
        uVar11 = *(ushort *)(param_1 + 0xb8) & 0xffef;
      }
      *(ushort *)(param_1 + 0xb8) = uVar11;
      goto LAB_130009ed2;
    case 0xbc3:
      cVar9 = FUN_130010350((longlong *)*param_3,param_1,param_3[1]);
      goto joined_r0x00013000a474;
    case 0xbc4:
      FUN_130010560((longlong *)param_3[1],param_1,*param_3);
      return 1;
    case 0xbc5:
      FUN_1300105e0((longlong *)param_3[2],(longlong *)*param_3,param_3[1]);
      return 1;
    case 0xbc6:
      uVar19 = FUN_13000fd90((longlong *)*param_3,(ulonglong *)param_3[1],param_3[2]);
      cVar9 = (char)uVar19;
joined_r0x00013000a474:
      if (cVar9 != '\0') goto LAB_13000a7a5;
      break;
    case 0xbc7:
      uVar22 = FUN_130014870(param_1,(ulonglong *)0x0,(ulonglong *)0x0,(longlong *)*param_3);
      return (longlong)(int)uVar22;
    }
    goto switchD_130009e35_caseD_3;
  }
  if (param_2 == 1000) {
    plVar2 = (longlong *)*param_3;
    lVar20 = FUN_130007390(param_1,param_3[1],(undefined *)param_3[3],param_3[4]);
    *plVar2 = lVar20;
    return 1;
  }
  pIVar21 = &IMAGE_DOS_HEADER_130000000;
  uVar10 = 1;
  uVar22 = 0xffffffffffffffff;
  switch(param_2) {
  case 0:
    netnode_check(param_1 + 0x78,"$ prog pointers",0,1);
    hook_event_listener(3,param_1 + 0x80,&LPH,0);
    FUN_13000d370(param_1);
    setinf_flag(3,0x20,0);
    puVar16 = FUN_13000bb40(param_1);
    *(undefined8 **)(param_1 + 0xc0) = puVar16;
    goto switchD_130009e35_caseD_3;
  case 1:
    FUN_13000d410(param_1);
    unhook_event_listener(3,param_1 + 0x80);
    clr_module_data(DAT_130021480);
    FUN_13000c820(*(undefined8 **)(param_1 + 0xc0));
    goto switchD_130009e35_caseD_3;
  case 2:
    *(int *)(param_1 + 0xbc) = (int)*param_3;
  default:
    goto switchD_130009e35_caseD_3;
  case 4:
    FUN_1300099e0(param_1,(char *)0x1,&IMAGE_DOS_HEADER_130000000,param_4);
LAB_130009ed2:
    FUN_13000ae20(param_1);
    goto switchD_130009e35_caseD_3;
  case 8:
    plVar2 = (longlong *)param_3[3];
    lVar20 = FUN_13000b030(param_1,(char *)*param_3,(int)param_3[1],(longlong *)param_3[2],
                           (char)param_3[4]);
    if (lVar20 != 0) {
      if (plVar2 != (longlong *)0x0) {
        *plVar2 = lVar20;
      }
      return 0xffffffffffffffff;
    }
    goto LAB_13000a7a5;
  case 10:
    uVar10 = FUN_130005050(param_1,*param_3);
    uVar22 = (ulonglong)(int)CONCAT62(extraout_var,uVar10);
    break;
  case 0xb:
    uVar19 = FUN_130006e80(param_1,(longlong *)*param_3,&IMAGE_DOS_HEADER_130000000,param_4);
    if ((int)uVar19 != 0) {
      uVar22 = 1;
    }
    break;
  case 0xc:
    FUN_130008b60((longlong *)*param_3);
    uVar22 = 1;
    break;
  case 0xd:
    FUN_130008b00(param_1,(longlong *)*param_3,&IMAGE_DOS_HEADER_130000000,param_4);
    uVar22 = 1;
    break;
  case 0xe:
    FUN_130008b80((longlong *)*param_3,param_3[1]);
    uVar22 = 1;
    break;
  case 0xf:
    _guard_check_icall();
    uVar22 = 1;
    break;
  case 0x11:
    FUN_130008ca0((longlong *)*param_3);
    uVar22 = 1;
    break;
  case 0x13:
    uVar22 = thunk_FUN_130008d70((longlong *)*param_3,(char *)param_3[1]);
    uVar22 = (uVar22 & 0xff) * 2 - 1;
    break;
  case 0x20:
    uVar22 = FUN_130006ad0(param_1,*param_3);
    iVar14 = ((uint)uVar22 & 0xff) * 2 + -1;
    goto switchD_130009e35_caseD_3;
  case 0x22:
    bVar8 = FUN_130006680(param_1,(longlong *)*param_3);
    uVar22 = (ulonglong)bVar8 * 2 - 1;
    break;
  case 0x23:
    bVar8 = FUN_130006a60(param_1,(longlong *)*param_3,*(byte *)(param_3 + 1) & 1);
    iVar14 = (uint)bVar8 * 2 + -1;
    goto switchD_130009e35_caseD_3;
  case 0x24:
    uVar19 = FUN_130006b90(param_1,(longlong *)*param_3);
    iVar14 = (int)uVar19;
    goto switchD_130009e35_caseD_3;
  case 0x2b:
    uVar13 = FUN_130008360();
    uVar22 = CONCAT44(extraout_var_00,uVar13);
    break;
  case 0x2e:
    puVar1 = (undefined4 *)*param_3;
    uVar19 = FUN_130007330(param_3[1],(char *)param_3[2]);
    *puVar1 = (int)uVar19;
    uVar22 = 1;
    break;
  case 0x3b:
    FUN_13000fc20(param_1,*param_3,'\0');
    uVar22 = 1;
    break;
  case 0x3c:
    *(undefined4 *)*param_3 = 0;
    uVar22 = 1;
    break;
  case 0x3f:
    invalidate_regfinder_cache(param_3[1],*param_3,(int)param_3[2]);
    goto switchD_130009e35_caseD_3;
  case 0x41:
    invalidate_regfinder_cache(param_3[1],*param_3,0);
    goto switchD_130009e35_caseD_3;
  case 0x43:
    lVar20 = param_3[1];
    plVar2 = (longlong *)param_3[3];
    if (((((*param_3 == -1) && ((char)param_3[2] != '\0')) && (*plVar2 == lVar20)) &&
        ((lVar17 = getseg(lVar20), *(char *)(lVar17 + 0xb8) == '\x02' &&
         (5 < (ulonglong)(*(longlong *)(lVar17 + 8) - lVar20))))) &&
       (uVar11 = get_word(lVar20), uVar11 < 0x1001)) {
      FUN_130001000(local_1c8);
      iVar12 = decode_insn(local_1c8,lVar20 + 2);
      if (((0 < iVar12) && ((local_1b0 == 0x2d || (local_1b0 == 0x4f)))) &&
         (uVar22 = FUN_130014b90(param_1,local_1c8), (char)uVar22 != '\0')) {
        *plVar2 = lVar20 + 2;
      }
    }
    goto switchD_130009e35_caseD_3;
  case 0x50:
    lVar20 = get_func(*param_3);
    if (lVar20 != 0) {
      FUN_13000fc20(param_1,lVar20,'\x01');
      return 1;
    }
LAB_13000a7a5:
    uVar22 = 1;
    break;
  case 0x56:
    lVar20 = *(longlong *)(param_1 + 0x10);
    lVar17 = getinf_buf(1,local_58,0x10);
    if (lVar17 == 0) {
      local_58[0] = '\0';
    }
    local_1e8 = (char *)0x0;
    local_1e0 = 0;
    local_1d8 = 0;
    _Size = strlen(local_58);
    lVar17 = _Size + 1;
    pcVar18 = (char *)0x0;
    if (lVar17 != 0) {
      param_4 = 1;
      pcVar18 = (char *)qvector_reserve(&local_1e8,0,lVar17);
      local_1e8 = pcVar18;
    }
    local_1e0 = lVar17;
    memmove(pcVar18,local_58,_Size);
    lVar7 = local_1e0;
    pcVar6 = local_1e8;
    local_1e8[_Size] = '\0';
    lVar17 = 0;
    puVar16 = *(undefined8 **)(lVar20 + 0x18);
    pcVar18 = (char *)*puVar16;
    while( true ) {
      if (pcVar18 == (char *)0x0) {
        if (*under_debugger_exref == (code)0x0) {
                    /* WARNING: Subroutine does not return */
          interr(0x2860);
        }
        pcVar5 = (code *)swi(3);
        uVar22 = (*pcVar5)();
        return uVar22;
      }
      if (*pcVar18 == '-') {
        pcVar18 = pcVar18 + 1;
      }
      _Str1 = "";
      if (lVar7 != 0) {
        _Str1 = pcVar6;
      }
      iVar12 = strcmp(_Str1,pcVar18);
      if (iVar12 == 0) break;
      lVar17 = lVar17 + 1;
      pcVar18 = (char *)puVar16[lVar17];
    }
    if (pcVar6 != (char *)0x0) {
      local_1e0 = 0;
      qfree(pcVar6);
    }
    *(int *)(param_1 + 0xbc) = (int)lVar17;
    pIVar21 = (IMAGE_DOS_HEADER *)0x0;
    invalidate_regfinder_cache(0xffffffffffffffff);
  case 5:
    FUN_1300099e0(param_1,(char *)0x0,pIVar21,param_4);
    uVar19 = netnode_altval(*(undefined8 *)(param_1 + 0x78),2,0x41);
    uVar19 = node2ea(uVar19);
    *(undefined8 *)(param_1 + 0x98) = uVar19;
    uVar19 = netnode_altval(*(undefined8 *)(param_1 + 0x78),1,0x41);
    uVar19 = node2ea(uVar19);
    *(undefined8 *)(param_1 + 0xa0) = uVar19;
    uVar19 = netnode_altval(*(undefined8 *)(param_1 + 0x78),3,0x41);
    uVar19 = node2ea(uVar19);
    *(undefined8 *)(param_1 + 0xa8) = uVar19;
    uVar19 = netnode_altval(*(undefined8 *)(param_1 + 0x78),4,0x241);
    *(undefined8 *)(param_1 + 0xb0) = uVar19;
    lVar20 = netnode_altval(*(undefined8 *)(param_1 + 0x78),0xfffffffffffffffe,0x41);
    if (lVar20 != 0) {
      uVar10 = netnode_altval(*(undefined8 *)(param_1 + 0x78),0xffffffffffffffff,0x41);
    }
    *(undefined2 *)(param_1 + 0xb8) = uVar10;
    goto switchD_130009e35_caseD_3;
  case 0x5e:
    FUN_13000cf80(*param_3);
    goto switchD_130009e35_caseD_3;
  case 0x5f:
    netnode_check(param_1 + 0x78,"$ prog pointers",0,1);
switchD_130009e35_caseD_3:
    uVar22 = (ulonglong)iVar14;
    break;
  case 0x60:
    if ((*(int *)(*(longlong *)((longlong)ThreadLocalStoragePointer + (ulonglong)_tls_index * 8) + 4
                 ) < DAT_1300214f0) && (FUN_130015320(&DAT_1300214f0), DAT_1300214f0 == -1)) {
      _DAT_130021490 = *(undefined8 *)(param_1 + 0x78);
      _DAT_130021498 = 0x2241;
      _DAT_1300214a0 = 2;
      _DAT_1300214a8 = *(undefined8 *)(param_1 + 0x78);
      _DAT_1300214b0 = 0x2241;
      _DAT_1300214b8 = 1;
      _DAT_1300214c0 = *(undefined8 *)(param_1 + 0x78);
      _DAT_1300214c8 = 0x2241;
      _DAT_1300214d0 = 3;
      _DAT_1300214d8 = *(undefined8 *)(param_1 + 0x78);
      _DAT_1300214e0 = 0x2241;
      _DAT_1300214e8 = 4;
      _Init_thread_footer(&DAT_1300214f0);
    }
    iVar14 = cvt64_node_supval_for_event(param_3,&DAT_130021490,4);
    uVar22 = (ulonglong)iVar14;
    break;
  case 0x62:
    uVar22 = *(ulonglong *)(param_1 + 0xc0);
  }
  return uVar22;
}

