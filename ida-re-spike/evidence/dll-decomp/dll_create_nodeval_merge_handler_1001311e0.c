// requested: create_nodeval_merge_handler
// resolved: create_nodeval_merge_handler @ 1001311e0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void create_nodeval_merge_handler
               (undefined8 *param_1,undefined8 param_2,undefined4 param_3,longlong param_4,
               undefined1 param_5,uint param_6,longlong *param_7,char param_8)

{
  longlong *plVar1;
  undefined8 *puVar2;
  char cVar3;
  longlong lVar4;
  uint uVar5;
  undefined1 auStack_c8 [32];
  uint uStack_a8;
  undefined1 *puStack_a0;
  undefined1 *puStack_98;
  undefined1 auStack_90 [56];
  undefined8 uStack_58;
  longlong *plStack_50;
  ulonglong uStack_48;
  
                    /* 0x1311e0  232  create_nodeval_merge_handler */
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)auStack_c8;
  plStack_50 = param_7;
  if (((param_8 == '\0') || (param_4 == 0)) ||
     (cVar3 = (**(code **)(*(longlong *)*param_1 + 8))((longlong *)*param_1,param_4), cVar3 != '\0')
     ) {
    uVar5 = param_6 | 0x4000;
    if (param_7[7] != 0) {
      uVar5 = param_6;
    }
    lVar4 = FUN_10012e240(param_1,param_2,uVar5);
    *(undefined4 *)(lVar4 + 0x90) = param_3;
    puStack_98 = auStack_90;
    uStack_58 = 0;
    puVar2 = (undefined8 *)param_7[7];
    if (puVar2 != (undefined8 *)0x0) {
      uStack_58 = (**(code **)*puVar2)(puVar2,auStack_90);
    }
    puStack_a0 = auStack_90;
    uStack_a8 = uVar5;
    FUN_100128110(lVar4,param_3,param_4,param_5);
    plVar1 = (longlong *)param_7[7];
    if (plVar1 != (longlong *)0x0) {
      (**(code **)(*plVar1 + 0x20))(plVar1,plVar1 != param_7);
      param_7[7] = 0;
    }
  }
  else {
    plVar1 = (longlong *)param_7[7];
    if (plVar1 != (longlong *)0x0) {
      (**(code **)(*plVar1 + 0x20))(plVar1,plVar1 != param_7);
      param_7[7] = 0;
    }
  }
  FUN_1015efaf0(uStack_48 ^ (ulonglong)auStack_c8);
  return;
}

