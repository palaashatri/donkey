// requested: simpleline_place_t__print
// resolved: simpleline_place_t__print @ 10011dac0


longlong *
simpleline_place_t__print(longlong param_1,longlong *param_2,undefined8 param_3,undefined8 param_4)

{
  int iVar1;
  longlong lVar2;
  ulonglong uVar3;
  ulonglong uStackX_18;
  undefined8 uStackX_20;
  
                    /* 0x11dac0  1734  simpleline_place_t__print */
  uStackX_18 = (ulonglong)*(uint *)(param_1 + 0x10);
  uStackX_20 = param_4;
  if (*param_2 != 0) {
    param_2[1] = 0;
    qfree();
    *param_2 = 0;
    param_2[2] = 0;
  }
  iVar1 = qvsnprintf(0,0,&UNK_101997aa8,&uStackX_18);
  if (iVar1 != 0) {
    uVar3 = (longlong)iVar1 + 1;
    if ((ulonglong)param_2[2] < uVar3) {
      lVar2 = qvector_reserve(param_2,*param_2,uVar3,1);
      *param_2 = lVar2;
    }
    param_2[1] = uVar3;
    qvsnprintf(*param_2,uVar3,&UNK_101997aa8,&uStackX_18);
  }
  return param_2;
}

