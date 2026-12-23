// requested: append_disp
// resolved: append_disp @ 1000e3ae0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void append_disp(undefined8 param_1,longlong param_2,char param_3)

{
  undefined *puVar1;
  longlong lVar2;
  undefined8 uVar3;
  undefined1 auStack_438 [32];
  undefined1 auStack_418 [1024];
  ulonglong uStack_18;
  
                    /* 0xe3ae0  46  append_disp */
  if (param_2 != 0) {
    uStack_18 = _DAT_101fb7140 ^ (ulonglong)auStack_438;
    if (*(int *)(*(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x18) + 0x18) != 8) {
      param_2 = (longlong)(int)param_2;
    }
    lVar2 = -param_2;
    if (-param_2 < 0) {
      lVar2 = param_2;
    }
    btoa64(auStack_418,0x400,lVar2,0);
    puVar1 = &UNK_101997050;
    uVar3 = 0x2d;
    if (0 < param_2) {
      uVar3 = 0x2b;
    }
    if (param_3 == '\0') {
      puVar1 = &UNK_101994010;
    }
    FUN_10002b590(param_1,puVar1,uVar3,auStack_418);
    FUN_1015efaf0(uStack_18 ^ (ulonglong)auStack_438);
  }
  return;
}

