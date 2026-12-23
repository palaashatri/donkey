// requested: print_type
// resolved: print_type @ 100271780


ulonglong print_type(undefined8 param_1,undefined8 param_2,uint param_3)

{
  undefined8 uVar1;
  char cVar2;
  byte bVar3;
  ulonglong uVar4;
  longlong lVar5;
  undefined8 uStackX_20;
  longlong alStack_38 [4];
  
                    /* 0x271780  1320  print_type */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  uStackX_20 = 0;
  cVar2 = FUN_1002038c0(uVar1,&uStackX_20,param_2);
  if (cVar2 == '\0') {
    uVar4 = clear_tinfo_t(&uStackX_20);
    uVar4 = uVar4 & 0xffffffffffffff00;
  }
  else {
    alStack_38[0] = 0;
    alStack_38[1] = 0;
    alStack_38[2] = 0;
    lVar5 = get_ea_name(alStack_38,param_2,0,0);
    if (lVar5 < 0) {
      get_ea_name(alStack_38,param_2,0x40,0);
    }
    FUN_1001ee560(uVar1,alStack_38,alStack_38[0],&uStackX_20,param_3 >> 4 & 1);
    bVar3 = print_tinfo(param_1,0,0,0,param_3,&uStackX_20,alStack_38[0],0);
    if (alStack_38[0] != 0) {
      alStack_38[1] = 0;
      func_0x0001003afc60();
      alStack_38[0] = 0;
      alStack_38[2] = 0;
    }
    clear_tinfo_t(&uStackX_20);
    uVar4 = (ulonglong)bVar3;
  }
  return uVar4;
}

