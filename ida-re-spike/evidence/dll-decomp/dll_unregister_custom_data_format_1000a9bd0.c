// requested: unregister_custom_data_format
// resolved: unregister_custom_data_format @ 1000a9bd0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

ulonglong unregister_custom_data_format(uint param_1)

{
  uint *puVar1;
  longlong *plVar2;
  uint *puVar3;
  uint *puVar4;
  ulonglong in_RAX;
  longlong *plVar5;
  longlong lVar6;
  longlong lVar7;
  
                    /* 0xa9bd0  1830  unregister_custom_data_format */
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x5f0);
  if ((((int)param_1 < 1) || ((ulonglong)plVar2[0xb] <= (ulonglong)(longlong)(int)param_1)) ||
     (in_RAX = plVar2[10], *(longlong *)(in_RAX + (longlong)(int)param_1 * 0x10) == 0)) {
    return in_RAX & 0xffffffffffffff00;
  }
  lVar7 = *plVar2;
  lVar6 = plVar2[1] * 0x30 + lVar7;
  if (lVar7 != lVar6) {
    plVar5 = (longlong *)(lVar7 + 0x20);
    do {
      puVar1 = (uint *)plVar5[-1] + *plVar5;
      puVar4 = (uint *)plVar5[-1];
      do {
        puVar3 = puVar4;
        if (puVar3 == puVar1) goto code_r0x0001000a9499;
        puVar4 = puVar3 + 1;
      } while (param_1 != *puVar3);
      func_0x0001015f0dc6(puVar3,puVar3 + 1,((longlong)puVar1 - (longlong)puVar3 >> 2) * 4 + -4);
      *plVar5 = *plVar5 + -1;
code_r0x0001000a9499:
      lVar7 = lVar7 + 0x30;
      plVar5 = plVar5 + 6;
    } while (lVar7 != lVar6);
  }
  (*_callui)(0x5e,(ulonglong)param_1,0);
  lVar7 = plVar2[10];
  *(undefined8 *)(lVar7 + (ulonglong)param_1 * 0x10) = 0;
  return CONCAT71((int7)((ulonglong)lVar7 >> 8),1);
}

