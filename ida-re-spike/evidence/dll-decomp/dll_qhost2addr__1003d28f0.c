// requested: qhost2addr_
// resolved: qhost2addr_ @ 1003d28f0


undefined8 qhost2addr_(undefined4 *param_1,undefined8 param_2,short param_3,undefined2 param_4)

{
  undefined4 *puVar1;
  longlong lVar2;
  undefined4 uVar3;
  undefined4 uVar4;
  undefined4 uVar5;
  longlong lVar6;
  undefined8 uVar7;
  
                    /* 0x3d28f0  1381  qhost2addr_ */
  lVar6 = FUN_1003d2760(param_2,param_3,param_4);
  if (lVar6 == 0) {
    return 0;
  }
  uVar7 = 1;
  if (param_3 == 0x17) {
    if (*(int *)(lVar6 + 4) == 0x17) {
      puVar1 = *(undefined4 **)(lVar6 + 0x20);
      uVar3 = puVar1[1];
      uVar4 = puVar1[2];
      uVar5 = puVar1[3];
      *param_1 = *puVar1;
      param_1[1] = uVar3;
      param_1[2] = uVar4;
      param_1[3] = uVar5;
      *(undefined8 *)(param_1 + 4) = *(undefined8 *)(puVar1 + 4);
      param_1[6] = puVar1[6];
    }
    else if (*(int *)(lVar6 + 4) == 2) {
      lVar2 = *(longlong *)(lVar6 + 0x20);
      *(undefined2 *)((longlong)param_1 + 0x12) = 0xffff;
      param_1[5] = *(undefined4 *)(lVar2 + 4);
    }
    else {
      uVar7 = 0;
    }
  }
  else {
    puVar1 = *(undefined4 **)(lVar6 + 0x20);
    uVar3 = puVar1[1];
    uVar4 = puVar1[2];
    uVar5 = puVar1[3];
    *param_1 = *puVar1;
    param_1[1] = uVar3;
    param_1[2] = uVar4;
    param_1[3] = uVar5;
  }
  freeaddrinfo(lVar6);
  return uVar7;
}

