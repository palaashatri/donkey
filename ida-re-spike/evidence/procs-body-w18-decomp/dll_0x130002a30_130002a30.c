// requested: 0x130002a30
// resolved: FUN_130002a30 @ 130002a30


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

void FUN_130002a30(longlong param_1,longlong *param_2,undefined8 param_3)

{
  longlong lVar1;
  longlong lVar2;
  undefined1 auStack_118 [32];
  undefined1 *local_f8;
  longlong local_e8 [4];
  undefined1 local_c8 [144];
  ulonglong local_38;
  
  local_38 = DAT_13000a0c0 ^ (ulonglong)auStack_118;
  local_e8[0] = 0;
  local_e8[1] = 0;
  local_e8[2] = 0;
  get_segm_name(local_e8,param_3,1);
  FUN_130002670(param_2);
  lVar1 = param_2[2];
  lVar2 = get_segm_para(param_3);
  if (lVar1 - lVar2 != 0) {
    btoa64(local_c8,0x88,lVar1 - lVar2,0);
    local_f8 = local_c8;
    FUN_130002670(param_2);
  }
  if (local_e8[0] != 0) {
    local_e8[1] = 0;
    qfree();
  }
  return;
}

