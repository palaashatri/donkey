// requested: get_refinfo_descs
// resolved: get_refinfo_descs @ 10009de80


void get_refinfo_descs(longlong *param_1)

{
  undefined4 *puVar1;
  int *piVar2;
  undefined8 uVar3;
  longlong lVar4;
  undefined4 uVar5;
  undefined4 uVar6;
  undefined4 uVar7;
  undefined4 uVar8;
  longlong lVar9;
  longlong lVar10;
  longlong lVar11;
  undefined4 *puVar12;
  ulonglong uVar13;
  
                    /* 0x9de80  761  get_refinfo_descs */
  lVar4 = *(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x620);
  lVar9 = *(longlong *)(lVar4 + 0x68) + -1;
  if (*(longlong *)(lVar4 + 0x68) == 0) {
    lVar9 = 0;
  }
  if ((ulonglong)param_1[2] < lVar9 + 10U) {
    lVar9 = qvector_reserve(param_1,*param_1,lVar9 + 10U,0x18);
    *param_1 = lVar9;
  }
  puVar12 = (undefined4 *)&UNK_101994670;
  lVar9 = 10;
  do {
    uVar5 = *puVar12;
    uVar6 = puVar12[1];
    uVar7 = puVar12[2];
    uVar8 = puVar12[3];
    uVar3 = *(undefined8 *)(puVar12 + 4);
    if ((ulonglong)param_1[2] < param_1[1] + 1U) {
      lVar10 = qvector_reserve(param_1,*param_1,param_1[1] + 1U,0x18);
      *param_1 = lVar10;
    }
    lVar10 = param_1[1];
    puVar12 = puVar12 + 6;
    lVar11 = *param_1;
    puVar1 = (undefined4 *)(lVar11 + lVar10 * 0x18);
    *puVar1 = uVar5;
    puVar1[1] = uVar6;
    puVar1[2] = uVar7;
    puVar1[3] = uVar8;
    *(undefined8 *)(lVar11 + 0x10 + lVar10 * 0x18) = uVar3;
    param_1[1] = param_1[1] + 1;
    lVar9 = lVar9 + -1;
  } while (lVar9 != 0);
  uVar13 = 1;
  if (1 < *(ulonglong *)(lVar4 + 0x68)) {
    lVar9 = 0x10;
    do {
      lVar10 = *(longlong *)(lVar9 + *(longlong *)(lVar4 + 0x60));
      if (lVar10 != 0) {
        if ((ulonglong)param_1[2] < param_1[1] + 1U) {
          lVar11 = qvector_reserve(param_1,*param_1,param_1[1] + 1U,0x18);
          *param_1 = lVar11;
        }
        piVar2 = (int *)(*param_1 + param_1[1] * 0x18);
        param_1[1] = param_1[1] + 1;
        *piVar2 = (int)uVar13 + 0x40;
        *(undefined8 *)(piVar2 + 2) = *(undefined8 *)(lVar10 + 8);
        *(undefined8 *)(piVar2 + 4) = *(undefined8 *)(lVar10 + 0x10);
      }
      uVar13 = uVar13 + 1;
      lVar9 = lVar9 + 0x10;
    } while (uVar13 < *(ulonglong *)(lVar4 + 0x68));
  }
  return;
}

