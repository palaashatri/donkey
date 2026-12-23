// requested: trim
// resolved: trim @ 1003c60d0


undefined1 * trim(undefined1 *param_1)

{
  undefined1 *puVar1;
  int iVar2;
  undefined1 *puVar3;
  
                    /* 0x3c60d0  1804  trim */
  if (param_1 != (undefined1 *)0x0) {
    puVar3 = (undefined1 *)func_0x0001015f0dd2(param_1,0);
    while (puVar1 = puVar3, param_1 < puVar1) {
      if (((char)puVar1[-1] < '\0') ||
         (iVar2 = isspace(puVar1[-1]), puVar3 = puVar1 + -1, iVar2 == 0)) break;
    }
    *puVar1 = 0;
  }
  return param_1;
}

