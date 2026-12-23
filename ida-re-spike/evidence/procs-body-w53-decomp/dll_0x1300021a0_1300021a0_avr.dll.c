// requested: 0x1300021a0
// resolved: FUN_1300021a0 @ 1300021a0


void FUN_1300021a0(longlong param_1,undefined8 param_2)

{
  undefined8 uVar1;
  undefined *puVar2;
  undefined *puStack_28;
  longlong lStack_20;
  undefined8 uStack_18;
  
  uVar1 = func_0x00013000536c(0x10);
  puStack_28 = (undefined *)0x0;
  lStack_20 = 0;
  uStack_18 = 0;
  func_0x00013000539c(&puStack_28,uVar1,1,0);
  puVar2 = &UNK_130007599;
  if (lStack_20 != 0) {
    puVar2 = puStack_28;
  }
  FUN_130002480(param_2,0xffff,&UNK_130008048,*(undefined8 *)(*(longlong *)(param_1 + 0x18) + 0x28),
                *(undefined8 *)(*(longlong *)(param_1 + 0x18) + 0x30),puVar2);
  if (puStack_28 != (undefined *)0x0) {
    lStack_20 = 0;
    func_0x000130005360();
  }
  return;
}

