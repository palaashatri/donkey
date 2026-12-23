// requested: idaplace_t__print
// resolved: idaplace_t__print @ 1000a5ad0


void idaplace_t__print(longlong param_1,undefined8 param_2)

{
  undefined8 *puVar1;
  undefined8 uVar2;
  uint uVar3;
  undefined *puVar4;
  undefined *puStack_28;
  longlong lStack_20;
  undefined8 uStack_18;
  
                    /* 0xa5ad0  918  idaplace_t__print */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  uVar2 = *(undefined8 *)(param_1 + 0x10);
  uVar3 = FUN_1001da070(*puVar1,0x30);
  puStack_28 = (undefined *)0x0;
  lStack_20 = 0;
  uStack_18 = 0;
  FUN_10008f920(puVar1,&puStack_28,uVar2,(uVar3 & 2) << 2 | 2);
  puVar4 = &UNK_10198c24b;
  if (lStack_20 != 0) {
    puVar4 = puStack_28;
  }
  FUN_10002cc20(param_2,&UNK_1019951c0,*(int *)(puVar1[3] + 0x18) * 2,uVar2,puVar4);
  if (puStack_28 != (undefined *)0x0) {
    lStack_20 = 0;
    func_0x0001003afc60();
  }
  return;
}

