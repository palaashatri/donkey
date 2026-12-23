// requested: memrev
// resolved: memrev @ 1003afe80


undefined1 * memrev(undefined1 *param_1,longlong param_2)

{
  undefined1 *puVar1;
  undefined1 uVar2;
  
  puVar1 = param_1;
  for (; 1 < param_2; param_2 = param_2 + -2) {
    uVar2 = *puVar1;
    *puVar1 = puVar1[param_2 + -1];
    puVar1[param_2 + -1] = uVar2;
    puVar1 = puVar1 + 1;
  }
  return param_1;
}

