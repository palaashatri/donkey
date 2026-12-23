// requested: score_metadata
// resolved: score_metadata @ 100399a40


undefined4 score_metadata(longlong param_1)

{
  undefined *puStack_48;
  longlong *plStack_40;
  longlong lStack_38;
  longlong lStack_30;
  undefined8 uStack_28;
  undefined8 uStack_20;
  undefined4 uStack_18;
  undefined4 uStack_10;
  
                    /* 0x399a40  1587  score_metadata */
  plStack_40 = (longlong *)(param_1 + 0x20);
  lStack_38 = *plStack_40;
  lStack_30 = lStack_38 + *(longlong *)(param_1 + 0x28);
  uStack_28 = 0;
  uStack_20 = 0;
  uStack_18 = 0;
  puStack_48 = &UNK_1019c41f8;
  uStack_10 = 0;
  if (1 < *(ulonglong *)(param_1 + 8)) {
    uStack_10 = 500;
  }
  FUN_100397b80(&puStack_48);
  return uStack_10;
}

