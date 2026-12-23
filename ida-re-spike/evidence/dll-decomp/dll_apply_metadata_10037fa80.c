// requested: apply_metadata
// resolved: apply_metadata @ 10037fa80


void apply_metadata(undefined8 param_1,undefined8 *param_2,uint param_3)

{
  undefined8 uVar1;
  longlong lVar2;
  undefined8 *puVar3;
  ulonglong uVar4;
  ulonglong uVar5;
  undefined *puStack_68;
  longlong *plStack_60;
  longlong lStack_58;
  longlong lStack_50;
  undefined8 uStack_48;
  undefined8 uStack_40;
  undefined4 uStack_38;
  longlong lStack_30;
  undefined8 uStack_28;
  byte bStack_20;
  
                    /* 0x37fa80  57  apply_metadata */
  uVar1 = uRam0000000101fddb40;
  lVar2 = get_func();
  if ((lVar2 != 0) && ((*(uint *)(lVar2 + 0x10) >> 0x10 & 1) == 0)) {
    FUN_10037d9a0(lVar2);
  }
  if ((param_3 & 1) == 0) {
    if (lVar2 == 0) goto code_r0x00010037fbac;
  }
  else {
    set_name(param_1,&UNK_10198f3cf,0x100);
    set_tinfo(param_1,0);
    func_0x00010007b9a0(param_1,0xc2000000);
    if (lVar2 == 0) goto code_r0x00010037fbac;
    FUN_10037db60(lVar2);
    set_func_cmt(lVar2,&UNK_10198f3cf,0);
    set_func_cmt(lVar2,&UNK_10198f3cf,1);
    puVar3 = (undefined8 *)func_0x000100255190(uVar1,lVar2);
    uVar5 = 0;
    if (*(int *)(lVar2 + 0x44) != 0) {
      do {
        uVar4 = func_0x00010007c440(*puVar3);
        if ((uVar4 & 2) != 0) {
          func_0x000100256a50(lVar2,*puVar3);
        }
        uVar5 = uVar5 + 1;
        puVar3 = puVar3 + 2;
      } while (uVar5 < *(uint *)(lVar2 + 0x44));
    }
    func_0x000100256a30(lVar2);
  }
  uVar5 = *(ulonglong *)(lVar2 + 0x10) | 0x10000;
  if ((param_3 >> 0x10 & 1) != 0) {
    uVar5 = *(ulonglong *)(lVar2 + 0x10) & 0xfffffffffffeffff;
  }
  *(ulonglong *)(lVar2 + 0x10) = uVar5;
  update_func(lVar2);
code_r0x00010037fbac:
  if (1 < (ulonglong)param_2[1]) {
    set_name(param_1,*param_2,0x900);
  }
  plStack_60 = param_2 + 4;
  lStack_58 = *plStack_60;
  lStack_50 = lStack_58 + param_2[5];
  uStack_48 = 0;
  uStack_40 = 0;
  uStack_38 = 0;
  puStack_68 = &UNK_1019c3750;
  lStack_30 = lVar2;
  uStack_28 = param_1;
  bStack_20 = (byte)param_3 & 1;
  FUN_100397b80(&puStack_68);
  return;
}

