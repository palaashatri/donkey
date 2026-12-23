// requested: 0x130003930
// resolved: FUN_130003930 @ 130003930


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

longlong FUN_130003930(longlong param_1,undefined8 param_2,longlong *param_3,undefined8 param_4)

{
  longlong *plVar1;
  int *piVar2;
  code *pcVar3;
  longlong lVar4;
  char cVar5;
  undefined2 uVar6;
  int iVar7;
  undefined8 *puVar8;
  longlong lVar9;
  size_t sVar10;
  char *pcVar11;
  undefined6 extraout_var;
  undefined8 uVar12;
  ulonglong uVar13;
  longlong lVar14;
  char *_Str1;
  undefined *puVar15;
  undefined *puVar16;
  char *pcVar17;
  undefined1 auStack_98 [32];
  undefined4 local_78;
  char *local_68;
  longlong local_60;
  undefined8 local_58;
  char local_48 [16];
  ulonglong local_38;
  
  local_38 = DAT_13000a0c0 ^ (ulonglong)auStack_98;
  switch(param_2) {
  case 0:
    hook_event_listener(3,param_1 + 0xe8,&LPH,0);
  case 0x5f:
    netnode_check(param_1 + 0x78,"$ m7700",0,1);
switchD_13000397f_caseD_3:
    lVar14 = 0;
    break;
  case 1:
    clr_module_data(DAT_13000a140);
    unhook_event_listener(3,param_1 + 0xe8);
    goto switchD_13000397f_caseD_3;
  case 2:
    *(int *)(param_1 + 0x100) = (int)*param_3;
  default:
    goto switchD_13000397f_caseD_3;
  case 4:
    plVar1 = (longlong *)(param_1 + 0x88);
    puVar16 = (undefined *)0x0;
    pcVar11 = "m7700.cfg";
    cVar5 = choose_ioport_device(plVar1);
    if (cVar5 == '\0') {
      FUN_1300036a0(plVar1,&DAT_1300083f0,4);
      FUN_1300036a0((longlong *)(param_1 + 0x88),&DAT_1300083f0,4);
      puVar15 = &DAT_130007033;
      if (*(longlong *)(param_1 + 0x90) != 0) {
        puVar15 = *(undefined **)(param_1 + 0x88);
      }
      local_78 = 0x53;
      param_4 = 0;
      netnode_supset(**(undefined8 **)(param_1 + 0xd8));
      pcVar11 = (char *)0x0;
LAB_130003ae9:
      FUN_1300034e0((longlong *)(param_1 + 0x80),(int)pcVar11);
      puVar16 = puVar15;
    }
    else {
      puVar15 = &DAT_130007033;
      if (*(longlong *)(param_1 + 0x90) == 0) {
        pcVar17 = "";
LAB_130003a9b:
        sVar10 = strlen(pcVar17);
        if (sVar10 == 0) {
          *(undefined8 *)(param_1 + 0x90) = 0;
        }
        else {
          FUN_1300036a0((longlong *)(param_1 + 0x88),pcVar17,sVar10);
        }
        if (*(longlong *)(param_1 + 0x90) != 0) {
          puVar15 = *(undefined **)(param_1 + 0x88);
        }
        local_78 = 0x53;
        param_4 = 0;
        netnode_supset(**(undefined8 **)(param_1 + 0xd8),0xffffffffffffffff);
        pcVar11 = (char *)0x7;
        goto LAB_130003ae9;
      }
      pcVar17 = (char *)*plVar1;
      if (pcVar17 != (char *)0x0) goto LAB_130003a9b;
    }
    for (puVar8 = (undefined8 *)get_first_seg(); puVar8 != (undefined8 *)0x0;
        puVar8 = (undefined8 *)get_next_seg(*puVar8)) {
      set_default_sreg_value(puVar8,9);
      set_default_sreg_value(puVar8,10);
      puVar16 = (undefined *)0x0;
      pcVar11 = (char *)0xb;
      set_default_sreg_value(puVar8);
    }
    FUN_130003850("AUTOHIDE REGISTRY\nYou have loaded a file for the Mitsubishi 7700 family processor.\n\nThis processor can be used in two different \'length modes\' : 8-bit and 16-bit.\nIDA allows to specify the encoding mode for every single instruction.\nFor this, IDA uses two virtual segment registers : \n   - fM, used to specify the data length;\n   - fX, used to specify the index register length.\n\nSwitching their state from 0 to 1 will switch the disassembly from 16-bit to 8-bit.\nYou can change their value using the \'change segment register value\' command\n(the canonical hotkey is Alt-G).\n\nNote : in the real design, those registers are represented as flags in the\nprocessor status register.\n"
                  ,pcVar11,puVar16,param_4);
    goto switchD_13000397f_caseD_3;
  case 5:
    goto switchD_13000397f_caseD_5;
  case 8:
    if (*param_3 != 0) {
      if ((undefined8 *)param_3[3] != (undefined8 *)0x0) {
        *(undefined8 *)param_3[3] = 1;
      }
      return -1;
    }
    uVar12 = 0;
    cVar5 = choose_ioport_device(param_1 + 0x88,"m7700.cfg");
    puVar16 = &DAT_130007033;
    if (cVar5 == '\0') {
      pcVar11 = "";
      if (*(longlong *)(param_1 + 0x90) != 0) {
        pcVar11 = *(char **)(param_1 + 0x88);
      }
      iVar7 = strcmp(pcVar11,"NONE");
      if (iVar7 == 0) {
        FUN_130004900("No devices are defined in the configuration file %s","m7700.cfg",uVar12,
                      param_4);
        return 1;
      }
    }
    lVar14 = *(longlong *)(param_1 + 0x90);
    pcVar11 = "";
    if (lVar14 != 0) {
      pcVar11 = *(char **)(param_1 + 0x88);
    }
    iVar7 = strcmp(pcVar11,"NONE");
    if (iVar7 != 0) {
      if (lVar14 == 0) {
        pcVar11 = "";
      }
      else {
        pcVar11 = *(char **)(param_1 + 0x88);
        if (pcVar11 == (char *)0x0) goto LAB_130003e90;
      }
      sVar10 = strlen(pcVar11);
      if (sVar10 == 0) {
        *(undefined8 *)(param_1 + 0x90) = 0;
      }
      else {
        FUN_1300036a0((longlong *)(param_1 + 0x88),pcVar11,sVar10);
      }
      if (*(longlong *)(param_1 + 0x90) != 0) {
        puVar16 = *(undefined **)(param_1 + 0x88);
      }
      local_78 = 0x53;
      netnode_supset(**(undefined8 **)(param_1 + 0xd8),0xffffffffffffffff,puVar16,0);
      FUN_1300034e0((longlong *)(param_1 + 0x80),7);
    }
LAB_130003e90:
    lVar14 = 1;
    break;
  case 10:
    uVar6 = FUN_130001010(param_1,*param_3);
    lVar14 = (longlong)(int)CONCAT62(extraout_var,uVar6);
    break;
  case 0xb:
    uVar12 = FUN_130001e80(param_1,(longlong *)*param_3);
    lVar14 = -1;
    if ((int)uVar12 != 0) {
      lVar14 = 1;
    }
    break;
  case 0xc:
    FUN_130002990(param_1,(longlong *)*param_3);
    lVar14 = 1;
    break;
  case 0xd:
    FUN_130002890(param_1,(longlong *)*param_3,&IMAGE_DOS_HEADER_130000000,param_4);
    lVar14 = 1;
    break;
  case 0xe:
    FUN_130002a30(param_1,(longlong *)*param_3,param_3[1]);
    lVar14 = 1;
    break;
  case 0x10:
    FUN_1300026a0(param_1,(longlong *)*param_3);
    lVar14 = 1;
    break;
  case 0x11:
    FUN_130002b40((longlong *)*param_3);
    lVar14 = 1;
    break;
  case 0x12:
    FUN_130002be0((longlong *)*param_3);
    lVar14 = 1;
    break;
  case 0x13:
    uVar13 = FUN_130002c10((longlong *)*param_3,(char *)param_3[1]);
    lVar14 = (uVar13 & 0xff) * 2 + -1;
    break;
  case 0x3b:
    FUN_130001d40((longlong *)*param_3);
    lVar14 = 1;
    break;
  case 0x3c:
    piVar2 = (int *)*param_3;
    iVar7 = FUN_130002400((longlong *)param_3[1]);
    *piVar2 = iVar7;
    lVar14 = 1;
    break;
  case 0x56:
    lVar14 = *(longlong *)(param_1 + 0x10);
    lVar9 = getinf_buf(1,local_48,0x10);
    if (lVar9 == 0) {
      local_48[0] = '\0';
    }
    local_68 = (char *)0x0;
    local_60 = 0;
    local_58 = 0;
    sVar10 = strlen(local_48);
    lVar9 = sVar10 + 1;
    pcVar11 = (char *)0x0;
    if (lVar9 != 0) {
      pcVar11 = (char *)qvector_reserve(&local_68,0,lVar9,1);
      local_68 = pcVar11;
    }
    local_60 = lVar9;
    memmove(pcVar11,local_48,sVar10);
    lVar4 = local_60;
    pcVar17 = local_68;
    local_68[sVar10] = '\0';
    lVar9 = 0;
    puVar8 = *(undefined8 **)(lVar14 + 0x18);
    pcVar11 = (char *)*puVar8;
    while( true ) {
      if (pcVar11 == (char *)0x0) {
        if (*under_debugger_exref == (code)0x0) {
                    /* WARNING: Subroutine does not return */
          interr(0x2860);
        }
        pcVar3 = (code *)swi(3);
        lVar14 = (*pcVar3)();
        return lVar14;
      }
      if (*pcVar11 == '-') {
        pcVar11 = pcVar11 + 1;
      }
      _Str1 = "";
      if (lVar4 != 0) {
        _Str1 = pcVar17;
      }
      iVar7 = strcmp(_Str1,pcVar11);
      if (iVar7 == 0) break;
      lVar9 = lVar9 + 1;
      pcVar11 = (char *)puVar8[lVar9];
    }
    if (pcVar17 != (char *)0x0) {
      local_60 = 0;
      qfree(pcVar17);
    }
    *(int *)(param_1 + 0x100) = (int)lVar9;
    goto switchD_13000397f_caseD_5;
  case 0x5e:
    FUN_1300049b0(*param_3);
    goto switchD_13000397f_caseD_3;
  case 0x60:
    if ((*(int *)(*(longlong *)((longlong)ThreadLocalStoragePointer + (ulonglong)_tls_index * 8) + 4
                 ) < DAT_13000a160) && (FUN_130004ef0(&DAT_13000a160), DAT_13000a160 == -1)) {
      _DAT_13000a148 = *(undefined8 *)(param_1 + 0x78);
      _DAT_13000a150 = 0x53;
      _DAT_13000a158 = 0xffffffffffffffff;
      _Init_thread_footer(&DAT_13000a160);
    }
    iVar7 = cvt64_node_supval_for_event(param_3,&DAT_13000a148,1);
    lVar14 = (longlong)iVar7;
  }
  return lVar14;
switchD_13000397f_caseD_5:
  lVar14 = netnode_qsupstr(**(undefined8 **)(param_1 + 0xd8),param_1 + 0x88,0xffffffffffffffff,0x53)
  ;
  if (0 < lVar14) {
    FUN_1300034e0((longlong *)(param_1 + 0x80),0);
  }
  goto switchD_13000397f_caseD_3;
}

