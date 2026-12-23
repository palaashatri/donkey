// requested: get_idasgn_desc
// resolved: get_idasgn_desc @ 100229b20


undefined8 get_idasgn_desc(longlong *param_1,longlong *param_2,int param_3)

{
  undefined8 *puVar1;
  int iVar2;
  longlong lVar3;
  undefined8 uVar4;
  
                    /* 0x229b20  649  get_idasgn_desc */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  if (param_2 != (longlong *)0x0) {
    lVar3 = func_0x0001003638f0(puVar1 + 0x119,*puVar1,param_2,0xffffffffffffffff,0x53);
    if ((lVar3 < 0) && (*param_2 != 0)) {
      param_2[1] = 0;
      func_0x0001003afc60();
      *param_2 = 0;
      param_2[2] = 0;
    }
  }
  iVar2 = func_0x000100363820(puVar1 + 0x119,*puVar1,0xfffffffffffffffe,0x41);
  if (param_3 < iVar2) {
    if (param_1 != (longlong *)0x0) {
      lVar3 = func_0x0001003638f0(puVar1 + 0x119,*puVar1,param_1,(longlong)param_3,0x53);
      if ((lVar3 < 0) && (*param_1 != 0)) {
        param_1[1] = 0;
        func_0x0001003afc60();
        *param_1 = 0;
        param_1[2] = 0;
      }
    }
    uVar4 = func_0x000100363820(puVar1 + 0x119,*puVar1,(longlong)param_3,0x41);
  }
  else {
    uVar4 = 0xffffffff;
  }
  return uVar4;
}

