// requested: cliopts_t_add
// resolved: cliopts_t_add @ 1003c0300


void cliopts_t_add(longlong *param_1,undefined4 *param_2,longlong param_3)

{
  undefined4 *puVar1;
  undefined8 uVar2;
  longlong lVar3;
  undefined4 uVar4;
  undefined4 uVar5;
  undefined4 uVar6;
  undefined4 uVar7;
  undefined4 uVar8;
  undefined4 uVar9;
  undefined4 uVar10;
  undefined4 uVar11;
  longlong lVar12;
  
                    /* 0x3c0300  178  cliopts_t_add */
  if (param_3 != 0) {
    do {
      uVar4 = *param_2;
      uVar5 = param_2[1];
      uVar6 = param_2[2];
      uVar7 = param_2[3];
      uVar8 = param_2[4];
      uVar9 = param_2[5];
      uVar10 = param_2[6];
      uVar11 = param_2[7];
      uVar2 = *(undefined8 *)(param_2 + 8);
      if ((ulonglong)param_1[2] < param_1[1] + 1U) {
        lVar12 = qvector_reserve(param_1,*param_1,param_1[1] + 1U,0x28);
        *param_1 = lVar12;
      }
      lVar12 = param_1[1];
      param_2 = param_2 + 10;
      lVar3 = *param_1;
      puVar1 = (undefined4 *)(lVar3 + lVar12 * 0x28);
      *puVar1 = uVar4;
      puVar1[1] = uVar5;
      puVar1[2] = uVar6;
      puVar1[3] = uVar7;
      puVar1 = (undefined4 *)(lVar3 + 0x10 + lVar12 * 0x28);
      *puVar1 = uVar8;
      puVar1[1] = uVar9;
      puVar1[2] = uVar10;
      puVar1[3] = uVar11;
      *(undefined8 *)(lVar3 + 0x20 + lVar12 * 0x28) = uVar2;
      param_1[1] = param_1[1] + 1;
      param_3 = param_3 + -1;
    } while (param_3 != 0);
  }
  return;
}

