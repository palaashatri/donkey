// requested: qpipe_read_n
// resolved: qpipe_read_n @ 1003d15d0


undefined8 qpipe_read_n(undefined8 param_1,longlong *param_2,ulonglong param_3)

{
  ulonglong uVar1;
  ulonglong uVar2;
  int iVar3;
  longlong lVar4;
  uint auStackX_10 [2];
  
                    /* 0x3d15d0  1406  qpipe_read_n */
  uVar2 = param_2[1];
  uVar1 = uVar2 + param_3;
  if (uVar2 < uVar1) {
    if ((ulonglong)param_2[2] < uVar1) {
      lVar4 = qvector_reserve(param_2,*param_2,uVar1,1);
      *param_2 = lVar4;
    }
    func_0x0001015f0dcc(param_2[1] + *param_2,0,uVar1 - param_2[1]);
    param_2[1] = uVar1;
  }
  else if ((uVar1 != uVar2) && (uVar1 < uVar2)) {
    param_2[1] = uVar1;
  }
  lVar4 = *param_2 + uVar2;
  while( true ) {
    if (param_3 == 0) {
      return 1;
    }
    iVar3 = ReadFile(param_1,lVar4,param_3 & 0xffffffff,auStackX_10,0);
    if (iVar3 == 0) break;
    lVar4 = lVar4 + (ulonglong)auStackX_10[0];
    param_3 = param_3 - auStackX_10[0];
  }
  return 0;
}

