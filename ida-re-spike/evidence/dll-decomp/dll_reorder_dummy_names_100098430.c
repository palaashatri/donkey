// requested: reorder_dummy_names
// resolved: reorder_dummy_names @ 100098430


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void reorder_dummy_names(void)

{
  undefined8 *puVar1;
  char cVar2;
  uint uVar3;
  longlong lVar4;
  ulonglong uVar5;
  ulonglong uVar6;
  undefined1 auStack_78 [32];
  undefined8 uStack_58;
  longlong lStack_48;
  ulonglong uStack_40;
  ulonglong uStack_38;
  undefined1 auStack_30 [10];
  undefined1 auStack_26 [6];
  ulonglong uStack_20;
  
                    /* 0x98430  1567  reorder_dummy_names */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  uStack_20 = _DAT_101fb7140 ^ (ulonglong)auStack_78;
  FUN_100056c60(&UNK_101993fb8);
  cVar2 = must_journal();
  if (cVar2 != '\0') {
    lStack_48 = 0;
    uStack_40 = 0;
    uStack_38 = 0;
    lVar4 = pack_dq(auStack_30,auStack_26,puVar1[0xf5]);
    uVar5 = uStack_40;
    lVar4 = lVar4 - (longlong)auStack_30;
    if (lVar4 != 0) {
      uVar6 = lVar4 + uStack_40;
      if (uVar6 < uStack_40) {
        uVar6 = 0x7fffffffffffffff;
      }
      if (uStack_40 < uVar6) {
        if (uStack_38 < uVar6) {
          lStack_48 = qvector_reserve(&lStack_48,lStack_48,uVar6,1);
        }
        func_0x0001015f0dcc(lStack_48 + uStack_40,0,uVar6 - uStack_40);
        uStack_40 = uVar6;
      }
      else if ((uVar6 != uStack_40) && (uVar6 < uStack_40)) {
        uStack_40 = uVar6;
      }
      func_0x0001015f0de4(lStack_48 + uVar5,auStack_30,lVar4);
    }
    func_0x00010010e9f0(0x8d,lStack_48,uStack_40);
    if (lStack_48 != 0) {
      uStack_40 = 0;
      qfree();
    }
  }
  puVar1[0xf5] = 0;
  netnode_supdel_all(puVar1[0xf4],0x41);
  netnode_supdel_all(puVar1[0xf3],0x41);
  uVar5 = FUN_1001da070(*puVar1,0x13);
  uVar3 = FUN_10006d8f0(puVar1,uVar5,4);
  if ((uVar3 & 0xc000) != 0x8000) {
    uStack_58 = 0;
    uVar5 = FUN_100073da0(puVar1,uVar5,0xffffffffffffffff,&UNK_10008cf50);
  }
  uVar6 = FUN_1001da070(*puVar1,0x14);
  if (uVar5 <= uVar6) {
    do {
      show_auto(uVar5,0);
      FUN_10008a540(puVar1,uVar5);
      uStack_58 = 0;
      uVar5 = FUN_100073da0(puVar1,uVar5,0xffffffffffffffff,&UNK_10008cf50);
      uVar6 = FUN_1001da070(*puVar1);
    } while (uVar5 <= uVar6);
  }
  (*_callui)(0x18,10,0,&callui);
  FUN_1015efaf0(uStack_20 ^ (ulonglong)auStack_78);
  return;
}

