// requested: append_struct_fields
// resolved: append_struct_fields @ 100096ff0


undefined8
append_struct_fields
          (undefined8 param_1,longlong *param_2,int param_3,undefined8 param_4,int param_5,
          undefined8 param_6,longlong param_7,undefined1 param_8)

{
  longlong *plVar1;
  longlong lVar2;
  undefined *puStack_38;
  longlong lStack_30;
  undefined8 uStack_28;
  undefined8 uStack_20;
  
                    /* 0x96ff0  50  append_struct_fields */
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  lVar2 = *(longlong *)(*plVar1 + 0x698);
  if ((*(int *)(lVar2 + 0x1c) == param_3) && (*(int *)(lVar2 + 0x18) == 0)) {
    if ((0 < param_5) && (*(longlong *)(lVar2 + 0x20) != 0)) {
      func_0x0001015f0de4(*(longlong *)(lVar2 + 0x20),param_4,(longlong)param_5 << 3);
    }
    *(int *)(lVar2 + 0x28) = param_5;
    *(longlong *)(lVar2 + 0x30) = *param_2;
    *(longlong *)(lVar2 + 0x38) = param_7;
    *(undefined4 *)(lVar2 + 0x18) = 1;
  }
  puStack_38 = &UNK_101993d50;
  lStack_30 = *plVar1;
  uStack_20 = param_6;
  *param_2 = *param_2 + param_7;
  uStack_28 = param_1;
  FUN_10007a370(plVar1,&puStack_38,param_4,param_5,param_2,param_8);
  *param_2 = *param_2 - param_7;
  return uStack_20;
}

