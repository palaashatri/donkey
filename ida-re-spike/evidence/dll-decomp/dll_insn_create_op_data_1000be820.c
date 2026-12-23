// requested: insn_create_op_data
// resolved: insn_create_op_data @ 1000be820


ulonglong insn_create_op_data(longlong param_1,ulonglong param_2,int param_3,undefined1 param_4)

{
  undefined8 *puVar1;
  byte bVar2;
  char cVar3;
  ulonglong uVar4;
  undefined8 uVar5;
  ulonglong uVar6;
  longlong lVar7;
  undefined *puStack_58;
  code *pcStack_50;
  undefined **ppuStack_20;
  
                    /* 0xbe820  955  insn_create_op_data */
  puVar1 = *(undefined8 **)(uRam0000000101fddb40 + 0x668);
  uVar4 = uRam0000000101fddb40;
  if ((param_2 != 0xffffffffffffffff) &&
     ((param_3 < 0 ||
      (uVar4 = FUN_10008e860(puVar1,(longlong)param_3 + *(longlong *)(param_1 + 0x10),param_2),
      uVar4 == param_2)))) {
    uVar5 = FUN_10006d8f0(puVar1,param_2,4);
    bVar2 = FUN_1001da070(*puVar1,9);
    uVar6 = (ulonglong)bVar2;
    if ((bVar2 == 0) || (cVar3 = is_spec_ea(param_2), cVar3 == '\0')) {
      uVar6 = FUN_1000b90f0(param_4,uVar5);
      uVar4 = 0;
      if (uVar6 == 0) goto code_r0x0001000be92a;
    }
    if (-1 < (longlong)uVar6) {
      uVar4 = FUN_1000b9a90(puVar1,param_2,uVar6 & 0xffffffff);
      if ((char)uVar4 == '\0') {
        return uVar4;
      }
code_r0x0001000be93a:
      ppuStack_20 = (undefined **)0x0;
      uVar5 = get_dtype_flag(param_4);
      uVar4 = FUN_100068080(puVar1,param_2,uVar5,uVar6,0xffffffffffffffff,&puStack_58);
      return uVar4;
    }
    uVar6 = -uVar6;
    lVar7 = FUN_10006dd90();
    uVar4 = lVar7 - param_2;
    if ((uVar4 < uVar6) &&
       (uVar4 = FUN_1000b9a90(puVar1,param_2,uVar6 & 0xffffffff), (char)uVar4 != '\0')) {
      puStack_58 = &UNK_101996248;
      pcStack_50 = FUN_1000b9b40;
      ppuStack_20 = &puStack_58;
      uVar4 = FUN_100069bf0(puVar1,param_2,0x18,uVar6,&puStack_58);
      if ((char)uVar4 != '\0') goto code_r0x0001000be93a;
    }
  }
code_r0x0001000be92a:
  return uVar4 & 0xffffffffffffff00;
}

