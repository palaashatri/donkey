// requested: 0x130006110
// resolved: FUN_130006110 @ 130006110


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

ulonglong FUN_130006110(longlong param_1,longlong param_2,uint *param_3,undefined1 *param_4)

{
  longlong *plVar1;
  uint uVar2;
  code *pcVar3;
  char *pcVar4;
  longlong lVar5;
  byte bVar6;
  char cVar7;
  undefined2 uVar8;
  undefined4 uVar9;
  int iVar10;
  longlong lVar11;
  size_t sVar12;
  char *pcVar13;
  longlong lVar14;
  undefined8 uVar15;
  undefined6 extraout_var;
  undefined6 extraout_var_00;
  ulonglong uVar16;
  undefined8 *puVar17;
  char *_Str1;
  undefined1 *puVar18;
  ulonglong *puVar19;
  undefined ***pppuVar20;
  undefined *puVar21;
  undefined ***pppuVar22;
  undefined1 auStackY_1b8 [32];
  char *local_188;
  longlong local_180;
  undefined8 local_178;
  undefined **local_168;
  longlong *local_160;
  undefined1 local_158 [272];
  ulonglong local_48;
  
  local_48 = DAT_13000f0c0 ^ (ulonglong)auStackY_1b8;
  if (1000 < param_2) {
    if (param_2 != 0x3e9) {
      if (param_2 == 0x3ef) {
        uVar16 = FUN_130003e90(param_1,*(longlong *)param_3,*(undefined8 *)(param_3 + 2),param_3[4],
                               *(undefined **)(param_3 + 8),*(undefined8 *)(param_3 + 10));
        return uVar16 & 0xff;
      }
      if (param_2 != 3000) {
        return 0;
      }
      puVar17 = (undefined8 *)getseg(*(undefined8 *)param_3);
      if (puVar17 == (undefined8 *)0x0) {
        return 0;
      }
      split_sreg_range(*puVar17,0x26,1,2);
      return 0;
    }
    puVar19 = *(ulonglong **)param_3;
    uVar16 = FUN_130003a40(param_1,*(longlong *)(param_3 + 2));
LAB_130006881:
    *puVar19 = uVar16;
    goto LAB_130006884;
  }
  if (param_2 == 1000) {
    puVar19 = *(ulonglong **)param_3;
    uVar16 = FUN_130004100(param_1,*(undefined8 *)(param_3 + 2),*(undefined **)(param_3 + 6),
                           *(undefined8 *)(param_3 + 8));
    goto LAB_130006881;
  }
  switch(param_2) {
  case 0:
    hook_event_listener(3,param_1 + 0xe0,&LPH,0);
    netnode_check(param_1 + 0x78,"$ mc6812",0,1);
    setinf_flag(3,0x20,1);
    uVar9 = register_custom_data_type(param_1 + 0x100);
    *(undefined4 *)(param_1 + 0x150) = uVar9;
    uVar9 = register_custom_data_format(&DAT_13000c720);
    *(undefined4 *)(param_1 + 0x154) = uVar9;
    attach_custom_data_format(*(undefined4 *)(param_1 + 0x150),uVar9);
    uVar16 = 0;
    break;
  case 1:
    if (*(int *)(param_1 + 0x150) != -1) {
      unregister_custom_data_type();
    }
    if (*(int *)(param_1 + 0x154) != -1) {
      unregister_custom_data_format();
    }
    unhook_event_listener(3,param_1 + 0xe0);
    clr_module_data(DAT_13000f140);
    uVar16 = 0;
    break;
  case 2:
    uVar2 = *param_3;
    *(uint *)(param_1 + 0xf8) = uVar2;
    uVar9 = 0x22;
    if (uVar2 == 2) {
      uVar9 = 0x27;
    }
    *(undefined4 *)(*(longlong *)(param_1 + 0x10) + 0x48) = uVar9;
    uVar16 = 0;
    break;
  case 3:
    uVar2 = *param_3;
    if ((int)uVar2 < 0) {
      return 0;
    }
    if (uVar2 < 3) {
      *(undefined **)(param_1 + 0x130) = (&PTR_DAT_13000c6f8)[(int)uVar2];
      return 0;
    }
    return 0;
  case 4:
    plVar1 = (longlong *)(param_1 + 0x80);
    (**(code **)(*plVar1 + 0x48))(plVar1,local_158,0x104);
    local_168 = &PTR_FUN_13000ca20;
    pppuVar22 = &local_168;
    puVar18 = local_158;
    local_160 = plVar1;
    cVar7 = choose_ioport_device2(param_1 + 0x88);
    if (cVar7 != '\0') {
      pppuVar20 = (undefined ***)&DAT_13000be11;
      if (*(longlong *)(param_1 + 0x90) == 0) {
        pcVar13 = "";
LAB_1300062ad:
        sVar12 = strlen(pcVar13);
        if (sVar12 == 0) {
          *(undefined8 *)(param_1 + 0x90) = 0;
        }
        else {
          FUN_130005e70((longlong *)(param_1 + 0x88),pcVar13,sVar12);
        }
        if (*(longlong *)(param_1 + 0x90) != 0) {
          pppuVar20 = *(undefined ****)(param_1 + 0x88);
        }
        param_4 = (undefined1 *)0x0;
        netnode_supset(**(undefined8 **)(param_1 + 0xd8),0xffffffffffffffff);
        FUN_130005cb0(plVar1,7);
        pppuVar22 = pppuVar20;
      }
      else {
        pcVar13 = *(char **)(param_1 + 0x88);
        if (pcVar13 != (char *)0x0) goto LAB_1300062ad;
      }
      puVar18 = (undefined1 *)0xffffffffffffffff;
      setinf(0x10);
    }
    if (*(int *)(param_1 + 0xf8) == 2) {
      FUN_130006000(&DAT_13000c790,puVar18,pppuVar22,param_4);
    }
    uVar16 = 0;
    break;
  case 5:
    goto switchD_13000617b_caseD_5;
  default:
    return 0;
  case 8:
    if (*(longlong *)param_3 != 0) {
      if (*(undefined8 **)(param_3 + 6) != (undefined8 *)0x0) {
        **(undefined8 **)(param_3 + 6) = 1;
      }
      return 0xffffffffffffffff;
    }
    plVar1 = (longlong *)(param_1 + 0x80);
    (**(code **)(*plVar1 + 0x48))(plVar1,local_158,0x104);
    local_168 = &PTR_FUN_13000ca20;
    local_160 = plVar1;
    cVar7 = choose_ioport_device2(param_1 + 0x88,local_158,&local_168);
    if (cVar7 != '\0') {
      puVar21 = &DAT_13000be11;
      if (*(longlong *)(param_1 + 0x90) == 0) {
        pcVar13 = "";
      }
      else {
        pcVar13 = *(char **)(param_1 + 0x88);
        if (pcVar13 == (char *)0x0) goto LAB_130006884;
      }
      sVar12 = strlen(pcVar13);
      if (sVar12 == 0) {
        *(undefined8 *)(param_1 + 0x90) = 0;
      }
      else {
        FUN_130005e70((longlong *)(param_1 + 0x88),pcVar13,sVar12);
      }
      if (*(longlong *)(param_1 + 0x90) != 0) {
        puVar21 = *(undefined **)(param_1 + 0x88);
      }
      netnode_supset(**(undefined8 **)(param_1 + 0xd8),0xffffffffffffffff,puVar21,0);
      FUN_130005cb0(plVar1,5);
    }
    goto LAB_130006884;
  case 10:
    uVar8 = FUN_130001960(param_1,*(longlong *)param_3);
    uVar16 = (ulonglong)(int)CONCAT62(extraout_var,uVar8);
    break;
  case 0xb:
    uVar15 = FUN_130003bb0(param_1,*(longlong **)param_3);
    uVar16 = 0xffffffffffffffff;
    if ((int)uVar15 != 0) {
      uVar16 = 1;
    }
    break;
  case 0xc:
    FUN_1300049b0(param_1,*(longlong **)param_3);
    goto LAB_130006884;
  case 0xd:
    FUN_1300048d0(param_1,*(longlong **)param_3);
    goto LAB_130006884;
  case 0xe:
    FUN_130004a10(param_1,*(longlong **)param_3,*(longlong *)(param_3 + 2));
    goto LAB_130006884;
  case 0xf:
    _guard_check_icall();
    goto LAB_130006884;
  case 0x10:
    FUN_130004710(param_1,*(longlong **)param_3,&IMAGE_DOS_HEADER_130000000,param_4);
    goto LAB_130006884;
  case 0x11:
    thunk_FUN_130004eb0(*(longlong **)param_3);
LAB_130006884:
    uVar16 = 1;
    break;
  case 0x13:
    uVar16 = thunk_FUN_130005180(*(longlong **)param_3,*(undefined1 **)(param_3 + 2));
    uVar16 = (uVar16 & 0xff) * 2 - 1;
    break;
  case 0x19:
    lVar14 = *(longlong *)param_3;
    *(undefined8 *)
     (lVar14 + 0x38 + (longlong)(0x26 - *(int *)(*(longlong *)(param_1 + 0x10) + 0x44)) * 8) = 0;
    *(undefined8 *)
     (lVar14 + 0x38 + (longlong)(0x27 - *(int *)(*(longlong *)(param_1 + 0x10) + 0x44)) * 8) = 0;
    *(undefined8 *)
     (lVar14 + 0x38 + (longlong)(0x20 - *(int *)(*(longlong *)(param_1 + 0x10) + 0x44)) * 8) = 0;
    *(undefined8 *)
     (lVar14 + 0x38 + (longlong)(0x23 - *(int *)(*(longlong *)(param_1 + 0x10) + 0x44)) * 8) = 0;
    *(undefined8 *)
     (lVar14 + 0x38 + (longlong)(0x24 - *(int *)(*(longlong *)(param_1 + 0x10) + 0x44)) * 8) = 0;
    *(undefined8 *)
     (lVar14 + 0x38 + (longlong)(0x25 - *(int *)(*(longlong *)(param_1 + 0x10) + 0x44)) * 8) = 0;
    uVar16 = 0;
    break;
  case 0x20:
    uVar15 = FUN_1300039d0(*(longlong *)param_3);
    uVar16 = 0xffffffffffffffff;
    if ((int)uVar15 == 1) {
      uVar16 = 1;
    }
    break;
  case 0x24:
    uVar15 = FUN_130003a30();
    uVar16 = (ulonglong)(int)uVar15;
    break;
  case 0x2b:
    uVar8 = FUN_1300045c0(*(undefined8 *)param_3);
    uVar16 = (ulonglong)(int)CONCAT62(extraout_var_00,uVar8);
    break;
  case 0x37:
    uVar15 = FUN_1300039c0(*(undefined8 *)param_3,*(undefined8 **)(param_3 + 2));
    uVar16 = (ulonglong)(int)uVar15;
    break;
  case 0x51:
    uVar16 = FUN_130003190(*(longlong **)param_3,*(longlong *)(param_3 + 2));
    uVar16 = uVar16 & 0xff;
    break;
  case 0x56:
    lVar14 = *(longlong *)(param_1 + 0x10);
    lVar11 = getinf_buf(1,&local_168,0x10);
    if (lVar11 == 0) {
      local_168 = (undefined **)((ulonglong)local_168 & 0xffffffffffffff00);
    }
    local_188 = (char *)0x0;
    local_180 = 0;
    local_178 = 0;
    sVar12 = strlen((char *)&local_168);
    lVar11 = sVar12 + 1;
    pcVar13 = (char *)0x0;
    if (lVar11 != 0) {
      pcVar13 = (char *)qvector_reserve(&local_188,0,lVar11,1);
      local_188 = pcVar13;
    }
    local_180 = lVar11;
    memmove(pcVar13,&local_168,sVar12);
    lVar5 = local_180;
    pcVar4 = local_188;
    local_188[sVar12] = '\0';
    lVar11 = 0;
    puVar17 = *(undefined8 **)(lVar14 + 0x18);
    pcVar13 = (char *)*puVar17;
    while( true ) {
      if (pcVar13 == (char *)0x0) {
        if (*under_debugger_exref == (code)0x0) {
                    /* WARNING: Subroutine does not return */
          interr(0x2860);
        }
        pcVar3 = (code *)swi(3);
        uVar16 = (*pcVar3)();
        return uVar16;
      }
      if (*pcVar13 == '-') {
        pcVar13 = pcVar13 + 1;
      }
      _Str1 = "";
      if (lVar5 != 0) {
        _Str1 = pcVar4;
      }
      iVar10 = strcmp(_Str1,pcVar13);
      if (iVar10 == 0) break;
      lVar11 = lVar11 + 1;
      pcVar13 = (char *)puVar17[lVar11];
    }
    if (pcVar4 != (char *)0x0) {
      local_180 = 0;
      qfree(pcVar4);
    }
    *(int *)(param_1 + 0xf8) = (int)lVar11;
    uVar9 = 0x22;
    if ((int)lVar11 == 2) {
      uVar9 = 0x27;
    }
    *(undefined4 *)(*(longlong *)(param_1 + 0x10) + 0x48) = uVar9;
    bVar6 = getinf(8);
    *(undefined **)(param_1 + 0x130) = (&PTR_DAT_13000c6f8)[bVar6];
    goto switchD_13000617b_caseD_5;
  case 0x5e:
    FUN_130007360(*(undefined8 *)param_3);
    uVar16 = 0;
    break;
  case 0x5f:
    netnode_check(param_1 + 0x78,"$ mc6812",0,1);
    uVar16 = 0;
    break;
  case 0x60:
    if ((*(int *)(*(longlong *)((longlong)ThreadLocalStoragePointer + (ulonglong)_tls_index * 8) + 4
                 ) < DAT_13000f160) && (FUN_130007920(&DAT_13000f160), DAT_13000f160 == -1)) {
      _DAT_13000f148 = *(undefined8 *)(param_1 + 0x78);
      _DAT_13000f150 = 0x53;
      _DAT_13000f158 = 0xffffffffffffffff;
      _Init_thread_footer(&DAT_13000f160);
    }
    iVar10 = cvt64_node_supval_for_event(param_3,&DAT_13000f148,1);
    uVar16 = (ulonglong)iVar10;
  }
  return uVar16;
switchD_13000617b_caseD_5:
  lVar14 = netnode_qsupstr(**(undefined8 **)(param_1 + 0xd8),param_1 + 0x88,0xffffffffffffffff,0x53)
  ;
  if (lVar14 < 1) {
    return 0;
  }
  FUN_130005cb0((longlong *)(param_1 + 0x80),0);
  return 0;
}

