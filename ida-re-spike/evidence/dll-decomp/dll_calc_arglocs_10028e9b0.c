// requested: calc_arglocs
// resolved: calc_arglocs @ 10028e9b0


bool calc_arglocs(longlong param_1)

{
  byte bVar1;
  undefined1 uVar2;
  uint uVar3;
  longlong lVar4;
  longlong *plVar5;
  
                    /* 0x28e9b0  121  calc_arglocs */
  bVar1 = *(byte *)(param_1 + 0x58) & 0xf0;
  if (bVar1 == 0xc0) {
    uVar3 = *(uint *)(param_1 + 0x1c);
  }
  else {
    uVar3 = (uint)bVar1;
  }
  if (uVar3 < 0x11) {
    uVar3 = getinf(99);
  }
  if (uVar3 != 0) {
    if ((uVar3 < 0x200) && ((0xff < uVar3 || ((uVar3 & 0xffffff0f) == 0)))) {
      lVar4 = FUN_10004bce0(0x7d9,param_1);
      return 0 < lVar4;
    }
    plVar5 = (longlong *)func_0x000100140b00(uVar3);
    if (plVar5 != (longlong *)0x0) {
                    /* WARNING: Could not recover jumptable at 0x00010028ea2a. Too many branches */
                    /* WARNING: Treating indirect jump as call */
      uVar2 = (**(code **)(*plVar5 + 0x10))(plVar5,param_1,*(code **)(*plVar5 + 0x10));
      return (bool)uVar2;
    }
  }
  return false;
}

