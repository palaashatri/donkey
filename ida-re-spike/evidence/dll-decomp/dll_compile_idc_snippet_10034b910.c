// requested: compile_idc_snippet
// resolved: compile_idc_snippet @ 10034b910


ulonglong compile_idc_snippet(undefined8 param_1,longlong param_2,undefined8 param_3,
                             undefined8 param_4,undefined1 param_5)

{
  byte bVar1;
  ulonglong in_RAX;
  longlong lVar2;
  int iVar3;
  longlong alStack_28 [4];
  
                    /* 0x34b910  199  compile_idc_snippet */
  if (param_2 == 0) {
    return in_RAX & 0xffffffffffffff00;
  }
  alStack_28[0] = 0;
  alStack_28[1] = 0;
  alStack_28[2] = 0;
  FUN_10002cc20(alStack_28,&UNK_1019bfd08,param_1);
  lVar2 = FUN_10034a130(param_2);
  if (lVar2 == 0) {
    FUN_10002b590(alStack_28,&UNK_1019bfd2c,param_2);
  }
  else {
    iVar3 = (int)lVar2 - (int)param_2;
    FUN_10002b590(alStack_28,&UNK_1019bfd18,iVar3,iVar3,param_2,lVar2);
  }
  bVar1 = compile_idc_text(alStack_28[0],param_3,param_4,param_5);
  if (alStack_28[0] != 0) {
    alStack_28[1] = 0;
    func_0x0001003afc60();
  }
  return (ulonglong)bVar1;
}

