// requested: cliopts_t_find_long
// resolved: cliopts_t_find_long @ 1003c0540


longlong cliopts_t_find_long(longlong *param_1,undefined8 param_2)

{
  ulonglong uVar1;
  longlong lVar2;
  int iVar3;
  ulonglong uVar4;
  longlong *plVar5;
  
                    /* 0x3c0540  180  cliopts_t_find_long */
  uVar1 = param_1[1];
  uVar4 = 0;
  if (uVar1 != 0) {
    lVar2 = *param_1;
    plVar5 = (longlong *)(lVar2 + 8);
    do {
      if ((*plVar5 != 0) && (iVar3 = func_0x0001015f0e32(*plVar5,param_2), iVar3 == 0)) {
        return lVar2 + uVar4 * 0x28;
      }
      uVar4 = uVar4 + 1;
      plVar5 = plVar5 + 5;
    } while (uVar4 < uVar1);
  }
  return 0;
}

