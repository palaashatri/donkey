// FUN_1300105f0 @ 1300105f0


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

undefined2 FUN_1300105f0(longlong param_1,undefined8 param_2)

{
  bool bVar1;
  undefined2 uVar2;
  int iVar3;
  longlong lVar4;
  undefined1 *puVar5;
  undefined1 auStack_68 [32];
  undefined4 local_48;
  undefined2 local_38;
  undefined1 *local_30;
  undefined1 local_28 [24];
  ulonglong local_10;
  
  local_10 = DAT_130078d00 ^ (ulonglong)auStack_68;
  local_48 = 0x146;
  lVar4 = netnode_supval(*(undefined8 *)(param_1 + 0xb0),param_2,local_28,0x12);
  if (lVar4 < 1) {
    bVar1 = false;
  }
  else {
    local_30 = local_28;
    puVar5 = local_28 + lVar4;
    iVar3 = unpack_dd(&local_30,puVar5);
    if (iVar3 == 1) {
      uVar2 = unpack_dw(&local_30,puVar5);
      unpack_dq(&local_30,puVar5);
      local_38 = uVar2;
    }
    bVar1 = iVar3 == 1;
  }
  uVar2 = 0xffff;
  if (bVar1) {
    uVar2 = local_38;
  }
  return uVar2;
}

