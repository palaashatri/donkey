// requested: add_sourcefile
// resolved: add_sourcefile @ 10007b570


bool add_sourcefile(ulonglong param_1,ulonglong param_2,longlong param_3)

{
  char cVar1;
  longlong lVar2;
  ulonglong uStack_28;
  ulonglong uStack_20;
  undefined8 uStack_18;
  
                    /* 0x7b570  28  add_sourcefile */
  if ((param_3 == 0) || (param_2 <= param_1)) {
    return false;
  }
  lVar2 = *(longlong *)(lRam0000000101fddb40 + 0x668) + 0x448;
  FUN_10013afa0(lVar2,param_1,param_2,1);
  uStack_28 = param_1;
  uStack_20 = param_2;
  uStack_18 = qstrdup(param_3);
  cVar1 = FUN_10013a660(lVar2,&uStack_28);
  if (cVar1 != '\0') {
    FUN_10013b390(lVar2);
  }
  else {
    func_0x0001003afc60(uStack_18);
  }
  return cVar1 != '\0';
}

