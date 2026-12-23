// requested: 0x13000d080
// resolved: FUN_13000d080 @ 13000d080


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

longlong FUN_13000d080(longlong param_1,undefined8 param_2,longlong *param_3,undefined8 param_4)

{
  longlong *plVar1;
  char cVar2;
  char cVar3;
  short sVar4;
  undefined2 uVar5;
  int iVar6;
  undefined8 *puVar7;
  undefined6 extraout_var;
  undefined8 uVar8;
  ulonglong uVar9;
  size_t sVar10;
  longlong lVar11;
  char *pcVar12;
  char *_Str;
  undefined ***pppuVar13;
  undefined *puVar14;
  undefined ***pppuVar15;
  undefined1 auStack_188 [32];
  undefined4 local_168;
  undefined **local_158;
  longlong *local_150;
  char local_148 [272];
  ulonglong local_38;
  
  local_38 = DAT_1300140c0 ^ (ulonglong)auStack_188;
  switch(param_2) {
  case 0:
    hook_event_listener(3,param_1 + 0xe0,&LPH,0);
  case 0x5f:
    netnode_check(param_1 + 0x78,"$ m7900",0,1);
switchD_13000d0cd_caseD_2:
    lVar11 = 0;
    break;
  case 1:
    unhook_event_listener(3,param_1 + 0xe0);
    clr_module_data(DAT_130014140);
  default:
    goto switchD_13000d0cd_caseD_2;
  case 4:
    plVar1 = (longlong *)(param_1 + 0x80);
    (**(code **)(*plVar1 + 0x48))(plVar1,local_148,0x104);
    local_158 = &PTR_FUN_130011ed0;
    pppuVar15 = &local_158;
    pcVar12 = local_148;
    local_150 = plVar1;
    cVar3 = choose_ioport_device2(param_1 + 0x88);
    if (cVar3 == '\0') {
      pppuVar15 = (undefined ***)0x4;
      pcVar12 = "NONE";
      FUN_13000ce40((longlong *)(param_1 + 0x88),&DAT_130012000,4);
      lVar11 = get_first_seg();
      if (lVar11 != 0) {
        param_4 = 0xffffffffffffffff;
        pcVar12 = (char *)0x10000000;
        pppuVar15 = (undefined ***)0x2;
        create_data(0xfffe);
        sVar4 = get_word(0xfffe);
        if ((sVar4 != -1) && (cVar2 = is_mapped(sVar4), cVar2 != '\0')) {
          FUN_13000d740(0xfffe,0,0);
          local_168 = 0;
          param_4 = CONCAT71((int7)((ulonglong)param_4 >> 8),1);
          add_entry(sVar4,sVar4);
          pppuVar15 = (undefined ***)0x0;
          pcVar12 = "RESET";
          set_cmt(0xfffe);
        }
      }
    }
    if (cVar3 != '\0') {
      pppuVar13 = (undefined ***)&DAT_1300116ec;
      if (*(longlong *)(param_1 + 0x90) == 0) {
        _Str = "";
      }
      else {
        _Str = *(char **)(param_1 + 0x88);
        if (_Str == (char *)0x0) goto LAB_13000d299;
      }
      sVar10 = strlen(_Str);
      if (sVar10 == 0) {
        *(undefined8 *)(param_1 + 0x90) = 0;
      }
      else {
        FUN_13000ce40((longlong *)(param_1 + 0x88),_Str,sVar10);
      }
      if (*(longlong *)(param_1 + 0x90) != 0) {
        pppuVar13 = *(undefined ****)(param_1 + 0x88);
      }
      local_168 = 0x53;
      param_4 = 0;
      netnode_supset(**(undefined8 **)(param_1 + 0xd8),0xffffffffffffffff);
      pcVar12 = (char *)0x7;
      FUN_13000cc80(plVar1,7);
      pppuVar15 = pppuVar13;
    }
LAB_13000d299:
    for (puVar7 = (undefined8 *)get_first_seg(); puVar7 != (undefined8 *)0x0;
        puVar7 = (undefined8 *)get_next_seg(*puVar7)) {
      set_default_sreg_value(puVar7,0x11,0);
      set_default_sreg_value(puVar7,0x12,0);
      set_default_sreg_value(puVar7,0x13,0);
      set_default_sreg_value(puVar7,0x14,0);
      set_default_sreg_value(puVar7,0xe,0);
      set_default_sreg_value(puVar7,0xf,0);
      set_default_sreg_value(puVar7,5,0xfffe);
      set_default_sreg_value(puVar7,6,0xfff);
      set_default_sreg_value(puVar7,0xb,1);
      set_default_sreg_value(puVar7,10,0);
      set_default_sreg_value(puVar7,0x16,0);
      set_default_sreg_value(puVar7,0x15,0);
      set_default_sreg_value(puVar7,7,0);
      pppuVar15 = (undefined ***)0x1;
      pcVar12 = (char *)0x10;
      set_default_sreg_value(puVar7);
    }
    FUN_13000cfd0("AUTOHIDE REGISTRY\nYou have loaded a file for the Mitsubishi 7900 family processor.\n\nThis processor can be used in two different \'length modes\' : 8-bit and 16-bit.\nIDA allows to specify the encoding mode for every single instruction.\nFor this, IDA uses two virtual segment registers : \n   - rDPReg(1),  - rDPR0(0), rDPR1(0), rDPR2(0), rDPR3(0) \n   - rDT(0),  rPG(0),  rPC(0),  rPS(0)   \n   - fM, used to specify the data length;(0)\n   - fX, used to specify the index register length.(0)\n\nSwitching their state from 0 to 1 will switch the disassembly from 16-bit to 8-bit.\nYou can change their value using the \'change segment register value\' command(the canonical hotkey is Alt-G).\n\nNote : in the real design, those registers are represented as flags in the\nprocessor status register.\n"
                  ,pcVar12,pppuVar15,param_4);
    goto switchD_13000d0cd_caseD_2;
  case 5:
  case 0x56:
    lVar11 = netnode_qsupstr(**(undefined8 **)(param_1 + 0xd8),param_1 + 0x88,0xffffffffffffffff,
                             0x53);
    if (0 < lVar11) {
      FUN_13000cc80((longlong *)(param_1 + 0x80),0);
    }
    goto switchD_13000d0cd_caseD_2;
  case 8:
    if (*param_3 != 0) {
      if ((undefined8 *)param_3[3] != (undefined8 *)0x0) {
        *(undefined8 *)param_3[3] = 1;
      }
      return -1;
    }
    plVar1 = (longlong *)(param_1 + 0x80);
    (**(code **)(*plVar1 + 0x48))(plVar1,local_148);
    uVar8 = 0;
    cVar3 = choose_ioport_device(param_1 + 0x88,local_148);
    puVar14 = &DAT_1300116ec;
    if (cVar3 == '\0') {
      pcVar12 = "";
      if (*(longlong *)(param_1 + 0x90) != 0) {
        pcVar12 = *(char **)(param_1 + 0x88);
      }
      iVar6 = strcmp(pcVar12,"NONE");
      if (iVar6 == 0) {
        FUN_13000e070("No devices are defined in the configuration file %s",local_148,uVar8,param_4)
        ;
      }
    }
    if (*(longlong *)(param_1 + 0x90) == 0) {
      pcVar12 = "";
LAB_13000d578:
      sVar10 = strlen(pcVar12);
      if (sVar10 == 0) {
        *(undefined8 *)(param_1 + 0x90) = 0;
      }
      else {
        FUN_13000ce40((longlong *)(param_1 + 0x88),pcVar12,sVar10);
      }
      if (*(longlong *)(param_1 + 0x90) != 0) {
        puVar14 = *(undefined **)(param_1 + 0x88);
      }
      local_168 = 0x53;
      netnode_supset(**(undefined8 **)(param_1 + 0xd8),0xffffffffffffffff,puVar14,0);
      FUN_13000cc80(plVar1,5);
    }
    else {
      pcVar12 = *(char **)(param_1 + 0x88);
      if (pcVar12 != (char *)0x0) goto LAB_13000d578;
    }
    lVar11 = 1;
    break;
  case 10:
    uVar5 = FUN_130007ee0(*param_3);
    lVar11 = (longlong)(int)CONCAT62(extraout_var,uVar5);
    break;
  case 0xb:
    uVar8 = FUN_13000a440(param_1,(longlong *)*param_3);
    lVar11 = -1;
    if ((int)uVar8 != 0) {
      lVar11 = 1;
    }
    break;
  case 0xc:
    FUN_13000be40(param_1,(longlong *)*param_3);
    lVar11 = 1;
    break;
  case 0xd:
    FUN_13000bd30(param_1,(longlong *)*param_3,&IMAGE_DOS_HEADER_130000000,param_4);
    lVar11 = 1;
    break;
  case 0xe:
    FUN_13000be70(param_1,(longlong *)*param_3,param_3[1]);
    lVar11 = 1;
    break;
  case 0x11:
    thunk_FUN_13000bf90((longlong *)*param_3);
    lVar11 = 1;
    break;
  case 0x12:
    FUN_13000c0f0((longlong *)*param_3);
    lVar11 = 1;
    break;
  case 0x13:
    uVar9 = thunk_FUN_13000c140((longlong *)*param_3,(undefined8 *)param_3[1],
                                &IMAGE_DOS_HEADER_130000000,param_4);
    lVar11 = (uVar9 & 0xff) * 2 + -1;
    break;
  case 0x19:
    set_default_dataseg(*(undefined8 *)(*param_3 + 0x30));
    goto switchD_13000d0cd_caseD_2;
  case 0x5e:
    FUN_13000e120(*param_3);
    goto switchD_13000d0cd_caseD_2;
  case 0x60:
    if ((*(int *)(*(longlong *)((longlong)ThreadLocalStoragePointer + (ulonglong)_tls_index * 8) + 4
                 ) < DAT_130014160) && (FUN_13000e630(&DAT_130014160), DAT_130014160 == -1)) {
      _DAT_130014148 = *(undefined8 *)(param_1 + 0x78);
      _DAT_130014150 = 0x53;
      _DAT_130014158 = 0xffffffffffffffff;
      _Init_thread_footer(&DAT_130014160);
    }
    iVar6 = cvt64_node_supval_for_event(param_3,&DAT_130014148,1);
    lVar11 = (longlong)iVar6;
  }
  return lVar11;
}

