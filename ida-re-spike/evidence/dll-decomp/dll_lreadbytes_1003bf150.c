// requested: lreadbytes
// resolved: lreadbytes @ 1003bf150


undefined8 lreadbytes(int *param_1,undefined8 param_2,longlong param_3,char param_4)

{
  longlong lVar1;
  
                    /* 0x3bf150  1103  lreadbytes */
  if (param_1 == (int *)0x0) {
    lVar1 = -1;
  }
  else if (*param_1 < 2) {
    lVar1 = qfread(*(undefined8 *)(param_1 + 2));
  }
  else {
    lVar1 = FUN_1003bed90();
  }
  if (lVar1 != param_3) {
    return 0xffffffff;
  }
  if (param_4 != '\0') {
    func_0x0001003afe80(param_2,param_3);
  }
  return 0;
}

