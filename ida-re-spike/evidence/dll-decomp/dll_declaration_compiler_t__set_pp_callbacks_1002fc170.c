// requested: declaration_compiler_t__set_pp_callbacks
// resolved: declaration_compiler_t__set_pp_callbacks @ 1002fc170


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void declaration_compiler_t__set_pp_callbacks
               (longlong param_1,longlong *param_2,longlong *param_3,longlong *param_4)

{
  longlong lVar1;
  undefined8 *puVar2;
  longlong *plVar3;
  undefined1 auStack_a8 [32];
  longlong alStack_88 [7];
  longlong *plStack_50;
  ulonglong uStack_48;
  
                    /* 0x2fc170  268  declaration_compiler_t__set_pp_callbacks */
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)auStack_a8;
  lVar1 = *(longlong *)(param_1 + 0x20);
  plStack_50 = (longlong *)0x0;
  puVar2 = (undefined8 *)param_2[7];
  if (puVar2 != (undefined8 *)0x0) {
    plStack_50 = (longlong *)(**(code **)*puVar2)(puVar2,alStack_88);
  }
  FUN_1000652a0(alStack_88,lVar1 + 0x1f0);
  if (plStack_50 != (longlong *)0x0) {
    (**(code **)(*plStack_50 + 0x20))(plStack_50,plStack_50 != alStack_88);
  }
  FUN_1002e8f60(*(longlong *)(param_1 + 0x20) + 0x230,param_3);
  FUN_1002e8f60(*(longlong *)(param_1 + 0x20) + 0x270,param_4);
  plVar3 = (longlong *)param_2[7];
  if (plVar3 != (longlong *)0x0) {
    (**(code **)(*plVar3 + 0x20))(plVar3,plVar3 != param_2);
    param_2[7] = 0;
  }
  plVar3 = (longlong *)param_3[7];
  if (plVar3 != (longlong *)0x0) {
    (**(code **)(*plVar3 + 0x20))(plVar3,plVar3 != param_3);
    param_3[7] = 0;
  }
  plVar3 = (longlong *)param_4[7];
  if (plVar3 != (longlong *)0x0) {
    (**(code **)(*plVar3 + 0x20))(plVar3,plVar3 != param_4);
    param_4[7] = 0;
  }
  FUN_1015efaf0(uStack_48 ^ (ulonglong)auStack_a8);
  return;
}

