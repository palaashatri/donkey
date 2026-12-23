// requested: 0x130002340
// resolved: FUN_130002340 @ 130002340


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

longlong FUN_130002340(longlong param_1,undefined8 param_2,longlong *param_3)

{
  undefined8 *puVar1;
  code *pcVar2;
  char *pcVar3;
  longlong lVar4;
  undefined2 uVar5;
  int iVar6;
  longlong lVar7;
  size_t _Size;
  char *pcVar8;
  undefined6 extraout_var;
  undefined8 uVar9;
  ulonglong uVar10;
  longlong lVar11;
  char *_Str1;
  undefined1 auStack_88 [32];
  char *local_68;
  longlong local_60;
  undefined8 local_58;
  char local_48 [16];
  ulonglong local_38;
  
  local_38 = DAT_1300070c0 ^ (ulonglong)auStack_88;
  switch(param_2) {
  case 2:
    iVar6 = (int)*param_3;
    goto LAB_130002485;
  default:
    goto switchD_130002397_caseD_3;
  case 10:
    uVar5 = FUN_130001010(param_1,*param_3);
    lVar11 = (longlong)(int)CONCAT62(extraout_var,uVar5);
    break;
  case 0xb:
    uVar9 = FUN_130001460(param_1,(ulonglong *)*param_3);
    lVar11 = -1;
    if ((int)uVar9 != 0) {
      lVar11 = 1;
    }
    break;
  case 0xc:
    FUN_130001b50(param_1,(longlong *)*param_3);
    lVar11 = 1;
    break;
  case 0xd:
    FUN_1300018e0(param_1,(longlong *)*param_3,&IMAGE_DOS_HEADER_130000000,param_3);
    lVar11 = 1;
    break;
  case 0xe:
    FUN_130002040(param_1,(longlong *)*param_3,param_3[1]);
    lVar11 = 1;
    break;
  case 0x11:
    FUN_130001ce0((longlong *)*param_3);
    lVar11 = 1;
    break;
  case 0x13:
    uVar10 = thunk_FUN_130001d50((longlong *)*param_3,(undefined1 *)param_3[1],
                                 &IMAGE_DOS_HEADER_130000000,param_3);
    lVar11 = (uVar10 & 0xff) * 2 + -1;
    break;
  case 0x56:
    lVar11 = *(longlong *)(param_1 + 0x10);
    lVar7 = getinf_buf(1,local_48,0x10);
    if (lVar7 == 0) {
      local_48[0] = '\0';
    }
    local_68 = (char *)0x0;
    local_60 = 0;
    local_58 = 0;
    _Size = strlen(local_48);
    lVar7 = _Size + 1;
    pcVar8 = (char *)0x0;
    if (lVar7 != 0) {
      pcVar8 = (char *)qvector_reserve(&local_68,0,lVar7,1);
      local_68 = pcVar8;
    }
    local_60 = lVar7;
    memmove(pcVar8,local_48,_Size);
    lVar4 = local_60;
    pcVar3 = local_68;
    local_68[_Size] = '\0';
    lVar7 = 0;
    puVar1 = *(undefined8 **)(lVar11 + 0x18);
    pcVar8 = (char *)*puVar1;
    while( true ) {
      if (pcVar8 == (char *)0x0) {
        if (*under_debugger_exref == (code)0x0) {
                    /* WARNING: Subroutine does not return */
          interr(0x2860);
        }
        pcVar2 = (code *)swi(3);
        lVar11 = (*pcVar2)();
        return lVar11;
      }
      if (*pcVar8 == '-') {
        pcVar8 = pcVar8 + 1;
      }
      _Str1 = "";
      if (lVar4 != 0) {
        _Str1 = pcVar3;
      }
      iVar6 = strcmp(_Str1,pcVar8);
      if (iVar6 == 0) break;
      lVar7 = lVar7 + 1;
      pcVar8 = (char *)puVar1[lVar7];
    }
    if (pcVar3 != (char *)0x0) {
      local_60 = 0;
      qfree(pcVar3);
    }
    iVar6 = (int)lVar7;
LAB_130002485:
    *(bool *)(param_1 + 0x78) = iVar6 != 0;
switchD_130002397_caseD_3:
    lVar11 = 0;
  }
  return lVar11;
}

