// requested: 0x130003920
// resolved: FUN_130003920 @ 130003920


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

longlong FUN_130003920(longlong param_1,longlong param_2,longlong *param_3,undefined8 param_4)

{
  longlong *plVar1;
  undefined2 uVar2;
  uint uVar3;
  int iVar4;
  ulonglong uVar5;
  undefined8 *puVar6;
  undefined6 extraout_var;
  undefined8 uVar7;
  ulonglong uVar8;
  size_t sVar9;
  longlong lVar10;
  char *pcVar11;
  char *_Str;
  IMAGE_DOS_HEADER *pIVar12;
  undefined1 auStack_108 [32];
  word *local_e8;
  undefined4 local_e0;
  IMAGE_DOS_HEADER local_d8;
  ulonglong local_38;
  
  local_38 = DAT_13000b100 ^ (ulonglong)auStack_108;
  if (3000 < param_2) goto switchD_13000397c_caseD_2;
  if (param_2 == 3000) {
    *(int *)(param_1 + 0x140) = (int)*param_3;
    *(char *)(param_1 + 0x15c) = (char)param_3[1];
    *(undefined1 *)(param_1 + 0x15d) = 1;
    goto switchD_13000397c_caseD_2;
  }
  pIVar12 = &IMAGE_DOS_HEADER_130000000;
  switch(param_2) {
  case 0:
    netnode_check(param_1 + 0x78,"$ atmel",0,1);
    hook_event_listener(3,param_1 + 0xe8,&LPH,0);
    *(code **)(param_1 + 0x120) = FUN_1300033a0;
    uVar2 = register_custom_fixup();
    *(undefined2 *)(param_1 + 0x138) = uVar2;
    uVar3 = register_custom_refinfo(&DAT_1300084b0);
    *(uint *)(param_1 + 0x13c) = uVar3;
    *(uint *)(param_1 + 0x118) = uVar3 | 0x40;
    lVar10 = 0;
    break;
  case 1:
    *(undefined4 *)(param_1 + 0x118) = 0x40;
    unregister_custom_refinfo(*(undefined4 *)(param_1 + 0x13c));
    unregister_custom_fixup(*(undefined2 *)(param_1 + 0x138));
    unhook_event_listener(3,param_1 + 0xe8);
    FUN_130003540((longlong *)(param_1 + 0xa0));
    clr_module_data(DAT_13000b180);
    lVar10 = 0;
    break;
  default:
    goto switchD_13000397c_caseD_2;
  case 4:
    puVar6 = (undefined8 *)get_first_seg();
    if (puVar6 != (undefined8 *)0x0) {
      if (*(int *)(param_1 + 0x140) == 0) {
        set_segm_name(puVar6,&DAT_130008700,0);
      }
      local_d8._0_8_ = ea2node(*puVar6);
      pIVar12 = &local_d8;
      param_4 = 8;
      param_2 = -1;
      local_e8 = (word *)CONCAT44(local_e8._4_4_,0x41);
      netnode_supset(*(undefined8 *)(param_1 + 0x78));
    }
    if (((*(int *)(param_1 + 0x140) == 0) ||
        (uVar7 = FUN_1300047d0(param_1,param_2,pIVar12,param_4), (char)uVar7 == '\0')) &&
       (FUN_130004af0(param_1,4,pIVar12,param_4), *(int *)(param_1 + 0x140) == 0)) {
      lVar10 = getinf();
      uVar8 = lVar10 + 0xfffffU & 0xfffffffffff00000;
      if ((*(int *)(param_1 + 0x158) != 0) &&
         (lVar10 = FUN_130003350(0,"*.bin","Please enter the binary EEPROM image file",param_4),
         lVar10 != 0)) {
        local_e0 = 0;
        local_e8 = (word *)&DAT_13000802c;
        add_segm(uVar8 >> 4,uVar8,*(uint *)(param_1 + 0x158) + uVar8,"EEPROM");
        lVar10 = open_linput(lVar10,0);
        if (lVar10 != 0) {
          uVar5 = qlsize(lVar10);
          local_e8 = (word *)((ulonglong)local_e8 & 0xffffffff00000000);
          if (*(uint *)(param_1 + 0x158) < uVar5) {
            uVar5 = (ulonglong)*(uint *)(param_1 + 0x158);
          }
          file2base(lVar10,0,uVar8,uVar5 + uVar8);
          close_linput(lVar10);
          return 0;
        }
      }
    }
    goto switchD_13000397c_caseD_2;
  case 5:
  case 0x56:
    lVar10 = netnode_qsupstr(**(undefined8 **)(param_1 + 0xd8),param_1 + 0x88,0xffffffffffffffff,
                             0x53);
    if (0 < lVar10) {
      FUN_130003190((longlong *)(param_1 + 0x80),0);
    }
    puVar6 = (undefined8 *)get_segm_by_name(&DAT_1300086f4);
    if (puVar6 != (undefined8 *)0x0) {
      *(undefined8 *)(param_1 + 0x148) = *puVar6;
      return 0;
    }
    goto switchD_13000397c_caseD_2;
  case 8:
    pcVar11 = (char *)param_3[2];
    puVar6 = (undefined8 *)param_3[3];
    lVar10 = param_3[4];
    if ((char *)*param_3 == (char *)0x0) {
      FUN_130004af0(param_1,4,&IMAGE_DOS_HEADER_130000000,param_4);
      return 1;
    }
    iVar4 = strcmp((char *)*param_3,"AVR_MCPU");
    if (iVar4 == 0) {
      if ((int)param_3[1] == 1) {
        if ((pcVar11 == (char *)0x0) || (sVar9 = strlen(pcVar11), sVar9 == 0)) {
          *(undefined8 *)(param_1 + 0x90) = 0;
        }
        else {
          FUN_130002130((longlong *)(param_1 + 0x88),pcVar11,sVar9);
        }
        if ((char)lVar10 != '\0') {
          pcVar11 = "";
          if (*(longlong *)(param_1 + 0x90) == 0) {
            _Str = "";
          }
          else {
            _Str = *(char **)(param_1 + 0x88);
            if (_Str == (char *)0x0) {
              return 1;
            }
          }
          sVar9 = strlen(_Str);
          if (sVar9 == 0) {
            *(undefined8 *)(param_1 + 0x90) = 0;
          }
          else {
            FUN_130002130((longlong *)(param_1 + 0x88),_Str,sVar9);
          }
          if (*(longlong *)(param_1 + 0x90) != 0) {
            pcVar11 = *(char **)(param_1 + 0x88);
          }
          local_e8 = (word *)CONCAT44(local_e8._4_4_,0x53);
          netnode_supset(**(undefined8 **)(param_1 + 0xd8),0xffffffffffffffff,pcVar11,0);
          FUN_130003190((longlong *)(param_1 + 0x80),0);
        }
        return 1;
      }
      uVar7 = 2;
    }
    else {
      uVar7 = 1;
    }
    if (puVar6 != (undefined8 *)0x0) {
      *puVar6 = uVar7;
    }
    lVar10 = -1;
    break;
  case 10:
    uVar2 = FUN_130001010(param_1,*param_3);
    lVar10 = (longlong)(int)CONCAT62(extraout_var,uVar2);
    break;
  case 0xb:
    uVar7 = FUN_130001b30(param_1,(longlong *)*param_3);
    lVar10 = -1;
    if ((int)uVar7 != 0) {
      lVar10 = 1;
    }
    break;
  case 0xc:
    FUN_130002260(param_1,(longlong *)*param_3);
    lVar10 = 1;
    break;
  case 0xd:
    FUN_1300021a0(param_1,(longlong *)*param_3);
    lVar10 = 1;
    break;
  case 0xe:
    FUN_130002290(param_1,(longlong *)*param_3,param_3[1]);
    lVar10 = 1;
    break;
  case 0xf:
    _guard_check_icall();
    lVar10 = 1;
    break;
  case 0x11:
    FUN_130002500((longlong *)*param_3);
    lVar10 = 1;
    break;
  case 0x13:
    uVar8 = thunk_FUN_130002640((longlong *)*param_3,(undefined1 *)param_3[1]);
    lVar10 = (uVar8 & 0xff) * 2 + -1;
    break;
  case 0x15:
    plVar1 = (longlong *)*param_3;
    lVar10 = netnode_altval(*(undefined8 *)(param_1 + 0x78),plVar1[2],0x141);
    if (lVar10 != 0) {
      btoa64(&local_d8.e_sp,0x88,plVar1[2],0);
      local_e8 = &local_d8.e_sp;
      FUN_130002480(plVar1);
      return 0;
    }
switchD_13000397c_caseD_2:
    lVar10 = 0;
    break;
  case 0x5e:
    FUN_130005140(*param_3);
    lVar10 = 0;
    break;
  case 0x5f:
    netnode_check(param_1 + 0x78,"$ atmel",0,1);
    lVar10 = 0;
    break;
  case 0x60:
    if ((*(int *)(*(longlong *)((longlong)ThreadLocalStoragePointer + (ulonglong)_tls_index * 8) + 4
                 ) < DAT_13000b1f0) && (FUN_130005710(&DAT_13000b1f0), DAT_13000b1f0 == -1)) {
      _DAT_13000b190 = *(undefined8 *)(param_1 + 0x78);
      _DAT_13000b1a0 = 0xffffffffffffffff;
      _DAT_13000b198 = 0x53;
      _DAT_13000b1a8 = *(undefined8 *)(param_1 + 0x78);
      _DAT_13000b1b0 = 0x2241;
      _DAT_13000b1b8 = 0xffffffffffffffff;
      _DAT_13000b1c0 = *(undefined8 *)(param_1 + 0x78);
      _DAT_13000b1c8 = 0x241;
      _DAT_13000b1d0 = 0;
      _DAT_13000b1d8 = *(undefined8 *)(param_1 + 0x78);
      _DAT_13000b1e0 = 0x1066;
      _DAT_13000b1e8 = 0;
      _Init_thread_footer(&DAT_13000b1f0);
    }
    iVar4 = cvt64_node_supval_for_event(param_3,&DAT_13000b190,4);
    lVar10 = (longlong)iVar4;
  }
  return lVar10;
}

