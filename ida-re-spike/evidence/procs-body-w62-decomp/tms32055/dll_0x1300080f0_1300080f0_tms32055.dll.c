// requested: 0x1300080f0
// resolved: FUN_1300080f0 @ 1300080f0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

longlong FUN_1300080f0(ulonglong param_1,ulonglong param_2,longlong *param_3,undefined *param_4)

{
  char cVar1;
  char *_Str1;
  int *piVar2;
  undefined8 *puVar3;
  byte bVar4;
  ushort uVar5;
  undefined2 uVar6;
  int iVar7;
  undefined6 extraout_var;
  undefined8 uVar8;
  ulonglong uVar9;
  longlong lVar10;
  undefined6 extraout_var_00;
  ushort uVar11;
  ulonglong uVar12;
  uint uVar13;
  undefined *puVar14;
  undefined8 uVar15;
  ulonglong local_res10;
  undefined *local_38;
  longlong local_30;
  undefined8 local_28;
  
  if (99 < param_2) goto switchD_13000812d_caseD_3;
  uVar13 = (&switchD_13000812d::switchdataD_13000861c)
           [(&switchD_13000812d::switchdataD_130008684)[param_2]];
  switch(param_2) {
  case 0:
    netnode_check(param_1 + 0x78,"$ tms320c54",0,1);
    setinf_flag(3,0x20,1);
    goto switchD_13000812d_caseD_3;
  case 1:
    FUN_130007d40((longlong *)(param_1 + 0xa0));
    clr_module_data(DAT_13002b140);
    goto switchD_13000812d_caseD_3;
  case 2:
    cVar1 = (&DAT_130028548)[(int)*param_3];
    *(char *)(param_1 + 0x102) = cVar1;
    if (cVar1 != '\0') {
                    /* WARNING: Subroutine does not return */
      FUN_130003de0("interr: setprc",IMAGE_DOS_HEADER_130000000.e_magic + uVar13,param_3,param_4);
    }
  default:
    goto switchD_13000812d_caseD_3;
  case 4:
    read_ioports(param_1 + 0xa0,param_1 + 0x88,"tms320c55.cfg");
    puVar14 = &DAT_130027a9e;
    if (*(longlong *)(param_1 + 0x90) != 0) {
      puVar14 = *(undefined **)(param_1 + 0x88);
    }
    uVar8 = 0;
    netnode_supset(*(undefined8 *)(param_1 + 0x78),0xffffffffffffffff,puVar14,0,0x53);
    FUN_130008ce0(param_1);
    set_default_sreg_value(0,0x86,0);
    set_default_sreg_value(0,0x87);
    uVar9 = 0x88;
    do {
      uVar12 = uVar9;
      uVar15 = 0;
      iVar7 = (int)uVar12;
      set_default_sreg_value(0);
      uVar13 = iVar7 + 1;
      uVar9 = (ulonglong)uVar13;
    } while ((int)uVar13 < 0x8d);
    FUN_130007e90("AUTOHIDE REGISTRY\nDefault values of flags and registers:\n\nARMS bit = 0 (DSP mode operands).\nCPL  bit = 1 (SP direct addressing mode).\nDP register = 0 (Data Page register)\nDPH register = 0 (High part of EXTENDED Data Page Register)\nPDP register = 0 (Peripheral Data Page register)\n\nYou can change the register values by pressing Alt-G\n(Edit, Segments, Change segment register value)\n"
                  ,uVar12,uVar15,uVar8);
    goto switchD_13000812d_caseD_3;
  case 5:
    local_38 = (undefined *)0x0;
    local_30 = 0;
    local_28 = 0;
    lVar10 = netnode_qsupstr(**(undefined8 **)(param_1 + 0xd8),&local_38,0,0x53);
    if (-1 < lVar10) {
      puVar14 = &DAT_130027a9e;
      if (local_30 != 0) {
        puVar14 = local_38;
      }
      netnode_supset(**(undefined8 **)(param_1 + 0xd8),0xffffffffffffffff,puVar14,0,0x53);
      netnode_supdel(**(undefined8 **)(param_1 + 0xd8),0,0x53);
    }
    if (local_38 != (undefined *)0x0) {
      local_30 = 0;
      qfree();
    }
  case 0x56:
    FUN_130007ee0(param_1);
    goto switchD_13000812d_caseD_3;
  case 8:
    _Str1 = (char *)*param_3;
    piVar2 = (int *)param_3[2];
    puVar3 = (undefined8 *)param_3[3];
    lVar10 = param_3[4];
    if (_Str1 == (char *)0x0) {
      FUN_130007b40("HELP\nTMS320C55 specific options\n\n Use I/O definitions \n\n       If this option is on, IDA will use I/O definitions\n       from the configuration file into a macro instruction.\n\n Detect memory mapped registers \n\n       If this option is on, IDA will replace addresses\n       by an equivalent memory mapped register.\n\nENDHELP\nTMS320C55 specific options\n%*\n <Use ~I~/O definitions:C>\n <Detect memory mapped ~r~egisters:C>>\n\n <~C~hoose device name:B:0::>\n\n\n"
                    ,param_1,param_1 + 0x100,FUN_130007c40);
    }
    else {
      if ((int)param_3[1] != 3) {
        uVar8 = 2;
LAB_130008521:
        if (puVar3 != (undefined8 *)0x0) {
          *puVar3 = uVar8;
        }
        return -1;
      }
      iVar7 = strcmp(_Str1,"TMS320C55_IO");
      if (iVar7 == 0) {
        uVar5 = *(ushort *)(param_1 + 0x100);
        uVar11 = uVar5 | 1;
        if (*piVar2 == 0) {
          uVar11 = uVar5 & 0xfffe;
        }
        *(ushort *)(param_1 + 0x100) = uVar11;
      }
      else {
        iVar7 = strcmp(_Str1,"TMS320C55_MMR");
        if (iVar7 != 0) {
          uVar8 = 1;
          goto LAB_130008521;
        }
        uVar5 = *(ushort *)(param_1 + 0x100);
        if (*piVar2 == 0) {
          uVar5 = uVar5 & 0xfffd;
        }
        else {
          uVar5 = uVar5 | 2;
        }
        *(ushort *)(param_1 + 0x100) = uVar5;
      }
    }
    if ((char)lVar10 != '\0') {
      local_res10 = (ulonglong)*(ushort *)(param_1 + 0x100);
      netnode_supset(*(undefined8 *)(param_1 + 0x78),0xffffffffffffffff,&local_res10,8,0x41);
    }
    lVar10 = 1;
    break;
  case 10:
    uVar6 = FUN_130003690(param_1,*param_3);
    lVar10 = (longlong)(int)CONCAT62(extraout_var,uVar6);
    break;
  case 0xb:
    uVar8 = FUN_1300053d0(param_1,(longlong *)*param_3);
    lVar10 = -1;
    if ((int)uVar8 != 0) {
      lVar10 = 1;
    }
    break;
  case 0xc:
    FUN_1300061d0((longlong *)*param_3);
    lVar10 = 1;
    break;
  case 0xd:
    FUN_1300060a0(param_1,(longlong *)*param_3);
    lVar10 = 1;
    break;
  case 0xe:
    FUN_130007450(param_1,(longlong *)*param_3,(undefined8 *)param_3[1]);
    lVar10 = 1;
    break;
  case 0xf:
    _guard_check_icall();
    lVar10 = 1;
    break;
  case 0x10:
    FUN_130005e80(param_1,(longlong *)*param_3);
    lVar10 = 1;
    break;
  case 0x11:
    FUN_130006930((longlong *)*param_3);
    lVar10 = 1;
    break;
  case 0x12:
    FUN_130006a80((longlong *)*param_3);
    lVar10 = 1;
    break;
  case 0x13:
    uVar9 = thunk_FUN_130006b90((longlong *)*param_3,(IMAGE_DOS_HEADER *)param_3[1],(char *)param_3,
                                param_4);
    lVar10 = (uVar9 & 0xff) * 2 + -1;
    break;
  case 0x2b:
    uVar6 = FUN_130005dd0(*param_3);
    lVar10 = (longlong)(int)CONCAT62(extraout_var_00,uVar6);
    break;
  case 0x2f:
    bVar4 = FUN_130005200(*param_3);
    lVar10 = (ulonglong)bVar4 * 2 + -1;
    break;
  case 0x3b:
    FUN_130005220((ulonglong *)*param_3);
    lVar10 = 1;
    break;
  case 0x3d:
    lVar10 = 2;
    break;
  case 0x5e:
    FUN_130009080(*param_3);
    goto switchD_13000812d_caseD_3;
  case 0x5f:
    netnode_check(param_1 + 0x78,"$ tms320c54",0,1);
switchD_13000812d_caseD_3:
    lVar10 = 0;
    break;
  case 0x60:
    if ((*(int *)(*(longlong *)((longlong)ThreadLocalStoragePointer + (ulonglong)_tls_index * 8) + 4
                 ) < DAT_13002b178) && (FUN_1300095e0(&DAT_13002b178), DAT_13002b178 == -1)) {
      _DAT_13002b148 = *(undefined8 *)(param_1 + 0x78);
      _DAT_13002b150 = 0x53;
      _DAT_13002b158 = 0xffffffffffffffff;
      _DAT_13002b160 = *(undefined8 *)(param_1 + 0x78);
      _DAT_13002b168 = 0x241;
      _DAT_13002b170 = 0xffffffffffffffff;
      _Init_thread_footer(&DAT_13002b178);
    }
    iVar7 = cvt64_node_supval_for_event(param_3,&DAT_13002b148,2);
    lVar10 = (longlong)iVar7;
    break;
  case 99:
    FUN_130006120(param_1,(longlong *)*param_3,param_3[1],param_3[2]);
    lVar10 = 1;
  }
  return lVar10;
}

