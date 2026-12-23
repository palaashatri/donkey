// requested: 0x130005960
// resolved: FUN_130005960 @ 130005960


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

longlong FUN_130005960(longlong param_1,undefined8 param_2,longlong *param_3,undefined8 param_4)

{
  char *_Str2;
  bool bVar1;
  undefined2 uVar2;
  undefined4 uVar3;
  int iVar4;
  ulonglong *puVar5;
  longlong lVar6;
  ulonglong uVar7;
  longlong *plVar8;
  size_t sVar9;
  undefined8 uVar10;
  undefined6 extraout_var;
  undefined6 extraout_var_00;
  longlong lVar11;
  char *_Str1;
  ulonglong uVar12;
  bool bVar13;
  IMAGE_DOS_HEADER *pIVar14;
  size_t sVar15;
  longlong local_48 [4];
  
  bVar13 = false;
  pIVar14 = &IMAGE_DOS_HEADER_130000000;
  switch(param_2) {
  case 0:
    netnode_check(param_1 + 0x78,"$ c166",0,1);
    uVar3 = register_custom_refinfo(&DAT_13000b1e8);
    *(undefined4 *)(param_1 + 0x114) = uVar3;
    goto switchD_1300059ad_caseD_3;
  case 1:
    unregister_custom_refinfo(*(undefined4 *)(param_1 + 0x114));
    FUN_130004f90((longlong *)(param_1 + 0xf0));
    FUN_130004fc0((longlong *)(param_1 + 0xa0));
    clr_module_data(DAT_13000e140);
    goto switchD_1300059ad_caseD_3;
  case 2:
    lVar11 = *param_3;
    lVar6 = param_3[1];
    _Str2 = *(char **)(*(longlong *)(*(longlong *)(param_1 + 0x10) + 0x18) +
                      (longlong)(int)lVar11 * 8);
    if (*(char *)(param_1 + 0x11a) == '\0') {
LAB_130005c79:
      bVar1 = false;
    }
    else {
      plVar8 = FUN_130005560(local_48);
      bVar13 = true;
      _Str1 = "";
      if (plVar8[1] != 0) {
        _Str1 = (char *)*plVar8;
      }
      iVar4 = _stricmp(_Str1,_Str2);
      if ((iVar4 == 0) || (*(char *)(param_1 + 0x118) == '\0')) goto LAB_130005c79;
      bVar1 = true;
    }
    if ((bVar13) && (local_48[0] != 0)) {
      local_48[1] = 0;
      qfree();
    }
    if (bVar1) {
      if (((char)lVar6 == '\0') && (_Str2 != (char *)0x0)) {
        sVar9 = strlen(_Str2);
        sVar15 = 0x10;
        if (sVar9 < 0x10) {
          sVar15 = sVar9;
        }
        setinf_buf(1,_Str2,sVar15);
      }
      FUN_130006850(param_1,5);
    }
    *(int *)(param_1 + 0x110) = (int)lVar11;
    *(undefined1 *)(param_1 + 0x11a) = 1;
  default:
    goto switchD_1300059ad_caseD_3;
  case 4:
    uVar10 = FUN_130005600();
    if ((((char)uVar10 != '\0') &&
        (iVar4 = FUN_130004e70(1,"Do you want to split the loaded file contents into 64K banks?",
                               pIVar14,param_4), iVar4 == 1)) &&
       (puVar5 = (ulonglong *)get_first_seg(), puVar5 != (ulonglong *)0x0)) {
      uVar7 = *puVar5;
      lVar11 = puVar5[1] - uVar7;
      uVar12 = uVar7;
      if ((short)uVar7 != 0) {
        uVar12 = uVar7 & 0xffffffffffff0000;
        set_segm_start(uVar7,uVar12,0);
      }
      uVar7 = uVar12 + 0x10000;
      set_segm_end(uVar12,uVar7,0);
      while (lVar11 = lVar11 + -0x10000, 0 < lVar11) {
        add_segm(uVar7 >> 4,uVar7,uVar7 + lVar11,0,&DAT_13000bc00,0);
        lVar6 = getseg(uVar7);
        if (*(char *)(lVar6 + 0x2b) != '\0') {
          *(undefined1 *)(lVar6 + 0x2b) = 0;
          update_segm(lVar6);
        }
        set_segm_end(uVar7,uVar7 + 0x10000,0);
        uVar7 = uVar7 + 0x10000;
      }
    }
    puVar5 = (ulonglong *)get_first_seg();
    if ((puVar5 == (ulonglong *)0x0) || (0x10000 < *puVar5)) {
      add_segm(0,0,0x10000,0,&DAT_13000bc08,0);
    }
    uVar10 = FUN_130005600();
    FUN_130006850(param_1,((uint)uVar10 & 0xff) * 2 + 5);
    *(undefined1 *)(param_1 + 0x118) = 1;
    goto switchD_1300059ad_caseD_3;
  case 5:
  case 0x56:
    FUN_130005690(param_1);
    goto switchD_1300059ad_caseD_3;
  case 8:
    if (*param_3 == 0) {
      FUN_130004e30("HELP\nIn this dialog box the device can be selected and\nthe memory mapping can be changed.\n\nDifferent devices represent microprocessors of the C166 family.\nThey differ in the memory layout, I/O port names,\nand interrupt vector names. The information about them is\nstored in the configuration file c166.cfg (or st10.cfg). The user\ncan modify these files with a simple text editor as he wishes.\n\nThe memory mapping is special for C166. Here the user can\nspecify how the processor memory is organized.\n\nC166 memory banks of 64KB can be mapped to several\nvirtual addresses. This situation is reflected in the disassembly\nby adding a mapping. Adding a mapping makes the references to an\nunexisting segment be redirected to an existing segment. For example,\nif the segment 0 (the first 64KBs) is mapped to 0x400000, then we\nneed to add mapping 0x400000 -> 0x000000 with the size of 0x10000.\nThis mapping will redirect all references to 0x400000..0x410000\nto the address range 0x00000..0x10000.\n\nENDHELP\nC166 options\n%*\n  <~S~elect device:B:0:0::>\n  Current device: %q\n\n"
                    ,param_1,FUN_130005450,param_1 + 0x88);
      lVar11 = 1;
    }
    else {
      if ((undefined8 *)param_3[3] != (undefined8 *)0x0) {
        *(undefined8 *)param_3[3] = 1;
      }
      lVar11 = -1;
    }
    break;
  case 10:
    uVar2 = FUN_130001460(param_1,*param_3);
    lVar11 = (longlong)(int)CONCAT62(extraout_var,uVar2);
    break;
  case 0xb:
    uVar10 = FUN_1300024d0(param_1,(longlong *)*param_3);
    lVar11 = -1;
    if ((int)uVar10 != 0) {
      lVar11 = 1;
    }
    break;
  case 0xc:
    FUN_130003720(param_1,(longlong *)*param_3);
    lVar11 = 1;
    break;
  case 0xd:
    FUN_130003640(param_1,(longlong *)*param_3);
    lVar11 = 1;
    break;
  case 0xe:
    FUN_130003840(param_1,(longlong *)*param_3,param_3[1]);
    lVar11 = 1;
    break;
  case 0xf:
    FUN_130003770((longlong *)*param_3,param_3[1]);
    lVar11 = 1;
    break;
  case 0x10:
    FUN_130003280(param_1,(longlong *)*param_3);
    lVar11 = 1;
    break;
  case 0x11:
    FUN_130003a70((longlong *)*param_3);
    lVar11 = 1;
    break;
  case 0x13:
    uVar7 = thunk_FUN_130003b90((longlong *)*param_3,(undefined1 *)param_3[1]);
    lVar11 = (uVar7 & 0xff) * 2 + -1;
    break;
  case 0x14:
    FUN_130003440(param_1,(longlong *)*param_3,(char)param_3[1]);
    lVar11 = 1;
    break;
  case 0x19:
    plVar8 = (longlong *)*param_3;
    iVar4 = get_segm_qty();
    if (iVar4 == 0) {
      if ((*plVar8 == 0) || (0xffff < (ulonglong)plVar8[1])) {
        uVar7 = *plVar8 + 0x10000;
        if (uVar7 <= (ulonglong)plVar8[1]) {
          uVar7 = plVar8[1];
        }
        plVar8[1] = uVar7;
      }
      else {
        *plVar8 = 0;
        plVar8[1] = 0x10000;
      }
    }
    plVar8[(longlong)(0x2f - *(int *)(*(longlong *)(param_1 + 0x10) + 0x44)) + 7] = 0;
    plVar8[(longlong)(0x30 - *(int *)(*(longlong *)(param_1 + 0x10) + 0x44)) + 7] = 1;
    plVar8[(longlong)(0x31 - *(int *)(*(longlong *)(param_1 + 0x10) + 0x44)) + 7] = 2;
    plVar8[(longlong)(0x32 - *(int *)(*(longlong *)(param_1 + 0x10) + 0x44)) + 7] = 3;
    *(undefined1 *)(plVar8 + 5) = 2;
    goto switchD_1300059ad_caseD_3;
  case 0x20:
    uVar10 = FUN_130002ea0(*param_3);
    lVar11 = -1;
    if ((int)uVar10 == 1) {
      lVar11 = 1;
    }
    break;
  case 0x24:
    uVar10 = FUN_130002f10();
    lVar11 = (longlong)(int)uVar10;
    break;
  case 0x2b:
    uVar2 = FUN_1300030f0(*param_3);
    lVar11 = (longlong)(int)CONCAT62(extraout_var_00,uVar2);
    break;
  case 0x2f:
    switch(*(undefined1 *)(*param_3 + 1)) {
    case 0:
    case 1:
    case 8:
    case 9:
    case 10:
    case 0xc:
    case 0xd:
      lVar11 = -1;
      break;
    default:
      lVar11 = 1;
    }
    break;
  case 0x37:
    uVar10 = FUN_130002e90(*param_3,(undefined8 *)param_3[1]);
    lVar11 = (longlong)(int)uVar10;
    break;
  case 0x3b:
    FUN_1300029e0((ulonglong *)*param_3);
    lVar11 = 1;
    break;
  case 0x5e:
    FUN_130006cf0(*param_3);
    goto switchD_1300059ad_caseD_3;
  case 0x5f:
    netnode_check(param_1 + 0x78,"$ c166",0,1);
switchD_1300059ad_caseD_3:
    lVar11 = 0;
    break;
  case 0x60:
    if ((*(int *)(*(longlong *)((longlong)ThreadLocalStoragePointer + (ulonglong)_tls_index * 8) + 4
                 ) < DAT_13000e160) && (FUN_1300072e0(&DAT_13000e160), DAT_13000e160 == -1)) {
      _DAT_13000e148 = *(undefined8 *)(param_1 + 0x78);
      _DAT_13000e150 = 0x53;
      _DAT_13000e158 = 0xffffffffffffffff;
      _Init_thread_footer(&DAT_13000e160);
    }
    iVar4 = cvt64_node_supval_for_event(param_3,&DAT_13000e148,1);
    lVar11 = (longlong)iVar4;
  }
  return lVar11;
}

