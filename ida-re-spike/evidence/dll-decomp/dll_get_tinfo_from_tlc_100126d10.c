// requested: get_tinfo_from_tlc
// resolved: get_tinfo_from_tlc @ 100126d10


undefined8
get_tinfo_from_tlc(longlong param_1,undefined8 *param_2,longlong param_3,undefined4 param_4)

{
  undefined8 uVar1;
  longlong lVar2;
  longlong lVar3;
  
                    /* 0x126d10  818  get_tinfo_from_tlc */
  uVar1 = FUN_100123470(*(undefined8 *)(lRam0000000101fddb40 + 0x658),param_3);
  lVar2 = FUN_1001232c0(uVar1,param_3,param_4,1);
  uVar1 = 0;
  if (lVar2 != 0) {
    if (param_1 != 0) {
      copy_tinfo_t(param_1,lVar2 + 0x58);
      if (*(char *)(param_3 + 0x3a) != '\0') {
        clear_tinfo_t();
      }
    }
    if ((param_2 != (undefined8 *)0x0) && (param_2 != (undefined8 *)(lVar2 + 8))) {
      lVar3 = *(longlong *)(lVar2 + 0x10) + -1;
      if (*(longlong *)(lVar2 + 0x10) == 0) {
        lVar3 = 0;
      }
      if (lVar3 == 0) {
        param_2[1] = 0;
      }
      else {
        FUN_10002b4d0(param_2,*(undefined8 *)(lVar2 + 8));
      }
    }
    uVar1 = 1;
  }
  return uVar1;
}

