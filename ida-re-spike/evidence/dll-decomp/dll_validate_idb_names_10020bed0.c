// requested: validate_idb_names
// resolved: validate_idb_names @ 10020bed0


ulonglong validate_idb_names(undefined1 param_1)

{
  undefined8 uVar1;
  ulonglong uVar2;
  int iVar3;
  undefined *puVar4;
  longlong lVar5;
  longlong lVar6;
  ulonglong uVar7;
  undefined8 uStack_38;
  undefined8 uStack_30;
  longlong lStack_28;
  ulonglong uStack_20;
  undefined8 uStack_18;
  
  uVar1 = uRam0000000101fddb40;
  lStack_28 = 0;
  uStack_20 = 0;
  uStack_18 = 0;
  uStack_38 = FUN_1001d9660(uRam0000000101fddb40,&UNK_1019acbc0,param_1);
  uStack_30 = FUN_1001d9600(uVar1);
  iVar3 = FUN_100368e70(uVar1,&lStack_28,&uStack_38,param_1);
  if (iVar3 != 0) {
    iVar3 = 0;
    if (uStack_20 != 0) {
      lVar5 = 0;
      do {
        puVar4 = &UNK_10198c24b;
        if (*(longlong *)(lVar5 + 8 + lStack_28) != 0) {
          puVar4 = *(undefined **)(lVar5 + lStack_28);
        }
        FUN_10004bc80(&UNK_10198f5c8,puVar4);
        iVar3 = iVar3 + 1;
        lVar5 = lVar5 + 0x18;
      } while ((ulonglong)(longlong)iVar3 < uStack_20);
    }
    FUN_10004c210(&UNK_10198f5c4,&UNK_1019acbc0);
  }
  uVar2 = uStack_20;
  if (lStack_28 != 0) {
    lVar5 = lStack_28;
    if (uStack_20 != 0) {
      lVar6 = 0;
      uVar7 = uStack_20;
      do {
        if (*(longlong *)(lVar6 + lVar5) != 0) {
          *(undefined8 *)(lVar6 + 8 + lVar5) = 0;
          func_0x0001003afc60();
          *(undefined8 *)(lVar6 + lVar5) = 0;
          *(undefined8 *)(lVar6 + 0x10 + lVar5) = 0;
          lVar5 = lStack_28;
        }
        lVar6 = lVar6 + 0x18;
        uVar7 = uVar7 - 1;
      } while (uVar7 != 0);
    }
    uStack_20 = 0;
    func_0x0001003afc60(lVar5);
  }
  return uVar2 & 0xffffffff;
}

