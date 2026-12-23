// requested: get_merge_handlers
// resolved: get_merge_handlers @ 100131b30


undefined8 get_merge_handlers(undefined8 *param_1)

{
  int iVar1;
  int *piVar2;
  longlong lVar3;
  
  if (lRam0000000101fdddf8 == 0) {
    iVar1 = 0;
    piVar2 = (int *)&UNK_101999cd0;
    lVar3 = 0x3a;
    do {
      if (((cRam0000000101fddde0 != '\x05') || (piVar2[-1] - 9U < 3)) || (piVar2[-1] == 0x1d)) {
        if (*piVar2 == -1) {
          FUN_10012bb00(0x101fddcd0,piVar2 + -8);
        }
        else {
          if (uRam0000000101fdde60 < lRam0000000101fdde58 + 1U) {
            lRam0000000101fdde50 =
                 qvector_reserve(0x101fdde50,lRam0000000101fdde50,lRam0000000101fdde58 + 1U,4);
          }
          *(int *)(lRam0000000101fdde50 + lRam0000000101fdde58 * 4) = iVar1;
          lRam0000000101fdde58 = lRam0000000101fdde58 + 1;
        }
      }
      iVar1 = iVar1 + 1;
      piVar2 = piVar2 + 10;
      lVar3 = lVar3 + -1;
    } while (lVar3 != 0);
  }
  if (param_1 != (undefined8 *)0x0) {
    *param_1 = uRam0000000101fddcd0;
  }
  return 0x101fdddf0;
}

