// requested: next_idcv_attr
// resolved: next_idcv_attr @ 100347340


undefined * next_idcv_attr(char *param_1,longlong param_2)

{
  longlong lVar1;
  char cVar2;
  longlong *plVar3;
  undefined8 *puVar4;
  undefined *puVar5;
  int iVar6;
  longlong lVar7;
  undefined *puVar8;
  undefined *puVar9;
  undefined *puVar10;
  undefined8 *puVar11;
  undefined8 *puVar12;
  undefined *puStack_38;
  longlong lStack_30;
  undefined8 uStack_28;
  
                    /* 0x347340  1232  next_idcv_attr */
  if ((param_1 != (char *)0x0) && (*param_1 == '\x05')) {
    plVar3 = *(longlong **)(param_1 + 8);
    puStack_38 = (undefined *)0x0;
    lStack_30 = 0;
    uStack_28 = 0;
    if (param_2 != 0) {
      lVar7 = func_0x0001015f0e20(param_2);
      lVar1 = lVar7 + 1;
      puVar8 = (undefined *)0x0;
      if (lVar1 != 0) {
        puVar8 = (undefined *)qvector_reserve(&puStack_38,0,lVar1,1);
        puStack_38 = puVar8;
      }
      lStack_30 = lVar1;
      func_0x0001015f0dc6(puVar8,param_2,lVar7);
      puStack_38[lVar7] = 0;
    }
    lVar1 = lStack_30;
    puVar5 = puStack_38;
    puVar12 = (undefined8 *)*plVar3;
    puVar8 = &UNK_10198c24b;
    cVar2 = *(char *)((longlong)puVar12[1] + 0x19);
    puVar4 = (undefined8 *)puVar12[1];
    while (cVar2 == '\0') {
      puVar10 = &UNK_10198c24b;
      if (puVar4[5] != 0) {
        puVar10 = (undefined *)puVar4[4];
      }
      puVar9 = &UNK_10198c24b;
      if (lVar1 != 0) {
        puVar9 = puVar5;
      }
      iVar6 = func_0x0001015f0e32(puVar9,puVar10);
      if (iVar6 < 0) {
        puVar11 = (undefined8 *)*puVar4;
        puVar12 = puVar4;
      }
      else {
        puVar11 = (undefined8 *)puVar4[2];
      }
      puVar4 = puVar11;
      cVar2 = *(char *)((longlong)puVar11 + 0x19);
    }
    if (puVar5 != (undefined *)0x0) {
      lStack_30 = 0;
      func_0x0001003afc60(puVar5);
    }
    if (puVar12 != (undefined8 *)*plVar3) {
      if (puVar12[5] != 0) {
        puVar8 = (undefined *)puVar12[4];
      }
      return puVar8;
    }
  }
  return (undefined *)0x0;
}

