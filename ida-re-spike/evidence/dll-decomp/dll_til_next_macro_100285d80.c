// requested: til_next_macro
// resolved: til_next_macro @ 100285d80


ulonglong til_next_macro(longlong param_1,ulonglong *param_2,longlong *param_3,uint *param_4,
                        undefined8 param_5)

{
  ulonglong in_RAX;
  longlong lVar1;
  longlong lVar2;
  ulonglong uVar3;
  
                    /* 0x285d80  1774  til_next_macro */
  if (param_1 != 0) {
    lVar2 = *(longlong *)(param_1 + 0x48);
    if (*param_2 == 0) {
      uVar3 = *(ulonglong *)(lVar2 + 0x20);
    }
    else {
      lVar1 = func_0x0001015f0dd2(*param_2,0);
      lVar1 = func_0x0001015f0dd2(lVar1 + 3,0);
      uVar3 = lVar1 + 1;
    }
    in_RAX = (ulonglong)*(uint *)(lVar2 + 0x14) + *(longlong *)(lVar2 + 0x20);
    if (uVar3 < in_RAX) {
      *param_2 = uVar3;
      lVar2 = func_0x0001015f0dd2(uVar3,0);
      *param_4 = (uint)*(byte *)(lVar2 + 1);
      *(bool *)param_5 = *(char *)(lVar2 + 2) != '\0';
      *param_3 = lVar2 + 3;
      return CONCAT71((int7)((ulonglong)(lVar2 + 3) >> 8),1);
    }
  }
  return in_RAX & 0xffffffffffffff00;
}

