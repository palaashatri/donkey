// requested: qfwrite
// resolved: qfwrite @ 1003bb150


longlong qfwrite(longlong param_1,undefined8 param_2,longlong param_3)

{
  undefined4 *puVar1;
  longlong lVar2;
  
                    /* 0x3bb150  1374  qfwrite */
  if (param_1 == 0) {
    func_0x0001003b4090(1);
    puVar1 = (undefined4 *)_errno();
    *puVar1 = 9;
    func_0x0001003b4090(1);
    return -1;
  }
  lVar2 = 0;
  if (param_3 != 0) {
    lVar2 = fwrite(param_2,1,param_3,param_1);
    if (lVar2 != param_3) {
      func_0x0001003b4090((0 < lVar2) + '\x01');
    }
  }
  return lVar2;
}

