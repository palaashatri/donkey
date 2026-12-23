// requested: netnode_qhashlast
// resolved: netnode_qhashlast @ 1003643a0


undefined8 netnode_qhashlast(longlong param_1,undefined8 param_2,undefined4 param_3)

{
  longlong lVar1;
  undefined8 uVar2;
  uint uVar3;
  char cVar4;
  
                    /* 0x3643a0  1192  netnode_qhashlast */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x6a8);
  if (param_1 == -1) {
    uVar2 = 0xffffffffffffffff;
  }
  else {
    uVar3 = (uint)param_1;
    if ((char)param_3 == -1) {
      uVar3 = uVar3 + 1;
      if (*(longlong *)(lVar1 + 8) == 0) {
        *(undefined2 *)(lVar1 + 0x35) = 10;
        uVar2 = func_0x0001003b3bd0();
        *(undefined8 *)(lVar1 + 0x38) = uVar2;
        *(undefined1 *)(lVar1 + 0x40) = 0xff;
      }
      else {
        *(undefined2 *)(lVar1 + 0x35) = 6;
        *(uint *)(lVar1 + 0x38) =
             uVar3 >> 0x18 | (uVar3 & 0xff0000) >> 8 | (uVar3 & 0xff00) << 8 | uVar3 * 0x1000000;
        *(undefined1 *)(lVar1 + 0x3c) = 0xff;
      }
    }
    else {
      cVar4 = (char)param_3 + '\x01';
      if (*(longlong *)(lVar1 + 8) == 0) {
        *(undefined2 *)(lVar1 + 0x35) = 10;
        uVar2 = func_0x0001003b3bd0(param_1);
        *(undefined8 *)(lVar1 + 0x38) = uVar2;
        *(char *)(lVar1 + 0x40) = cVar4;
      }
      else {
        *(undefined2 *)(lVar1 + 0x35) = 6;
        *(uint *)(lVar1 + 0x38) =
             uVar3 >> 0x18 | (uVar3 & 0xff0000) >> 8 | (uVar3 & 0xff00) << 8 | uVar3 << 0x18;
        *(char *)(lVar1 + 0x3c) = cVar4;
      }
    }
    uVar2 = FUN_100370950(lVar1,param_3,param_1,param_2,0,0,0);
  }
  return uVar2;
}

