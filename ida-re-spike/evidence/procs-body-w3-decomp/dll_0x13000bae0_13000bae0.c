// requested: 0x13000bae0
// resolved: FUN_13000bae0 @ 13000bae0


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

ulonglong FUN_13000bae0(longlong param_1,longlong param_2,longlong *param_3,undefined *param_4)

{
  longlong lVar1;
  undefined8 *puVar2;
  undefined4 *puVar3;
  int *piVar4;
  code *pcVar5;
  char *pcVar6;
  longlong lVar7;
  bool bVar8;
  undefined1 uVar9;
  undefined2 uVar10;
  ushort uVar11;
  int iVar12;
  longlong lVar13;
  size_t _Size;
  char *pcVar14;
  undefined8 uVar15;
  undefined7 extraout_var;
  ulonglong uVar16;
  undefined **ppuVar17;
  char *_Str1;
  ushort *puVar18;
  ulonglong *puVar19;
  short sVar20;
  undefined1 auStackY_a8 [32];
  char *local_78;
  longlong local_70;
  undefined8 local_68;
  ulonglong local_60;
  ushort local_58;
  ulonglong local_56;
  char local_48 [16];
  ulonglong local_38;
  
  local_38 = DAT_1300160c0 ^ (ulonglong)auStackY_a8;
  uVar16 = 0;
  if (1000 < param_2) {
    if (param_2 != 0x3e9) {
      if (param_2 == 0x3ef) {
        uVar16 = FUN_1300086c0(param_1,*param_3,param_3[1],*(uint *)(param_3 + 2),
                               (undefined *)param_3[4],param_3[5]);
        return uVar16 & 0xff;
      }
      return 0;
    }
    puVar19 = (ulonglong *)*param_3;
    uVar16 = FUN_130007f80(param_1,param_3[1]);
LAB_13000c169:
    *puVar19 = uVar16;
    goto LAB_13000c16c;
  }
  if (param_2 == 1000) {
    puVar19 = (ulonglong *)*param_3;
    uVar16 = FUN_1300088d0(param_1,param_3[1],(undefined *)param_3[3],param_3[4]);
    goto LAB_13000c169;
  }
  switch(param_2) {
  case 0:
    netnode_check(param_1 + 0x78,"$ mc68k",0,1);
    netnode_check(param_1 + 0x80,"$ frame pointers",0,1);
    hook_event_listener(3,param_1 + 0x88,&LPH,0);
    setinf_flag(3,0x20,1);
    read_ioports(param_1 + 0xa0,0,"atrap.cfg",0);
    uVar16 = 0;
    break;
  case 1:
    if (*(longlong *)(param_1 + 0xa0) != 0) {
      FUN_13000c300((longlong *)(param_1 + 0xa0),0);
      qfree(*(undefined8 *)(param_1 + 0xa0));
      *(undefined8 *)(param_1 + 0xa0) = 0;
      *(undefined8 *)(param_1 + 0xb0) = 0;
    }
    unhook_event_listener(3,param_1 + 0x88);
    clr_module_data(DAT_130016230);
    uVar16 = 0;
    break;
  case 2:
    lVar1 = *param_3;
    *(int *)(param_1 + 0xbc) = (int)lVar1;
    ppuVar17 = &PTR_DAT_1300120a0;
    if ((int)lVar1 == 0) {
      ppuVar17 = &PTR_DAT_1300120d0;
    }
    *(undefined ***)(*(longlong *)(param_1 + 0x10) + 0x28) = ppuVar17;
    uVar16 = 0;
    break;
  default:
    return 0;
  case 4:
    uVar15 = get_name_ea(0xffffffffffffffff,"A5BASE");
    *(undefined8 *)(param_1 + 0xc0) = uVar15;
    uVar15 = get_name_ea(0xffffffffffffffff,"A4BASE");
    *(undefined8 *)(param_1 + 200) = uVar15;
    iVar12 = getinf(5);
    if ((iVar12 == 2) || (((iVar12 - 5U & 0xfffffff6) == 0 && (iVar12 != 0xe)))) {
      FUN_13000b5f0();
    }
    FUN_13000c440(param_1);
    uVar16 = 0;
    break;
  case 8:
    piVar4 = (int *)param_3[2];
    puVar2 = (undefined8 *)param_3[3];
    lVar1 = param_3[4];
    if ((char *)*param_3 == (char *)0x0) {
      iVar12 = FUN_13000b5b0("HELP\nMC68K specific analyzer options\n\nImmediate operands are unsigned by default\n\n       If this option is off, then\n         a 8bit operand like 0xF0 will be represented as -0x10\n         a 16bit operand like 0xFF00 will be represented as -0x100\n         a 32bit operand like 0xFFFF0000 will be represented as -0x10000\nENDHELP\nMC68K specific analyzer options\n\n <Immediate operands are ~u~nsigned by default:C>>\n\n\n"
                             ,param_1 + 0xb8,&IMAGE_DOS_HEADER_130000000,param_4);
      if (iVar12 == 0) goto LAB_13000c16c;
    }
    else {
      iVar12 = strcmp((char *)*param_3,"MC68K_UNSIGNED_OPS");
      if (iVar12 != 0) {
        uVar15 = 1;
LAB_13000bfe8:
        if (puVar2 != (undefined8 *)0x0) {
          *puVar2 = uVar15;
        }
        return 0xffffffffffffffff;
      }
      if ((int)param_3[1] != 3) {
        uVar15 = 2;
        goto LAB_13000bfe8;
      }
      uVar11 = *(ushort *)(param_1 + 0xb8);
      if (*piVar4 == 0) {
        uVar11 = uVar11 & 0xfffe;
      }
      else {
        uVar11 = uVar11 | 1;
      }
      *(ushort *)(param_1 + 0xb8) = uVar11;
    }
    if ((char)lVar1 != '\0') {
      local_60 = (ulonglong)*(ushort *)(param_1 + 0xb8);
      netnode_supset(*(undefined8 *)(param_1 + 0x78),0xffffffffffffffff,&local_60,8);
    }
    goto LAB_13000c16c;
  case 10:
    iVar12 = FUN_1300014a0(param_1,*param_3);
    uVar16 = (ulonglong)iVar12;
    break;
  case 0xb:
    uVar15 = FUN_130008010(param_1,(longlong *)*param_3);
    uVar16 = 0xffffffffffffffff;
    if ((int)uVar15 != 0) {
      uVar16 = 1;
    }
    break;
  case 0xc:
    FUN_13000a1d0((longlong *)*param_3);
    goto LAB_13000c16c;
  case 0xd:
    FUN_13000a0f0(param_1,(longlong *)*param_3,&IMAGE_DOS_HEADER_130000000,param_4);
    goto LAB_13000c16c;
  case 0xe:
    FUN_13000a1f0(param_1,(longlong *)*param_3,param_3[1],param_4);
    goto LAB_13000c16c;
  case 0x11:
    thunk_FUN_13000a3c0((longlong *)*param_3);
    goto LAB_13000c16c;
  case 0x12:
    FUN_13000a7f0((longlong *)*param_3);
    goto LAB_13000c16c;
  case 0x13:
    uVar16 = thunk_FUN_13000a8e0((longlong *)*param_3,(char *)param_3[1],&IMAGE_DOS_HEADER_130000000
                                 ,param_4);
    uVar16 = (uVar16 & 0xff) * 2 - 1;
    break;
  case 0x14:
    FUN_130009f50(param_1,(longlong *)*param_3,(char)param_3[1]);
    goto LAB_13000c16c;
  case 0x24:
    if (*(short *)(*param_3 + 0x18) == 0x77) {
      uVar16 = 100;
    }
    break;
  case 0x26:
    if (*(short *)(*param_3 + 0x18) != 0x74) {
      return 0;
    }
    if (*(char *)(*param_3 + 0x29) != '\a') {
      uVar16 = 2;
    }
    return uVar16;
  case 0x28:
    uVar16 = FUN_130008890(*param_3,param_3[1]);
    uVar16 = (uVar16 & 0xff) * 2 - 1;
    break;
  case 0x2b:
    uVar9 = FUN_130008840(*param_3);
    uVar16 = (ulonglong)(int)CONCAT71(extraout_var,uVar9);
    break;
  case 0x2e:
    puVar3 = (undefined4 *)*param_3;
    uVar15 = FUN_1300076d0(param_3[1],param_3[2]);
    *puVar3 = (int)uVar15;
    goto LAB_13000c16c;
  case 0x2f:
    bVar8 = FUN_130007f40(*param_3);
    uVar16 = (ulonglong)bVar8 * 2 - 1;
    break;
  case 0x3b:
    FUN_130005b70(param_1,(undefined8 *)*param_3);
LAB_13000c16c:
    uVar16 = 1;
    break;
  case 0x4b:
    puVar18 = (ushort *)*param_3;
    sVar20 = (short)param_3[2];
    if (sVar20 == 5) {
      local_58 = *puVar18;
      local_56 = *(ulonglong *)(puVar18 + 2);
      if ((local_58 & 0xff7f) == 0xff7f) {
        local_56 = local_56 | 0x80;
      }
      puVar18 = &local_58;
      sVar20 = 4;
    }
    else if (sVar20 == 0xd) {
      sVar20 = 0xc;
    }
    iVar12 = ieee_realcvt(puVar18,param_3[1],sVar20);
    if ((iVar12 == 1) && (sVar20 == 0xc)) {
      *(undefined8 *)(puVar18 + 2) = *(undefined8 *)(puVar18 + 1);
      puVar18[1] = 0;
    }
    uVar16 = (ulonglong)iVar12;
    break;
  case 0x56:
    lVar1 = *(longlong *)(param_1 + 0x10);
    lVar13 = getinf_buf(1,local_48,0x10);
    if (lVar13 == 0) {
      local_48[0] = '\0';
    }
    local_78 = (char *)0x0;
    local_70 = 0;
    local_68 = 0;
    _Size = strlen(local_48);
    lVar13 = _Size + 1;
    pcVar14 = (char *)0x0;
    if (lVar13 != 0) {
      pcVar14 = (char *)qvector_reserve(&local_78,0,lVar13,1);
      local_78 = pcVar14;
    }
    local_70 = lVar13;
    memmove(pcVar14,local_48,_Size);
    lVar7 = local_70;
    pcVar6 = local_78;
    local_78[_Size] = '\0';
    lVar13 = 0;
    puVar2 = *(undefined8 **)(lVar1 + 0x18);
    pcVar14 = (char *)*puVar2;
    while( true ) {
      if (pcVar14 == (char *)0x0) {
        if (*under_debugger_exref == (code)0x0) {
                    /* WARNING: Subroutine does not return */
          interr(0x2860);
        }
        pcVar5 = (code *)swi(3);
        uVar16 = (*pcVar5)();
        return uVar16;
      }
      if (*pcVar14 == '-') {
        pcVar14 = pcVar14 + 1;
      }
      _Str1 = "";
      if (lVar7 != 0) {
        _Str1 = pcVar6;
      }
      iVar12 = strcmp(_Str1,pcVar14);
      if (iVar12 == 0) break;
      lVar13 = lVar13 + 1;
      pcVar14 = (char *)puVar2[lVar13];
    }
    if (pcVar6 != (char *)0x0) {
      local_70 = 0;
      qfree(pcVar6);
    }
    *(int *)(param_1 + 0xbc) = (int)lVar13;
  case 5:
    uVar10 = netnode_altval(*(undefined8 *)(param_1 + 0x78),0xffffffffffffffff,0x41);
    *(undefined2 *)(param_1 + 0xb8) = uVar10;
    uVar15 = get_name_ea(0xffffffffffffffff,"A5BASE");
    *(undefined8 *)(param_1 + 0xc0) = uVar15;
    uVar15 = get_name_ea(0xffffffffffffffff,"A4BASE");
    *(undefined8 *)(param_1 + 200) = uVar15;
    return 0;
  case 0x5e:
    FUN_13000c590((undefined **)*param_3);
    uVar16 = 0;
    break;
  case 0x5f:
    netnode_check(param_1 + 0x78,"$ mc68k",0,1);
    netnode_check(param_1 + 0x80,"$ frame pointers",0,1);
    uVar16 = 0;
    break;
  case 0x60:
    if ((*(int *)(*(longlong *)((longlong)ThreadLocalStoragePointer + (ulonglong)_tls_index * 8) + 4
                 ) < DAT_130016268) && (FUN_13000ce74(&DAT_130016268), DAT_130016268 == -1)) {
      _DAT_130016238 = *(undefined8 *)(param_1 + 0x78);
      _DAT_130016240 = 0x241;
      _DAT_130016248 = 0xffffffffffffffff;
      _DAT_130016250 = *(undefined8 *)(param_1 + 0x80);
      _DAT_130016258 = 0x241;
      _DAT_130016260 = 0;
      _Init_thread_footer(&DAT_130016268);
    }
    iVar12 = cvt64_node_supval_for_event(param_3,&DAT_130016238,2);
    uVar16 = (ulonglong)iVar12;
  }
  return uVar16;
}

