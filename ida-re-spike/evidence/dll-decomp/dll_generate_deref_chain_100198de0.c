// requested: generate_deref_chain
// resolved: generate_deref_chain @ 100198de0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void generate_deref_chain
               (longlong *param_1,ulonglong param_2,undefined8 *param_3,undefined8 param_4)

{
  ulonglong uVar1;
  longlong lVar2;
  undefined8 uVar3;
  char cVar4;
  uint uVar5;
  longlong lVar6;
  longlong lVar7;
  int iVar8;
  undefined8 uStackX_8;
  undefined8 uStack_58;
  undefined8 uStack_50;
  ulonglong uStack_48;
  ulonglong uStack_40;
  undefined8 uStack_38;
  undefined1 uStack_30;
  
                    /* 0x198de0  521  generate_deref_chain */
  uStack_58 = *param_3;
  uVar3 = param_3[1];
  uStack_48 = 0;
  uStack_40 = 0;
  uStack_38 = 0;
  uStack_30 = (undefined1)param_4;
  uStack_50 = uVar3;
  if (_dbg != 0) {
    uStackX_8 = 0;
    cVar4 = (*_callui)(0x442,&uStackX_8,param_3,param_4,uStack_58);
    if (cVar4 != '\0') {
      uStack_38 = FUN_10013ab00(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x538,uStackX_8);
    }
  }
  lVar2 = param_1[4];
  iVar8 = (int)uVar3;
  uStack_48 = 0xffffffffffffffff;
  uStack_40 = param_2;
  while( true ) {
    FUN_100198330(&uStack_58,param_1);
    uVar1 = uStack_40;
    uStack_30 = 0;
    uStack_48 = uStack_40;
    if (*(ulonglong *)(*(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x18) + 0x10) <
        uStack_40) {
      return;
    }
    cVar4 = is_mapped(uStack_40);
    if (cVar4 == '\0') break;
    cVar4 = getinf_flag(3,4);
    if (cVar4 == '\0') {
      uVar5 = func_0x00010007c5f0(uVar1);
      uStack_40 = (ulonglong)uVar5;
    }
    else {
      uStack_40 = func_0x00010007c960();
    }
    iVar8 = iVar8 + -1;
    if (iVar8 < 1) {
      return;
    }
    lVar6 = param_1[4];
    if (lVar2 != lVar6) {
      lVar7 = lVar6 + -1;
      if (lVar6 == 0) {
        lVar7 = 0;
      }
      uVar1 = lVar7 + 2;
      if ((ulonglong)param_1[5] < uVar1) {
        lVar6 = qvector_reserve(param_1 + 3,param_1[3],uVar1,1);
        param_1[3] = lVar6;
      }
      param_1[4] = uVar1;
      *(undefined1 *)(lVar7 + param_1[3]) = 0x20;
      *(undefined1 *)(param_1[3] + 1 + lVar7) = 0;
    }
    (**(code **)(*param_1 + 0x30))(param_1,&UNK_10199f760,1);
  }
  return;
}

