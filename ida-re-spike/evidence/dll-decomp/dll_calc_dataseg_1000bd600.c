// requested: calc_dataseg
// resolved: calc_dataseg @ 1000bd600


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void calc_dataseg(longlong param_1,undefined4 param_2,int param_3)

{
  longlong lVar1;
  char cVar2;
  undefined8 uVar3;
  undefined1 auStack_68 [32];
  undefined1 auStack_48 [32];
  ulonglong uStack_28;
  
                    /* 0xbd600  125  calc_dataseg */
  uStack_28 = _DAT_101fb7140 ^ (ulonglong)auStack_68;
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  uVar3 = FUN_10006d8f0(lVar1,*(undefined8 *)(param_1 + 0x10),0);
  cVar2 = is_off(uVar3,param_2);
  if (cVar2 == '\0') {
    if (param_3 != *(int *)(*(longlong *)(lVar1 + 0x10) + 0x50)) {
      if (param_3 == -1) {
        param_3 = *(int *)(*(longlong *)(lVar1 + 0x10) + 0x54);
      }
      uVar3 = FUN_100107900(lVar1,*(undefined8 *)(param_1 + 0x10),param_3,0);
      uVar3 = func_0x00010017a590(lVar1,uVar3);
      FUN_1000835f0(lVar1,uVar3);
    }
  }
  else {
    get_refinfo(auStack_48,*(undefined8 *)(param_1 + 0x10),param_2);
  }
  FUN_1015efaf0(uStack_28 ^ (ulonglong)auStack_68);
  return;
}

