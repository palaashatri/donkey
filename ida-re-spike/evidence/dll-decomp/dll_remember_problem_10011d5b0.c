// requested: remember_problem
// resolved: remember_problem @ 10011d5b0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void remember_problem(byte param_1,undefined8 param_2,longlong param_3)

{
  undefined8 *puVar1;
  undefined8 uVar2;
  ulonglong uVar3;
  undefined *puVar4;
  undefined1 auStack_488 [32];
  undefined8 uStack_468;
  undefined4 uStack_460;
  undefined8 auStack_458 [2];
  undefined1 auStack_448 [1024];
  ulonglong uStack_48;
  
                    /* 0x11d5b0  1556  remember_problem */
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)auStack_488;
  uVar3 = (ulonglong)param_1;
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  if ((_debug & 0x800) != 0) {
    if ((byte)(param_1 - 1) < 0x10) {
      puVar4 = *(undefined **)(&UNK_101998dc0 + uVar3 * 0x18);
    }
    else {
      puVar4 = &UNK_101999390;
    }
    FUN_10004bc80(&UNK_101999398,param_2,puVar4,param_3);
  }
  if (param_1 != 6) {
    uVar2 = FUN_10006ac40(puVar1,param_2);
    uStack_460 = 0x41;
    auStack_458[0] = 1;
    uStack_468 = 8;
    func_0x0001003639d0(puVar1 + uVar3 + 0x108,*puVar1,uVar2,auStack_458);
    if (param_3 != 0) {
      uStack_460 = 0x53;
      uStack_468 = 0;
      func_0x0001003639d0(puVar1 + uVar3 + 0x108,*puVar1,uVar2,param_3);
    }
    if ((&UNK_101998dd0)[uVar3 * 0x18] == '\0') {
      FUN_1000e3840(puVar1,auStack_448,0x400,param_2);
      if (param_1 == 8) {
        if ((_debug & 0x2000) != 0) {
          FUN_10004bc80(&UNK_1019986e8,auStack_448,_UNK_101998e88);
        }
      }
      else {
        FUN_10004bc80(&UNK_1019986e8,auStack_448,*(undefined8 *)(&UNK_101998dc8 + uVar3 * 0x18));
      }
    }
  }
  FUN_1015efaf0(uStack_48 ^ (ulonglong)auStack_488);
  return;
}

