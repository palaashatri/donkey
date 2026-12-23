// requested: extract_insn_opreprs_from_metadata
// resolved: extract_insn_opreprs_from_metadata @ 100393630


void extract_insn_opreprs_from_metadata(undefined8 param_1,ulonglong param_2,ulonglong param_3)

{
  undefined4 uVar1;
  int iVar2;
  undefined8 *puStack_38;
  ulonglong uStack_30;
  ulonglong uStack_28;
  undefined8 uStack_20;
  char cStack_18;
  undefined8 uStack_10;
  
                    /* 0x393630  424  extract_insn_opreprs_from_metadata */
  puStack_38 = (undefined8 *)&UNK_1019c40f8;
  uStack_20 = 0;
  cStack_18 = '\x01';
  uStack_30 = param_2;
  uStack_28 = param_3;
  uStack_10 = param_1;
  uVar1 = unpack_dd(&uStack_30,param_3);
  uStack_20._0_4_ = uVar1;
  if (uStack_30 < uStack_28) {
    do {
      iVar2 = unpack_dd(&uStack_30,uStack_28);
      if ((cStack_18 == '\0') && (iVar2 == 0)) {
        uStack_20._0_4_ = unpack_dd(&uStack_30,uStack_28);
        uStack_20._4_4_ = 0;
        cStack_18 = '\x01';
      }
      else {
        uStack_20._4_4_ = uStack_20._4_4_ + iVar2;
        if ((code *)*puStack_38 == FUN_10038c870) {
          iVar2 = FUN_10038c870();
        }
        else {
          iVar2 = (*(code *)*puStack_38)(&puStack_38);
        }
        if (iVar2 != 0) {
          return;
        }
        cStack_18 = '\0';
      }
    } while (uStack_30 < uStack_28);
  }
  return;
}

