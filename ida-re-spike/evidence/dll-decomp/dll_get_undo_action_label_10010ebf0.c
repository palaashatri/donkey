// requested: get_undo_action_label
// resolved: get_undo_action_label @ 10010ebf0


undefined8 get_undo_action_label(undefined8 param_1)

{
  longlong lVar1;
  
                    /* 0x10ebf0  829  get_undo_action_label */
  lVar1 = *(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x718) + 0x20);
  if (lVar1 == *(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x718) + 8)) {
    return 0;
  }
  FUN_10010d990(param_1,*(longlong *)(lVar1 + 8) + 0x10,1);
  return 1;
}

