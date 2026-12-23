// requested: validate_idb_names
// resolved: validate_idb_names @ 100201f00


ulonglong validate_idb_names(undefined1 param_1)

{
  undefined8 uVar1;
  ulonglong uVar2;
  int iVar3;
  undefined *puVar4;
  longlong lVar5;
  longlong lVar6;
  ulonglong uVar7;
  undefined4 uStackX_20;
  undefined4 uStackX_24;
  longlong lStack_38;
  ulonglong uStack_30;
  undefined8 uStack_28;
  
  uVar1 = uRam0000000101fc2c48;
  lStack_38 = 0;
  uStack_30 = 0;
  uStack_28 = 0;
  uStackX_20 = FUN_1001d07c0(uRam0000000101fc2c48,&UNK_101994140,param_1);
  uStackX_24 = FUN_1001d0770(uVar1);
  iVar3 = FUN_10035a450(uVar1,&lStack_38,&uStackX_20,param_1);
  if (iVar3 != 0) {
    iVar3 = 0;
    if (uStack_30 != 0) {
      lVar5 = 0;
      do {
        puVar4 = &UNK_101974243;
        if (*(longlong *)(lVar5 + 8 + lStack_38) != 0) {
          puVar4 = *(undefined **)(lVar5 + lStack_38);
        }
        FUN_10004b3f0(&UNK_1019775c0,puVar4);
        iVar3 = iVar3 + 1;
        lVar5 = lVar5 + 0x18;
      } while ((ulonglong)(longlong)iVar3 < uStack_30);
    }
    FUN_10004b970(&UNK_1019775bc,&UNK_101994140);
  }
  uVar2 = uStack_30;
  if (lStack_38 != 0) {
    lVar5 = lStack_38;
    if (uStack_30 != 0) {
      lVar6 = 0;
      uVar7 = uStack_30;
      do {
        if (*(longlong *)(lVar6 + lVar5) != 0) {
          *(undefined8 *)(lVar6 + 8 + lVar5) = 0;
          func_0x0001003a0e10();
          *(undefined8 *)(lVar6 + lVar5) = 0;
          *(undefined8 *)(lVar6 + 0x10 + lVar5) = 0;
          lVar5 = lStack_38;
        }
        lVar6 = lVar6 + 0x18;
        uVar7 = uVar7 - 1;
      } while (uVar7 != 0);
    }
    uStack_30 = 0;
    func_0x0001003a0e10(lVar5);
  }
  return uVar2 & 0xffffffff;
}

