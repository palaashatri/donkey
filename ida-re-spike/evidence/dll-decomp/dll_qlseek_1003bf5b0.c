// requested: qlseek
// resolved: qlseek @ 1003bf5b0


longlong qlseek(int *param_1,longlong param_2,int param_3)

{
  int iVar1;
  undefined4 *puVar2;
  longlong lVar3;
  
                    /* 0x3bf5b0  1390  qlseek */
  if (param_1 != (int *)0x0) {
    if (1 < *param_1) {
      if (param_3 == 0) {
        *(longlong *)(param_1 + 6) = param_2;
      }
      else {
        if (param_3 == 1) {
          *(longlong *)(param_1 + 6) = *(longlong *)(param_1 + 6) + param_2;
          return *(longlong *)(param_1 + 6);
        }
        if (param_3 == 2) {
          *(longlong *)(param_1 + 6) = *(longlong *)(param_1 + 4) + param_2;
          return *(longlong *)(param_1 + 4) + param_2;
        }
      }
      return *(longlong *)(param_1 + 6);
    }
    iVar1 = qfseek(*(undefined8 *)(param_1 + 2));
    if (iVar1 == 0) {
      if (*(longlong *)(param_1 + 2) == 0) {
        func_0x0001003b4090(1);
        puVar2 = (undefined4 *)_errno();
        *puVar2 = 9;
        func_0x0001003b4090(1);
        return -1;
      }
      lVar3 = _ftelli64();
      if (lVar3 == -1) {
        func_0x0001003b4090(1);
      }
      return lVar3;
    }
  }
  return -1;
}

