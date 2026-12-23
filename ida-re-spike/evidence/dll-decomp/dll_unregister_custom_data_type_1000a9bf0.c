// requested: unregister_custom_data_type
// resolved: unregister_custom_data_type @ 1000a9bf0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

ulonglong unregister_custom_data_type(uint param_1)

{
  longlong lVar1;
  longlong *plVar2;
  ulonglong in_RAX;
  longlong *plVar3;
  
                    /* 0xa9bf0  1831  unregister_custom_data_type */
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x5f0);
  if ((((int)param_1 < 1) || (in_RAX = (ulonglong)(int)param_1, (ulonglong)plVar2[1] <= in_RAX)) ||
     (plVar3 = (longlong *)(in_RAX * 0x30 + *plVar2), *plVar3 == 0)) {
    return in_RAX & 0xffffffffffffff00;
  }
  if (plVar3[3] != 0) {
    plVar3[4] = 0;
    func_0x0001003afc60();
    plVar3[3] = 0;
    plVar3[5] = 0;
  }
  (*_callui)(0x5d,(ulonglong)param_1,0);
  lVar1 = *plVar2;
  *(undefined8 *)(lVar1 + (ulonglong)param_1 * 0x30) = 0;
  return CONCAT71((int7)((ulonglong)lVar1 >> 8),1);
}

