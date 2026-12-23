// requested: qcalloc
// resolved: qcalloc @ 1003afbd0


longlong qcalloc(ulonglong param_1,ulonglong param_2)

{
  ulonglong uVar1;
  undefined4 *puVar2;
  longlong lVar3;
  
                    /* 0x3afbd0  1339  qcalloc */
  lVar3 = param_1 * param_2;
  if (lVar3 == 0) {
    return 0;
  }
  if ((((param_2 == 0) || (param_1 == 0)) ||
      (uVar1 = 0xffffffffffffffff / param_2, param_2 = 0xffffffffffffffff % param_2,
      param_1 <= uVar1)) && (0 < lVar3)) {
    lVar3 = calloc(lVar3,1);
    if (lVar3 != 0) {
      return lVar3;
    }
  }
  else {
    puVar2 = (undefined4 *)_errno(lVar3,param_2);
    *puVar2 = 0xc;
    func_0x0001003b4090(1);
  }
  func_0x0001003b4090(1);
  return 0;
}

