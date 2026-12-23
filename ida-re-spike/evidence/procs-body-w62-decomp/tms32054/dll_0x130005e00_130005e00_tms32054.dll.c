// requested: 0x130005e00
// resolved: FUN_130005e00 @ 130005e00


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

longlong FUN_130005e00(longlong param_1,longlong param_2,longlong *param_3,undefined1 *param_4)

{
  undefined1 uVar1;
  undefined4 uVar2;
  undefined4 *puVar3;
  int *piVar4;
  char cVar5;
  byte bVar6;
  ushort uVar7;
  undefined2 uVar8;
  int iVar9;
  ulonglong *puVar10;
  longlong lVar11;
  undefined6 extraout_var;
  ulonglong uVar12;
  undefined8 uVar13;
  undefined6 extraout_var_00;
  longlong lVar14;
  ushort uVar15;
  char *pcVar16;
  undefined8 *puVar17;
  int iVar18;
  undefined *puVar19;
  undefined1 auStack_218 [32];
  longlong local_1f8;
  undefined8 local_1e8;
  ulonglong *local_1e0;
  char *local_1d8;
  longlong local_1d0;
  undefined8 local_1c8;
  undefined8 local_1b8 [46];
  ulonglong local_48;
  
  local_48 = DAT_13000e0c0 ^ (ulonglong)auStack_218;
  iVar9 = 0;
  if (0xbba < param_2) goto switchD_130005e71_caseD_3;
  if (param_2 == 0xbba) {
    local_1e0 = (ulonglong *)*param_3;
    *(ulonglong **)(param_1 + 0xe0) = local_1e0;
    local_1f8 = CONCAT44(local_1f8._4_4_,0x41);
    netnode_supset(*(undefined8 *)(param_1 + 0x78),0,&local_1e0,8);
    goto switchD_130005e71_caseD_3;
  }
  switch(param_2) {
  case 0:
    netnode_check(param_1 + 0x78,"$ tms320c54",0,1);
    setinf_flag(3,0x20,1);
    setinf_flag(3,0x40,1);
    uVar13 = netnode_altval(*(undefined8 *)(param_1 + 0x78),0,0x41);
    *(undefined8 *)(param_1 + 0xe0) = uVar13;
    goto switchD_130005e71_caseD_3;
  case 1:
    FUN_130005a60((longlong *)(param_1 + 0xa0));
    clr_module_data(DAT_13000e140);
    goto switchD_130005e71_caseD_3;
  case 2:
    cVar5 = (&DAT_13000b0b8)[(int)*param_3];
    *(char *)(param_1 + 0xea) = cVar5;
    if (cVar5 != '\0') {
                    /* WARNING: Subroutine does not return */
      FUN_130002e20("interr: setprc",param_2,&IMAGE_DOS_HEADER_130000000,param_4);
    }
  default:
    goto switchD_130005e71_caseD_3;
  case 4:
    read_ioports(param_1 + 0xa0,param_1 + 0x88,"tms320c54.cfg");
    puVar19 = &DAT_13000a904;
    if (*(longlong *)(param_1 + 0x90) != 0) {
      puVar19 = *(undefined **)(param_1 + 0x88);
    }
    local_1f8 = CONCAT44(local_1f8._4_4_,0x53);
    netnode_supset(*(undefined8 *)(param_1 + 0x78),0xffffffffffffffff,puVar19);
    FUN_130006da0(param_1);
    FUN_130006d60(param_1);
    setinf_flag(3,0x40,0);
    puVar10 = (ulonglong *)get_first_seg();
    if (puVar10 != (ulonglong *)0x0) {
      local_1e0 = puVar10;
      FUN_130003360(local_1b8);
      if (*(longlong *)(param_1 + 0xa8) != 0) {
        lVar14 = 0;
        iVar9 = 0;
        do {
          uVar13 = FUN_130003530(param_1,(longlong)local_1b8,
                                 *(ulonglong *)(*(longlong *)(param_1 + 0xa0) + lVar14),'\0');
          local_1e8 = uVar13;
          lVar11 = getseg(uVar13);
          if ((lVar11 != 0) && (*(char *)(lVar11 + 0xb8) == '\f')) {
            create_data(uVar13,0,1);
            puVar19 = &DAT_13000a904;
            if (*(longlong *)(*(longlong *)(param_1 + 0xa0) + 0x10 + lVar14) != 0) {
              puVar19 = *(undefined **)(*(longlong *)(param_1 + 0xa0) + 8 + lVar14);
            }
            cVar5 = set_name(local_1e8,puVar19,0x1101);
            if (cVar5 == '\0') {
              set_cmt(local_1e8,puVar19,0);
            }
          }
          iVar9 = iVar9 + 1;
          lVar14 = lVar14 + 0x58;
        } while ((ulonglong)(longlong)iVar9 < *(ulonglong *)(param_1 + 0xa8));
        puVar10 = local_1e0;
      }
      do {
        iVar9 = 0;
        local_1d8 = (char *)0x0;
        local_1d0 = 0;
        local_1c8 = 0;
        get_segm_class(&local_1d8,puVar10);
        iVar18 = 0x2d;
        do {
          set_default_sreg_value(puVar10,iVar18,0xffffffffffffffff);
          iVar18 = iVar18 + 1;
        } while (iVar18 < 0x32);
        pcVar16 = "";
        if (local_1d0 != 0) {
          pcVar16 = local_1d8;
        }
        iVar18 = strcmp(pcVar16,"CODE");
        if (iVar18 == 0) {
          set_default_sreg_value(puVar10,0x2d,*puVar10 >> 0x10);
        }
        puVar10 = (ulonglong *)get_next_seg(*puVar10);
        if (local_1d8 != (char *)0x0) {
          local_1d0 = 0;
          qfree();
        }
      } while (puVar10 != (ulonglong *)0x0);
    }
    goto switchD_130005e71_caseD_3;
  case 5:
    local_1d8 = (char *)0x0;
    local_1d0 = 0;
    local_1c8 = 0;
    lVar14 = netnode_qsupstr(**(undefined8 **)(param_1 + 0xd8),&local_1d8,0,0x53);
    if (-1 < lVar14) {
      pcVar16 = "";
      if (local_1d0 != 0) {
        pcVar16 = local_1d8;
      }
      local_1f8 = CONCAT44(local_1f8._4_4_,0x53);
      netnode_supset(**(undefined8 **)(param_1 + 0xd8),0xffffffffffffffff,pcVar16,0);
      netnode_supdel(**(undefined8 **)(param_1 + 0xd8),0,0x53);
    }
    if (local_1d8 != (char *)0x0) {
      local_1d0 = 0;
      qfree();
    }
  case 0x56:
    FUN_130005bc0(param_1);
    goto switchD_130005e71_caseD_3;
  case 6:
    setinf_flag(3,0x40,0x130000001);
    goto switchD_130005e71_caseD_3;
  case 7:
    setinf_flag(3,0x40,0);
    goto switchD_130005e71_caseD_3;
  case 8:
    pcVar16 = (char *)*param_3;
    lVar14 = param_3[1];
    piVar4 = (int *)param_3[2];
    puVar17 = (undefined8 *)param_3[3];
    lVar11 = param_3[4];
    if (pcVar16 == (char *)0x0) {
      local_1f8 = param_1 + 0xe0;
      FUN_130005860("HELP\nTMS320C54 specific options\n\n Use I/O definitions\n\n       If this option is on, IDA will use I/O definitions\n       from the configuration file into a macro instruction.\n\n Detect memory mapped registers\n\n       If this option is on, IDA will replace addresses\n       by an equivalent memory mapped register.\n\n Device name\n\n       Choose the exact device name for the processor.\n       If you don\'t see the name you want, you can add\n       a section about it to the tms320c54.cfg file\n\n Data segment address\n\n       The data segment linear address.\n\nENDHELP\nTMS320C54 specific options\n%*\n <Use ~I~/O definitions:C>\n <Detect memory mapped ~r~egisters:C>>\n\n <~C~hoose device name:B:0:::>\n\n <~D~ata segment address:N::18::>\n\n"
                    ,param_1,param_1 + 0xe8,FUN_130005960);
      goto LAB_1300064b0;
    }
    iVar9 = strcmp(pcVar16,"TMS320C54_DSEG");
    if (iVar9 == 0) {
      if ((int)lVar14 == 2) {
        *(undefined8 *)(param_1 + 0xe0) = *(undefined8 *)piVar4;
        uVar13 = 2;
      }
      else {
        uVar13 = 2;
      }
    }
    else if ((int)lVar14 == 3) {
      iVar9 = strcmp(pcVar16,"TMS320C54_IO");
      if (iVar9 == 0) {
        uVar7 = *(ushort *)(param_1 + 0xe8);
        uVar15 = uVar7 | 1;
        if (*piVar4 == 0) {
          uVar15 = uVar7 & 0xfffe;
        }
        *(ushort *)(param_1 + 0xe8) = uVar15;
LAB_1300064b0:
        if ((char)lVar11 != '\0') {
          local_1e0 = (ulonglong *)(ulonglong)*(ushort *)(param_1 + 0xe8);
          local_1f8._0_4_ = 0x41;
          netnode_supset(*(undefined8 *)(param_1 + 0x78),0xffffffffffffffff,&local_1e0,8);
          local_1e0 = *(ulonglong **)(param_1 + 0xe0);
          local_1f8 = CONCAT44(local_1f8._4_4_,0x41);
          netnode_supset(*(undefined8 *)(param_1 + 0x78),0,&local_1e0,8);
        }
        return 1;
      }
      iVar9 = strcmp(pcVar16,"TMS320C54_MMR");
      if (iVar9 == 0) {
        uVar7 = *(ushort *)(param_1 + 0xe8);
        if (*piVar4 == 0) {
          uVar7 = uVar7 & 0xfffd;
        }
        else {
          uVar7 = uVar7 | 2;
        }
        *(ushort *)(param_1 + 0xe8) = uVar7;
        goto LAB_1300064b0;
      }
      uVar13 = 1;
    }
    else {
      uVar13 = 2;
    }
    if (puVar17 != (undefined8 *)0x0) {
      *puVar17 = uVar13;
    }
    lVar14 = -1;
    break;
  case 10:
    uVar8 = FUN_130001010(param_1,*param_3,&IMAGE_DOS_HEADER_130000000,param_4);
    lVar14 = (longlong)(int)CONCAT62(extraout_var,uVar8);
    break;
  case 0xb:
    uVar13 = FUN_130003880(param_1,(longlong *)*param_3);
    lVar14 = -1;
    if ((int)uVar13 != 0) {
      lVar14 = 1;
    }
    break;
  case 0xc:
    FUN_1300046d0((longlong *)*param_3);
    lVar14 = 1;
    break;
  case 0xd:
    FUN_1300043e0(param_1,(longlong *)*param_3);
    lVar14 = 1;
    break;
  case 0xe:
    FUN_130005240(param_1,(longlong *)*param_3,param_3[1]);
    lVar14 = 1;
    break;
  case 0xf:
    _guard_check_icall();
    lVar14 = 1;
    break;
  case 0x10:
    FUN_130004210(param_1,(longlong *)*param_3,&IMAGE_DOS_HEADER_130000000,param_4);
    lVar14 = 1;
    break;
  case 0x11:
    thunk_FUN_130004b50((longlong *)*param_3,param_2,&IMAGE_DOS_HEADER_130000000,param_4);
    lVar14 = 1;
    break;
  case 0x13:
    uVar12 = thunk_FUN_130004d60((longlong *)*param_3,(undefined1 *)param_3[1],
                                 &IMAGE_DOS_HEADER_130000000,param_4);
    lVar14 = (uVar12 & 0xff) * 2 + -1;
    break;
  case 0x20:
    if (((int)param_3[1] == 0) ||
       (lVar14 = get_wide_byte(*(undefined8 *)(*param_3 + 0x10)), lVar14 != 0)) {
      iVar9 = 1;
    }
    else {
      iVar9 = -1;
    }
    goto switchD_130005e71_caseD_3;
  case 0x25:
    bVar6 = FUN_130004080(*param_3);
    lVar14 = (ulonglong)bVar6 * 2 + -1;
    break;
  case 0x2b:
    uVar8 = FUN_130004120(*param_3);
    lVar14 = (longlong)(int)CONCAT62(extraout_var_00,uVar8);
    break;
  case 0x3b:
    FUN_1300035a0(param_1,(ulonglong *)*param_3);
    lVar14 = 1;
    break;
  case 0x3c:
    puVar3 = (undefined4 *)*param_3;
    uVar13 = FUN_1300040d0();
    *puVar3 = (int)uVar13;
    lVar14 = 1;
    break;
  case 0x4b:
    puVar17 = (undefined8 *)*param_3;
    if ((short)param_3[2] == 1) {
      uVar2 = *(undefined4 *)puVar17;
      local_1e8._1_1_ = (undefined1)((uint)uVar2 >> 8);
      local_1e8._0_2_ = CONCAT11((char)uVar2,local_1e8._1_1_);
      local_1e8._2_1_ = (undefined1)((uint)uVar2 >> 0x10);
      uVar1 = local_1e8._2_1_;
      local_1e8._3_1_ = (undefined1)((uint)uVar2 >> 0x18);
      local_1e8._0_3_ = CONCAT12(local_1e8._3_1_,(undefined2)local_1e8);
      local_1e8._0_4_ = CONCAT13(uVar1,(undefined3)local_1e8);
      puVar17 = &local_1e8;
    }
    else if ((short)param_3[2] == 9) {
      iVar9 = ieee_realcvt(puVar17,param_3[1]);
      uVar1 = *(undefined1 *)puVar17;
      *(undefined1 *)puVar17 = *(undefined1 *)((longlong)puVar17 + 1);
      *(undefined1 *)((longlong)puVar17 + 1) = uVar1;
      uVar1 = *(undefined1 *)((longlong)puVar17 + 2);
      *(undefined1 *)((longlong)puVar17 + 2) = *(undefined1 *)((longlong)puVar17 + 3);
      *(undefined1 *)((longlong)puVar17 + 3) = uVar1;
      return (longlong)iVar9;
    }
    iVar9 = ieee_realcvt(puVar17,param_3[1]);
    lVar14 = (longlong)iVar9;
    break;
  case 0x5e:
    FUN_130007140(*param_3);
    goto switchD_130005e71_caseD_3;
  case 0x5f:
    netnode_check(param_1 + 0x78,"$ tms320c54",0,1);
switchD_130005e71_caseD_3:
    lVar14 = (longlong)iVar9;
    break;
  case 0x60:
    if ((*(int *)(*(longlong *)((longlong)ThreadLocalStoragePointer + (ulonglong)_tls_index * 8) + 4
                 ) < DAT_13000e198) && (FUN_1300076b0(&DAT_13000e198), DAT_13000e198 == -1)) {
      _DAT_13000e150 = *(undefined8 *)(param_1 + 0x78);
      _DAT_13000e158 = 0x53;
      _DAT_13000e160 = 0xffffffffffffffff;
      _DAT_13000e168 = *(undefined8 *)(param_1 + 0x78);
      _DAT_13000e170 = 0x241;
      _DAT_13000e178 = 0xffffffffffffffff;
      _DAT_13000e180 = *(undefined8 *)(param_1 + 0x78);
      _DAT_13000e188 = 0x241;
      _DAT_13000e190 = 0;
      _Init_thread_footer(&DAT_13000e198);
    }
    iVar9 = cvt64_node_supval_for_event(param_3,&DAT_13000e150,3);
    lVar14 = (longlong)iVar9;
    break;
  case 99:
    FUN_130004460(param_1,(longlong *)*param_3,param_3[1],param_3[2]);
    lVar14 = 1;
  }
  return lVar14;
}

