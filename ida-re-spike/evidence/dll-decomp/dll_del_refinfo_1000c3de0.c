// requested: del_refinfo
// resolved: del_refinfo @ 1000c3de0


undefined8 del_refinfo(undefined8 param_1,uint param_2)

{
  undefined8 *puVar1;
  int iVar2;
  undefined8 uVar3;
  longlong lVar4;
  undefined8 uStackX_18;
  
                    /* 0xc3de0  297  del_refinfo */
  param_2 = param_2 & 0xf;
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  if (param_2 == 0xf) {
    uVar3 = *puVar1;
    uStackX_18 = ea2node();
    func_0x000100363930(&uStackX_18,uVar3,9,0x53);
    uVar3 = *puVar1;
    uStackX_18 = ea2node(param_1);
    func_0x000100363930(&uStackX_18,uVar3,10,0x53);
    uVar3 = *puVar1;
    uStackX_18 = ea2node(param_1);
    lVar4 = 0xb;
  }
  else {
    if (8 < param_2) {
      return 0;
    }
    uVar3 = *puVar1;
    uStackX_18 = ea2node();
    iVar2 = func_0x0001000c1b00(param_2);
    lVar4 = (longlong)iVar2;
  }
  func_0x000100363930(&uStackX_18,uVar3,lVar4,0x53);
  return 1;
}

