// requested: 0x130002780
// resolved: FUN_130002780 @ 130002780


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

longlong FUN_130002780(longlong param_1,undefined8 param_2,longlong *param_3,undefined8 param_4)

{
  longlong *plVar1;
  char cVar2;
  undefined2 uVar3;
  int iVar4;
  undefined6 extraout_var;
  undefined8 uVar5;
  ulonglong uVar6;
  size_t sVar7;
  longlong lVar8;
  char *_Str1;
  char *_Str;
  undefined1 auStack_168 [32];
  undefined4 local_148;
  undefined1 local_138 [272];
  ulonglong local_28;
  
  local_28 = DAT_1300080c0 ^ (ulonglong)auStack_168;
  switch(param_2) {
  case 0:
  case 0x5f:
    netnode_check(param_1 + 0x78,"$ m740",0,1);
    goto switchD_1300027c3_caseD_2;
  case 1:
    clr_module_data(DAT_130008140);
  default:
    goto switchD_1300027c3_caseD_2;
  case 4:
    local_148 = CONCAT31(local_148._1_3_,1);
    FUN_130003160(param_1,0,0,0);
    goto switchD_1300027c3_caseD_2;
  case 5:
  case 0x56:
    lVar8 = netnode_qsupstr(**(undefined8 **)(param_1 + 0xd8),param_1 + 0x88,0xffffffffffffffff,0x53
                           );
    if (0 < lVar8) {
      FUN_1300023d0((longlong *)(param_1 + 0x80),0);
    }
    goto switchD_1300027c3_caseD_2;
  case 8:
    if (*param_3 != 0) {
      if ((undefined8 *)param_3[3] != (undefined8 *)0x0) {
        *(undefined8 *)param_3[3] = 1;
      }
      return -1;
    }
    plVar1 = (longlong *)(param_1 + 0x80);
    (**(code **)(*plVar1 + 0x48))(plVar1,local_138);
    uVar5 = 0;
    cVar2 = choose_ioport_device(param_1 + 0x88,local_138);
    _Str1 = "";
    if (cVar2 == '\0') {
      if (*(longlong *)(param_1 + 0x90) != 0) {
        _Str1 = *(char **)(param_1 + 0x88);
      }
      iVar4 = strcmp(_Str1,"NONE");
      if (iVar4 == 0) {
        FUN_1300035b0("No devices are defined in the configuration file %s",local_138,uVar5,param_4)
        ;
      }
    }
    else {
      if (*(longlong *)(param_1 + 0x90) == 0) {
        _Str = "";
      }
      else {
        _Str = *(char **)(param_1 + 0x88);
        if (_Str == (char *)0x0) goto LAB_1300029e2;
      }
      sVar7 = strlen(_Str);
      if (sVar7 == 0) {
        *(undefined8 *)(param_1 + 0x90) = 0;
      }
      else {
        FUN_130002590((longlong *)(param_1 + 0x88),_Str,sVar7);
      }
      if (*(longlong *)(param_1 + 0x90) != 0) {
        _Str1 = *(char **)(param_1 + 0x88);
      }
      local_148 = 0x53;
      netnode_supset(**(undefined8 **)(param_1 + 0xd8),0xffffffffffffffff,_Str1,0);
      FUN_1300023d0(plVar1,7);
    }
LAB_1300029e2:
    lVar8 = 1;
    break;
  case 10:
    uVar3 = FUN_130001010(*param_3);
    lVar8 = (longlong)(int)CONCAT62(extraout_var,uVar3);
    break;
  case 0xb:
    uVar5 = FUN_1300015a0(param_1,(longlong *)*param_3);
    lVar8 = -1;
    if ((int)uVar5 != 0) {
      lVar8 = 1;
    }
    break;
  case 0xc:
    FUN_130001ab0(param_1,(longlong *)*param_3);
    lVar8 = 1;
    break;
  case 0xd:
    FUN_1300019d0(param_1,(longlong *)*param_3,&IMAGE_DOS_HEADER_130000000,param_4);
    lVar8 = 1;
    break;
  case 0xe:
    FUN_130001ae0(param_1,(longlong *)*param_3,param_3[1]);
    lVar8 = 1;
    break;
  case 0x11:
    FUN_130001bf0((longlong *)*param_3);
    lVar8 = 1;
    break;
  case 0x13:
    uVar6 = FUN_130001c90((longlong *)*param_3,param_3[1]);
    lVar8 = (uVar6 & 0xff) * 2 + -1;
    break;
  case 0x5e:
    FUN_130003660(*param_3);
switchD_1300027c3_caseD_2:
    lVar8 = 0;
    break;
  case 0x60:
    if ((*(int *)(*(longlong *)((longlong)ThreadLocalStoragePointer + (ulonglong)_tls_index * 8) + 4
                 ) < DAT_130008160) && (FUN_130003ac0(&DAT_130008160), DAT_130008160 == -1)) {
      _DAT_130008148 = *(undefined8 *)(param_1 + 0x78);
      _DAT_130008158 = 0xffffffffffffffff;
      _DAT_130008150 = 0x53;
      _Init_thread_footer(&DAT_130008160);
    }
    iVar4 = cvt64_node_supval_for_event(param_3,&DAT_130008148,1);
    lVar8 = (longlong)iVar4;
  }
  return lVar8;
}

