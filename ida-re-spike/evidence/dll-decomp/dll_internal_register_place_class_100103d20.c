// requested: internal_register_place_class
// resolved: internal_register_place_class @ 100103d20


int internal_register_place_class
              (longlong *param_1,undefined4 param_2,undefined8 param_3,undefined4 param_4)

{
  int iVar1;
  longlong lVar2;
  undefined8 uVar3;
  undefined8 *puVar4;
  ulonglong uVar5;
  undefined8 *puVar6;
  longlong *plVar7;
  longlong lStackX_8;
  undefined4 uStackX_10;
  
                    /* 0x103d20  965  internal_register_place_class */
  uStackX_10 = param_2;
  FUN_1000fa390(&lStackX_8);
  lVar2 = (**(code **)(*param_1 + 0x78))(param_1);
  if (lVar2 != 0) {
    puVar6 = *(undefined8 **)(lStackX_8 + 0x18);
    puVar4 = puVar6 + *(longlong *)(lStackX_8 + 0x20) * 4;
    for (; puVar6 != puVar4; puVar6 = puVar6 + 4) {
      uVar3 = (**(code **)(*(longlong *)*puVar6 + 0x78))();
      iVar1 = func_0x0001015f0e32(lVar2,uVar3);
      if (iVar1 == 0) {
        iVar1 = *(int *)(puVar6 + 2);
        if (-1 < iVar1) goto code_r0x000100103e00;
        break;
      }
    }
  }
  plVar7 = (longlong *)(lStackX_8 + 0x18);
  iVar1 = *(int *)(lStackX_8 + 0x50);
  *(int *)(lStackX_8 + 0x50) = iVar1 + 1;
  uVar5 = *(longlong *)(lStackX_8 + 0x20) + 1;
  if (*(ulonglong *)(lStackX_8 + 0x28) < uVar5) {
    lVar2 = qvector_reserve(plVar7,*plVar7,uVar5,0x20);
    *plVar7 = lVar2;
  }
  puVar6 = (undefined8 *)(*(longlong *)(lStackX_8 + 0x20) * 0x20 + *plVar7);
  *(longlong *)(lStackX_8 + 0x20) = *(longlong *)(lStackX_8 + 0x20) + 1;
  *(int *)(puVar6 + 2) = iVar1;
  *puVar6 = param_1;
  *(undefined4 *)((longlong)puVar6 + 0x14) = uStackX_10;
  puVar6[1] = param_3;
  *(undefined4 *)(puVar6 + 3) = param_4;
code_r0x000100103e00:
  qmutex_unlock(*(undefined8 *)(lStackX_8 + 0x48));
  return iVar1;
}

