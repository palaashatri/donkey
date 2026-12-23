// requested: 0x1300058a0
// resolved: FUN_1300058a0 @ 1300058a0


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

void FUN_1300058a0(longlong *param_1,undefined1 param_2)

{
  longlong lVar1;
  char *pcVar2;
  int iVar3;
  undefined4 uVar4;
  longlong lVar5;
  char *_Str1;
  undefined8 uVar6;
  undefined1 auStack_118 [32];
  undefined1 *local_f8;
  longlong local_e8 [3];
  char *local_d0;
  longlong local_c8;
  undefined8 local_c0;
  undefined1 local_b8 [144];
  ulonglong local_28;
  
  local_28 = DAT_130010940 ^ (ulonglong)auStack_118;
  lVar1 = param_1[2];
  lVar5 = getseg(lVar1);
  if (lVar5 != 0) {
    local_d0 = (char *)0x0;
    local_c8 = 0;
    local_c0 = 0;
    lVar5 = get_segm_name(&local_d0,lVar5,0);
    pcVar2 = local_d0;
    if (0 < lVar5) {
      _Str1 = "";
      if (local_c8 != 0) {
        _Str1 = local_d0;
      }
      iVar3 = strcmp(_Str1,".bss");
      if (iVar3 == 0) {
        local_e8[0] = 0;
        local_e8[1] = 0;
        local_e8[2] = 0;
        uVar6 = 0;
        lVar5 = get_ea_name(local_e8,lVar1,3);
        if (lVar5 < 1) {
          FUN_130006ca0(local_e8,&DAT_13000d2b0,lVar1,uVar6);
        }
        uVar4 = get_radix(param_1[0x5a],0);
        lVar5 = get_item_end(lVar1);
        btoa64(local_b8,0x88,lVar5 - lVar1,uVar4);
        *(uint *)(param_1 + 0x12) = *(uint *)(param_1 + 0x12) | 0x2000;
        local_f8 = local_b8;
        FUN_130005b40(param_1);
        if (local_e8[0] != 0) {
          local_e8[1] = 0;
          qfree();
          local_e8[0] = 0;
          local_e8[2] = 0;
        }
        if (local_d0 == (char *)0x0) {
          return;
        }
        local_c8 = 0;
        qfree();
        return;
      }
    }
    if (pcVar2 != (char *)0x0) {
      local_c8 = 0;
      qfree(pcVar2);
    }
  }
  (**(code **)(*param_1 + 0x150))(param_1,param_2);
  return;
}

