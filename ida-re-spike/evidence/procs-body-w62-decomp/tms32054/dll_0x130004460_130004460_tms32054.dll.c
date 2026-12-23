// requested: 0x130004460
// resolved: FUN_130004460 @ 130004460


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

void FUN_130004460(longlong param_1,longlong *param_2,longlong param_3,longlong param_4)

{
  uint uVar1;
  longlong lVar2;
  undefined1 auStack_f8 [32];
  undefined1 *local_d8;
  undefined *local_d0;
  undefined1 local_c8 [144];
  ulonglong local_38;
  
  local_38 = DAT_13000e0c0 ^ (ulonglong)auStack_f8;
  uVar1 = 0x2d;
  if (-1 < param_4) {
    uVar1 = 0x20;
  }
  lVar2 = -param_4;
  if (-1 < param_4) {
    lVar2 = param_4;
  }
  btoa64(local_c8,0x88,lVar2,0);
  local_d0 = &DAT_13000a904;
  if (*(longlong *)(param_3 + 0x18) != 0) {
    local_d0 = *(undefined **)(param_3 + 0x10);
  }
  local_d8 = local_c8;
  FUN_130005210(param_2,&DAT_13000a8e8,*(undefined8 *)(*(longlong *)(param_1 + 0x18) + 0xa8),
                (ulonglong)uVar1);
  return;
}

