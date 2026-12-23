// requested: hexplace_t__print
// resolved: hexplace_t__print @ 10011f970


longlong * hexplace_t__print(longlong param_1,longlong *param_2,undefined8 param_3)

{
  int iVar1;
  longlong lVar2;
  ulonglong uVar3;
  longlong lVar4;
  undefined8 uStackX_18;
  undefined8 uStackX_20;
  
                    /* 0x11f970  887  hexplace_t__print */
  FUN_1000a4fd0(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_1,param_2);
  uStackX_18 = *(undefined8 *)(param_1 + 0x18);
  uStackX_20 = param_3;
  iVar1 = qvsnprintf(0,0,&UNK_1019995a0,&uStackX_18);
  if (iVar1 != 0) {
    lVar4 = param_2[1] + -1;
    if (param_2[1] == 0) {
      lVar4 = 0;
    }
    uVar3 = lVar4 + 1 + (longlong)iVar1;
    if ((ulonglong)param_2[2] < uVar3) {
      lVar2 = qvector_reserve(param_2,*param_2,uVar3,1);
      *param_2 = lVar2;
    }
    param_2[1] = uVar3;
    qvsnprintf(*param_2 + lVar4,(longlong)iVar1 + 1,&UNK_1019995a0,&uStackX_18);
  }
  return param_2;
}

