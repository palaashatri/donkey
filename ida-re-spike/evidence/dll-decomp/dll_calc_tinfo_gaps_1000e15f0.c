// requested: calc_tinfo_gaps
// resolved: calc_tinfo_gaps @ 1000e15f0


undefined8 calc_tinfo_gaps(longlong *param_1,undefined8 param_2)

{
  byte bVar1;
  char cVar2;
  int iVar3;
  undefined8 uVar4;
  undefined8 uStack_68;
  longlong lStack_60;
  longlong alStack_58 [4];
  undefined4 uStack_38;
  longlong alStack_30 [4];
  undefined4 uStack_10;
  
  if (param_1 != (longlong *)0x0) {
    bVar1 = FUN_1000d3090(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_2,2,0,0,0,0);
    if (bVar1 != 0) {
      bVar1 = bVar1 & 0x3f;
      if (((bVar1 != 0xd) && (bVar1 != 0x1d)) && (bVar1 != 0x29)) {
        if (*param_1 != 0) {
          param_1[1] = 0;
          func_0x0001003afc60();
          *param_1 = 0;
          param_1[2] = 0;
        }
        param_1[3] = 0;
        return 1;
      }
    }
    iVar3 = FUN_1000d32e0(*(undefined8 *)(lRam0000000101fddb40 + 0x668),0,param_2,0);
    if (iVar3 != -1) {
      alStack_30[0] = 0;
      alStack_30[1] = 0;
      alStack_30[2] = 0;
      alStack_30[3] = 0;
      uStack_10 = 0xffffffff;
      cVar2 = FUN_1000c8600(*(undefined8 *)(lRam0000000101fddb40 + 0x668),alStack_30,param_2,0);
      if (cVar2 == '\0') {
        uVar4 = 0;
      }
      else {
        alStack_58[0] = 0;
        alStack_58[1] = 0;
        alStack_58[2] = 0;
        alStack_58[3] = 0;
        uStack_38 = 0xffffffff;
        uStack_68 = 0;
        lStack_60 = (longlong)iVar3;
        rangeset_t_add(alStack_58,&uStack_68);
        rangeset_t_sub2(alStack_58,alStack_30);
        rangeset_t_swap(param_1,alStack_58);
        uVar4 = 1;
        if (alStack_58[0] != 0) {
          alStack_58[1] = 0;
          func_0x0001003afc60();
          alStack_58[0] = 0;
          alStack_58[2] = 0;
        }
      }
      if (alStack_30[0] != 0) {
        alStack_30[1] = 0;
        func_0x0001003afc60();
      }
      return uVar4;
    }
  }
  return 0;
}

