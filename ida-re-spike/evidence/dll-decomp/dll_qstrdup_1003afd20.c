// requested: qstrdup
// resolved: qstrdup @ 1003afd20


longlong qstrdup(longlong param_1)

{
  longlong lVar1;
  longlong lVar2;
  undefined4 *puVar3;
  
                    /* 0x3afd20  1432  qstrdup */
  if (param_1 == 0) {
    return 0;
  }
  lVar1 = func_0x0001015f0e20();
  lVar2 = malloc(lVar1 + 1);
  if (lVar2 == 0) {
    func_0x0001003b4090(1);
    puVar3 = (undefined4 *)_errno();
    *puVar3 = 0xc;
    func_0x0001003b4090(1);
    return 0;
  }
  qstrncpy(lVar2,param_1,lVar1 + 1);
  return lVar2;
}

