// requested: get_custom_callcnvs
// resolved: get_custom_callcnvs @ 100140b50


undefined8 get_custom_callcnvs(longlong *param_1,longlong *param_2)

{
  undefined4 uVar1;
  longlong lVar2;
  longlong lVar3;
  undefined8 uVar4;
  longlong lVar5;
  longlong lVar6;
  undefined8 *puVar7;
  undefined8 *puVar8;
  undefined8 uVar9;
  longlong lVar10;
  longlong lVar11;
  
                    /* 0x140b50  552  get_custom_callcnvs */
  lVar3 = lRam0000000101fddb40;
  lVar6 = *(longlong *)(lRam0000000101fddb40 + 0x5f8);
  puVar7 = *(undefined8 **)(lVar6 + 0x10);
  puVar8 = puVar7 + *(longlong *)(lVar6 + 0x18) * 4;
  if (puVar7 != puVar8) {
    do {
      uVar9 = 0;
      lVar10 = 0;
      lVar11 = 0;
      lVar6 = puVar7[1];
      if (lVar6 == 0) {
        uVar4 = 0;
      }
      else {
        uVar4 = qalloc_or_throw(lVar6);
        uVar9 = uVar4;
        lVar11 = lVar6;
        func_0x0001015f0de4(uVar4,*puVar7,lVar6);
        lVar10 = lVar6;
      }
      lVar6 = lVar10;
      if ((ulonglong)param_1[2] < param_1[1] + 1U) {
        lVar5 = qvector_reserve(param_1,*param_1,param_1[1] + 1U,0x18,uVar9,lVar10,lVar11);
        *param_1 = lVar5;
      }
      lVar5 = param_1[1];
      lVar2 = *param_1;
      *(undefined8 *)(lVar2 + lVar5 * 0x18) = uVar4;
      *(longlong *)(lVar2 + 8 + lVar5 * 0x18) = lVar10;
      *(longlong *)(lVar2 + 0x10 + lVar5 * 0x18) = lVar10;
      param_1[1] = param_1[1] + 1;
      uVar1 = *(undefined4 *)(puVar7 + 3);
      if ((ulonglong)param_2[2] < param_2[1] + 1U) {
        lVar6 = qvector_reserve(param_2,*param_2,param_2[1] + 1U,4,uVar9,lVar6,lVar11);
        *param_2 = lVar6;
      }
      *(undefined4 *)(*param_2 + param_2[1] * 4) = uVar1;
      param_2[1] = param_2[1] + 1;
      puVar7 = puVar7 + 4;
    } while (puVar7 != puVar8);
    lVar6 = *(longlong *)(lVar3 + 0x5f8);
  }
  return *(undefined8 *)(lVar6 + 0x18);
}

