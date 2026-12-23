// requested: qgetenv
// resolved: qgetenv @ 1003ba400


bool qgetenv(undefined8 param_1,longlong *param_2)

{
  longlong lVar1;
  undefined4 uVar2;
  int iVar3;
  undefined8 *puVar4;
  longlong lVar5;
  longlong lVar6;
  longlong lVar7;
  longlong lVar8;
  longlong lStackX_18;
  longlong lStackX_20;
  longlong lVar9;
  longlong lStack_40;
  longlong lStack_38;
  longlong lStack_30;
  
                    /* 0x3ba400  1376  qgetenv */
  if (puRam0000000101fe6558 == (undefined8 *)0x0) {
    puVar4 = (undefined8 *)FUN_1015ef998(0x10);
    uVar2 = GetCurrentThreadId();
    *(undefined4 *)(puVar4 + 1) = uVar2;
    *puVar4 = 0xffffffffffffffff;
    puRam0000000101fe6558 = puVar4;
    lVar5 = FUN_1015ef998(0x28);
    InitializeCriticalSection(lVar5);
    lRam0000000101fe6550 = lVar5;
  }
  lVar5 = lRam0000000101fe6550;
  lVar9 = lRam0000000101fe6550;
  if (lRam0000000101fe6550 != 0) {
    EnterCriticalSection(lRam0000000101fe6550);
  }
  iVar3 = _dupenv_s(&lStackX_18,&lStackX_20,param_1);
  lVar1 = lStackX_18;
  if (lStackX_20 == 0) {
    iVar3 = 1;
  }
  else if (iVar3 == 0) {
    if (param_2 != (longlong *)0x0) {
      lStack_40 = 0;
      lStack_38 = 0;
      lStack_30 = 0;
      lVar8 = 0;
      if (lStackX_18 != 0) {
        lVar6 = func_0x0001015f0e20(lStackX_18);
        lVar8 = lVar6 + 1;
        lVar7 = 0;
        if (lVar8 != 0) {
          lVar7 = qvector_reserve(&lStack_40,0,lVar8,1,lVar9);
          lStack_40 = lVar7;
        }
        lStack_38 = lVar8;
        func_0x0001015f0dc6(lVar7,lVar1,lVar6);
        *(undefined1 *)(lVar6 + lStack_40) = 0;
        lVar8 = lStack_30;
      }
      lVar1 = lStack_38;
      lVar9 = lStack_40;
      lStack_40 = 0;
      lStack_38 = 0;
      lStack_30 = 0;
      if (*param_2 != 0) {
        param_2[1] = 0;
        func_0x0001003afc60(*param_2);
        param_2[2] = 0;
      }
      *param_2 = lVar9;
      param_2[1] = lVar1;
      param_2[2] = lVar8;
      if (lStack_40 != 0) {
        lStack_38 = 0;
        func_0x0001003afc60();
      }
    }
    free(lStackX_18);
  }
  if (lVar5 != 0) {
    LeaveCriticalSection(lVar5);
  }
  return iVar3 == 0;
}

