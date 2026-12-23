// FUN_130009f50 @ 130009f50


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

void FUN_130009f50(longlong param_1,longlong *param_2,char param_3)

{
  byte bVar1;
  byte *pbVar2;
  longlong lVar3;
  longlong lVar4;
  int iVar5;
  undefined1 auStack_68 [32];
  byte local_48 [3];
  undefined1 uStack_45;
  byte abStack_44 [12];
  ulonglong local_38;
  
  local_38 = DAT_1300160c0 ^ (ulonglong)auStack_68;
  if (((*(longlong *)(*(longlong *)(param_1 + 0x18) + 0x90) != 0) &&
      (((uint)param_2[0x5a] & 0x600) == 0x400)) && ((param_2[0x5a] & 0xf0000000U) == 0xa0000000)) {
    if (param_3 != '\0') {
      return;
    }
    iVar5 = 0;
    lVar3 = 0;
    lVar4 = param_2[2];
    do {
      bVar1 = get_byte(lVar4);
      local_48[lVar3] = bVar1;
      lVar3 = lVar3 + 1;
      lVar4 = lVar4 + 1;
    } while (lVar3 < 0xc);
    if ((((local_48[0] & 0x30) != 0) || (local_48[2] != '\0')) ||
       (((_uStack_45 & 0xf0) != 0 || (pbVar2 = abStack_44, 9 < ((byte)_uStack_45 & 0xf)))))
    goto LAB_13000a0c1;
    do {
      bVar1 = *pbVar2;
      if ((0x90 < (bVar1 & 0xf0)) || (pbVar2 = pbVar2 + 1, 9 < (bVar1 & 0xf))) goto LAB_13000a0c1;
      iVar5 = iVar5 + 1;
    } while (iVar5 < 8);
    if ((local_48[0] & 0xf) == 0) {
      if (local_48[1] == 0) goto LAB_13000a07a;
    }
    else if (9 < (local_48[0] & 0xf)) goto LAB_13000a0c1;
    if (((local_48[1] & 0xf0) < 0x91) && ((local_48[1] & 0xf) < 10)) {
LAB_13000a07a:
      (**(code **)(*param_2 + 0x30))
                (param_2,*(undefined8 *)(*(longlong *)(param_1 + 0x18) + 0x90),0x1b);
      (**(code **)(*param_2 + 0x28))(param_2,param_2 + 3,8);
      FUN_130009990(param_2,local_48);
      (**(code **)(*param_2 + 0x78))(param_2,0xffffffff);
      return;
    }
  }
LAB_13000a0c1:
  (**(code **)(*param_2 + 0x150))(param_2,param_3);
  return;
}

