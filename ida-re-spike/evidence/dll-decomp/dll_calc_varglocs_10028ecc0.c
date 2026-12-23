// requested: calc_varglocs
// resolved: calc_varglocs @ 10028ecc0


undefined1 calc_varglocs(longlong param_1,undefined8 param_2,undefined8 param_3,undefined4 param_4)

{
  byte bVar1;
  char cVar2;
  undefined1 uVar3;
  uint uVar4;
  ulonglong uVar5;
  longlong *plVar6;
  bool bVar7;
  
                    /* 0x28ecc0  147  calc_varglocs */
  bVar1 = *(byte *)(param_1 + 0x58) & 0xf0;
  if (bVar1 == 0xc0) {
    uVar4 = *(uint *)(param_1 + 0x1c);
  }
  else {
    uVar4 = (uint)bVar1;
  }
  if (uVar4 < 0x11) {
    uVar4 = getinf(99);
  }
  if ((uVar4 < 0x200) && ((0xff < uVar4 || ((uVar4 & 0xffffff0f) == 0)))) {
    uVar5 = FUN_10004bce0(0x7da,param_1,param_2,param_3,param_4);
    bVar7 = false;
    if (uVar5 == 0) {
      cVar2 = calc_arglocs(param_1);
      bVar7 = cVar2 == '\0';
    }
    uVar3 = !bVar7 && uVar5 < 0x8000000000000000;
  }
  else {
    plVar6 = (longlong *)func_0x000100140b00(uVar4);
    uVar3 = 0;
    if (plVar6 != (longlong *)0x0) {
      uVar3 = (**(code **)(*plVar6 + 0x20))(plVar6,param_1,param_2,param_3,param_4);
    }
  }
  return uVar3;
}

