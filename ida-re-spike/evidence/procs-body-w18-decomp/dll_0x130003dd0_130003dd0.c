// requested: 0x130003dd0
// resolved: FUN_130003dd0 @ 130003dd0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

longlong FUN_130003dd0(longlong param_1,ulonglong param_2,longlong *param_3,undefined8 param_4)

{
  char cVar1;
  uint uVar2;
  undefined4 *puVar3;
  undefined2 uVar4;
  int iVar5;
  ulonglong uVar6;
  undefined6 extraout_var;
  undefined8 uVar7;
  undefined6 extraout_var_00;
  longlong lVar8;
  undefined *puVar9;
  undefined *local_28;
  longlong local_20;
  undefined8 local_18;
  
  if (99 < param_2) goto switchD_130003e10_caseD_3;
  uVar2 = (&switchD_130003e10::switchdataD_1300041e4)
          [(&switchD_130003e10::switchdataD_130004244)[param_2]];
  lVar8 = -1;
  switch(param_2) {
  case 0:
    netnode_check(param_1 + 0x78,"$ mc6816",0,1);
    setinf_flag(3,0x20,1);
    goto switchD_130003e10_caseD_3;
  case 1:
    clr_module_data(DAT_130036140);
    goto switchD_130003e10_caseD_3;
  case 2:
    cVar1 = (&DAT_130033ef1)[(int)*param_3];
    *(char *)(param_1 + 0xe0) = cVar1;
    if (cVar1 != '\0') {
                    /* WARNING: Subroutine does not return */
      FUN_130001890("interr: setprc",IMAGE_DOS_HEADER_130000000.e_magic + uVar2,param_3,param_4);
    }
    *(undefined8 *)(param_1 + 0x90) = 0;
  default:
    goto switchD_130003e10_caseD_3;
  case 4:
    iVar5 = 7;
    do {
      set_default_sreg_value(0,iVar5,0);
      iVar5 = iVar5 + 1;
    } while (iVar5 < 0xd);
    FUN_130003750((longlong *)(param_1 + 0x80),0);
    puVar9 = &DAT_130033a17;
    if (*(longlong *)(param_1 + 0x90) != 0) {
      puVar9 = *(undefined **)(param_1 + 0x88);
    }
    netnode_supset(*(undefined8 *)(param_1 + 0x78),0xffffffffffffffff,puVar9,0,0x53);
    uVar6 = FUN_130003b90(*(longlong *)(param_1 + 0x10));
    *(undefined *)(param_1 + 0xe0) = (&DAT_130033ef1)[(int)uVar6];
    goto switchD_130003e10_caseD_3;
  case 5:
    local_28 = (undefined *)0x0;
    local_20 = 0;
    local_18 = 0;
    lVar8 = netnode_qsupstr(**(undefined8 **)(param_1 + 0xd8),&local_28,0,0x53);
    if (-1 < lVar8) {
      puVar9 = &DAT_130033a17;
      if (local_20 != 0) {
        puVar9 = local_28;
      }
      netnode_supset(**(undefined8 **)(param_1 + 0xd8),0xffffffffffffffff,puVar9,0,0x53);
      netnode_supdel(**(undefined8 **)(param_1 + 0xd8),0,0x53);
    }
    if (local_28 != (undefined *)0x0) {
      local_20 = 0;
      qfree();
    }
    goto LAB_130003f7e;
  case 8:
    if (*param_3 == 0) {
      FUN_130003910("MC6816 specific options\n%*\n <~C~hoose device name:B:0::>\n\n\n",param_1,
                    FUN_130003a10,param_4);
      lVar8 = 1;
    }
    else {
      if ((undefined8 *)param_3[3] != (undefined8 *)0x0) {
        *(undefined8 *)param_3[3] = 1;
      }
      lVar8 = -1;
    }
    break;
  case 10:
    uVar4 = FUN_1300017f0(param_1,*param_3,param_3,param_4);
    lVar8 = (longlong)(int)CONCAT62(extraout_var,uVar4);
    break;
  case 0xb:
    uVar7 = FUN_130001d50(param_1,(longlong *)*param_3);
    if ((int)uVar7 != 0) {
      lVar8 = 1;
    }
    break;
  case 0xc:
    FUN_130002b20(param_1,(longlong *)*param_3);
    lVar8 = 1;
    break;
  case 0xd:
    FUN_130002af0(param_1,(longlong *)*param_3);
    lVar8 = 1;
    break;
  case 0xe:
    FUN_130002d10(param_1,(longlong *)*param_3,param_3[1],param_4);
    lVar8 = 1;
    break;
  case 0xf:
    _guard_check_icall();
    lVar8 = 1;
    break;
  case 0x10:
    FUN_130002930(param_1,(longlong *)*param_3);
    lVar8 = 1;
    break;
  case 0x11:
    FUN_1300030c0((longlong *)*param_3);
    lVar8 = 1;
    break;
  case 0x13:
    uVar6 = thunk_FUN_130003170((longlong *)*param_3,(IMAGE_DOS_HEADER *)param_3[1],param_3,param_4)
    ;
    lVar8 = (uVar6 & 0xff) * 2 + -1;
    break;
  case 0x2b:
    uVar4 = FUN_130002700(*param_3);
    lVar8 = (longlong)(int)CONCAT62(extraout_var_00,uVar4);
    break;
  case 0x2e:
    puVar3 = (undefined4 *)*param_3;
    uVar7 = FUN_130002580();
    *puVar3 = (int)uVar7;
    lVar8 = 1;
    break;
  case 0x3b:
    FUN_130001b30((ulonglong *)*param_3);
    lVar8 = 1;
    break;
  case 0x56:
    uVar6 = FUN_130003b90(*(longlong *)(param_1 + 0x10));
    *(undefined *)(param_1 + 0xe0) = (&DAT_130033ef1)[(int)uVar6];
LAB_130003f7e:
    lVar8 = netnode_qsupstr(**(undefined8 **)(param_1 + 0xd8),param_1 + 0x88,0xffffffffffffffff,0x53
                           );
    if (0 < lVar8) {
      FUN_130003750((longlong *)(param_1 + 0x80),0);
    }
    goto switchD_130003e10_caseD_3;
  case 0x5e:
    FUN_130005130(*param_3);
    goto switchD_130003e10_caseD_3;
  case 0x5f:
    netnode_check(param_1 + 0x78,"$ mc6816",0,1);
switchD_130003e10_caseD_3:
    lVar8 = 0;
    break;
  case 0x60:
    if ((*(int *)(*(longlong *)((longlong)ThreadLocalStoragePointer + (ulonglong)_tls_index * 8) + 4
                 ) < DAT_130036160) && (FUN_130005610(&DAT_130036160), DAT_130036160 == -1)) {
      _DAT_130036148 = *(undefined8 *)(param_1 + 0x78);
      _DAT_130036150 = 0x53;
      _DAT_130036158 = 0xffffffffffffffff;
      _Init_thread_footer(&DAT_130036160);
    }
    iVar5 = cvt64_node_supval_for_event(param_3,&DAT_130036148,1);
    lVar8 = (longlong)iVar5;
    break;
  case 99:
    FUN_130002850(param_1,(longlong *)*param_3,param_3[1],param_3[2]);
    lVar8 = 1;
  }
  return lVar8;
}

