// requested: dump_func_type_data
// resolved: dump_func_type_data @ 10029ab00


undefined8 dump_func_type_data(undefined8 param_1,longlong *param_2,int param_3)

{
  longlong lVar1;
  longlong lVar2;
  int iVar3;
  longlong alStack_28 [4];
  
                    /* 0x29ab00  378  dump_func_type_data */
  iVar3 = 0;
  if (param_2[1] != 0) {
    lVar2 = 0;
    do {
      lVar1 = *param_2 + lVar2;
      FUN_100298c80(param_1,iVar3,lVar1 + 0x40,lVar1 + 0x10,lVar1,*(undefined4 *)(lVar1 + 0x48),
                    param_3);
      iVar3 = iVar3 + 1;
      lVar2 = lVar2 + 0x50;
    } while ((ulonglong)(longlong)iVar3 < (ulonglong)param_2[1]);
  }
  alStack_28[0] = 0;
  alStack_28[1] = 0;
  alStack_28[2] = 0;
  FUN_100298c80(param_1,0xffffffff,param_2 + 4,alStack_28,param_2 + 5,0,param_3);
  if (alStack_28[0] != 0) {
    func_0x0001003afc60();
  }
  if (param_3 != 0) {
    FUN_10002b590(param_1,&UNK_1019b5630,param_2[7]);
  }
  return 1;
}

