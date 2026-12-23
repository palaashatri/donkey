// requested: 0x130006160
// resolved: FUN_130006160 @ 130006160


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

ulonglong FUN_130006160(longlong param_1,longlong param_2,longlong *param_3,
                       IMAGE_DOS_HEADER *param_4)

{
  char cVar1;
  undefined8 *puVar2;
  code *pcVar3;
  char *pcVar4;
  longlong lVar5;
  undefined2 uVar6;
  int iVar7;
  longlong lVar8;
  size_t _Size;
  char *pcVar9;
  longlong lVar10;
  longlong *plVar11;
  undefined6 extraout_var;
  undefined8 uVar12;
  ulonglong uVar13;
  char *_Str1;
  ulonglong *puVar14;
  undefined1 auStackY_98 [32];
  char *local_68;
  longlong local_60;
  undefined8 local_58;
  char local_48 [16];
  ulonglong local_38;
  
  local_38 = DAT_1300100c0 ^ (ulonglong)auStackY_98;
  if (1000 < param_2) {
    if (param_2 != 0x3e9) {
      if (param_2 == 0x3ef) {
        uVar13 = FUN_130003f70(param_1,*param_3,param_3[1],*(uint *)(param_3 + 2),
                               (undefined *)param_3[4],param_3[5]);
        return uVar13 & 0xff;
      }
      if (param_2 == 0x3f0) {
        uVar13 = FUN_130004160(param_1,(undefined8 *)*param_3,(undefined4 *)param_3[1],
                               (char *)param_3[2]);
        return (uVar13 & 0xff) * 2 - 1;
      }
      goto switchD_1300061c6_caseD_3;
    }
    puVar14 = (ulonglong *)*param_3;
    uVar13 = FUN_130003e20(param_1,param_3[1]);
LAB_13000655c:
    *puVar14 = uVar13;
    goto LAB_13000655f;
  }
  if (param_2 == 1000) {
    puVar14 = (ulonglong *)*param_3;
    uVar13 = FUN_130004770(param_1,param_3[1],(undefined *)param_3[3],param_3[4]);
    goto LAB_13000655c;
  }
  switch(param_2) {
  case 0:
  case 0x5f:
    netnode_check(param_1 + 0x78,"$ z80",0,1);
    uVar13 = 0;
    break;
  case 1:
    clr_module_data(DAT_130010140);
    uVar13 = 0;
    break;
  case 2:
    FUN_130006cb0(param_1,(int)*param_3);
    uVar13 = 0;
    break;
  default:
    goto switchD_1300061c6_caseD_3;
  case 4:
    plVar11 = FUN_130005f30((longlong *)&local_68);
    pcVar9 = "";
    if (plVar11[1] != 0) {
      pcVar9 = (char *)*plVar11;
    }
    iVar7 = strcmp(pcVar9,"z180");
    if (local_68 != (char *)0x0) {
      local_60 = 0;
      qfree();
    }
    if (iVar7 == 0) {
      FUN_130005d00(param_1,2);
      return 0;
    }
    goto switchD_1300061c6_caseD_3;
  case 5:
  case 0x56:
    lVar10 = *(longlong *)(param_1 + 0x10);
    lVar8 = getinf_buf(1,local_48,0x10);
    if (lVar8 == 0) {
      local_48[0] = '\0';
    }
    local_68 = (char *)0x0;
    local_60 = 0;
    local_58 = 0;
    _Size = strlen(local_48);
    lVar8 = _Size + 1;
    pcVar9 = (char *)0x0;
    if (lVar8 != 0) {
      pcVar9 = (char *)qvector_reserve(&local_68,0,lVar8,1);
      local_68 = pcVar9;
    }
    local_60 = lVar8;
    memmove(pcVar9,local_48,_Size);
    lVar5 = local_60;
    pcVar4 = local_68;
    local_68[_Size] = '\0';
    lVar8 = 0;
    puVar2 = *(undefined8 **)(lVar10 + 0x18);
    pcVar9 = (char *)*puVar2;
    while( true ) {
      if (pcVar9 == (char *)0x0) {
        if (*under_debugger_exref == (code)0x0) {
                    /* WARNING: Subroutine does not return */
          interr(0x2860);
        }
        pcVar3 = (code *)swi(3);
        uVar13 = (*pcVar3)();
        return uVar13;
      }
      if (*pcVar9 == '-') {
        pcVar9 = pcVar9 + 1;
      }
      _Str1 = "";
      if (lVar5 != 0) {
        _Str1 = pcVar4;
      }
      iVar7 = strcmp(_Str1,pcVar9);
      if (iVar7 == 0) break;
      lVar8 = lVar8 + 1;
      pcVar9 = (char *)puVar2[lVar8];
    }
    if (pcVar4 != (char *)0x0) {
      local_60 = 0;
      qfree(pcVar4);
    }
    FUN_130006cb0(param_1,(int)lVar8);
    lVar10 = netnode_qsupstr(**(undefined8 **)(param_1 + 0xd8),param_1 + 0x88,0xffffffffffffffff,
                             0x53);
    if (0 < lVar10) {
      FUN_130005a80((longlong *)(param_1 + 0x80),0);
      return 0;
    }
switchD_1300061c6_caseD_3:
    uVar13 = 0;
    break;
  case 8:
    if (*param_3 != 0) {
      if ((undefined8 *)param_3[3] != (undefined8 *)0x0) {
        *(undefined8 *)param_3[3] = 1;
      }
      return 0xffffffffffffffff;
    }
    FUN_130005d00(param_1,0);
    goto LAB_13000655f;
  case 10:
    uVar6 = FUN_1300019e0(param_1,*param_3);
    uVar13 = (ulonglong)(int)CONCAT62(extraout_var,uVar6);
    break;
  case 0xb:
    uVar12 = FUN_130004280(param_1,(ulonglong *)*param_3);
    uVar13 = 0xffffffffffffffff;
    if ((int)uVar12 != 0) {
      uVar13 = 1;
    }
    break;
  case 0xc:
    FUN_130004dd0(param_1,(longlong *)*param_3);
    goto LAB_13000655f;
  case 0xd:
    FUN_130004cc0(param_1,(longlong *)*param_3,&IMAGE_DOS_HEADER_130000000,param_4);
    goto LAB_13000655f;
  case 0xe:
    FUN_130004e20(param_1,(longlong *)*param_3,param_3[1],param_4);
    goto LAB_13000655f;
  case 0x11:
    FUN_1300050f0((longlong *)*param_3);
LAB_13000655f:
    uVar13 = 1;
    break;
  case 0x13:
    uVar13 = thunk_FUN_130005170((longlong *)*param_3,(undefined1 *)param_3[1],
                                 &IMAGE_DOS_HEADER_130000000,param_4);
    uVar13 = (uVar13 & 0xff) * 2 - 1;
    break;
  case 0x2f:
    cVar1 = *(char *)(*param_3 + 1);
    if ((((cVar1 == '\0') || (cVar1 == '\x01')) || (cVar1 == '\x03')) || (uVar13 = 1, cVar1 == '\b')
       ) {
      uVar13 = 0xffffffffffffffff;
    }
    break;
  case 0x5e:
    FUN_130007080(*param_3);
    uVar13 = 0;
    break;
  case 0x60:
    if ((*(int *)(*(longlong *)((longlong)ThreadLocalStoragePointer + (ulonglong)_tls_index * 8) + 4
                 ) < DAT_130010160) && (FUN_1300075b0(&DAT_130010160), DAT_130010160 == -1)) {
      _DAT_130010148 = *(undefined8 *)(param_1 + 0x78);
      _DAT_130010150 = 0x53;
      _DAT_130010158 = 0xffffffffffffffff;
      _Init_thread_footer(&DAT_130010160);
    }
    iVar7 = cvt64_node_supval_for_event(param_3,&DAT_130010148,1);
    uVar13 = (ulonglong)iVar7;
  }
  return uVar13;
}

