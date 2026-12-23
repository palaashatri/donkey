// requested: dirtree_link_inode
// resolved: dirtree_link_inode @ 10033c030


char dirtree_link_inode(longlong param_1,undefined8 param_2,char param_3)

{
  char cVar1;
  longlong lVar2;
  longlong lVar3;
  undefined *puVar4;
  ulonglong uVar5;
  undefined *puStack_48;
  ulonglong uStack_40;
  ulonglong uStack_38;
  longlong lStack_30;
  longlong lStack_28;
  undefined8 uStack_20;
  
  lStack_30 = 0;
  lStack_28 = 0;
  uStack_20 = 0;
  cVar1 = (**(code **)(**(longlong **)(param_1 + 0x28) + 8))
                    (*(longlong **)(param_1 + 0x28),&lStack_30,param_2,0);
  if (cVar1 == '\0') {
    if (param_3 != '\0') {
      cVar1 = '\x02';
      goto code_r0x00010033781c;
    }
    FUN_10002cc20(&lStack_30,&UNK_1019bf8b0,param_2);
  }
  cVar1 = FUN_100337860(param_1,*(undefined8 *)(param_1 + 0x60),param_2,param_3);
  if (cVar1 == '\0') {
    FUN_100336f30(param_1,&puStack_48,*(undefined8 *)(param_1 + 0x60),1);
    lVar2 = lStack_28 + -1;
    if (lStack_28 == 0) {
      lVar2 = 0;
    }
    if (lVar2 != 0) {
      if (uStack_40 == 0) {
        lVar3 = 0;
      }
      else {
        lVar3 = uStack_40 - 1;
      }
      uVar5 = lVar2 + 1 + lVar3;
      if (uStack_38 < uVar5) {
        puStack_48 = (undefined *)qvector_reserve(&puStack_48,puStack_48,uVar5,1);
      }
      puStack_48[lVar2 + lVar3] = 0;
      uStack_40 = uVar5;
      func_0x0001015f0de4(puStack_48 + lVar3,lStack_30,lVar2);
    }
    puVar4 = &UNK_10198c24b;
    if (uStack_40 != 0) {
      puVar4 = puStack_48;
    }
    FUN_10006c370(0x43,*(undefined8 *)(param_1 + 0x20),puVar4,param_3);
    puVar4 = &UNK_10198c24b;
    if (uStack_40 != 0) {
      puVar4 = puStack_48;
    }
    FUN_100336330(param_1,0x43,puVar4,param_3);
    if (puStack_48 != (undefined *)0x0) {
      uStack_40 = 0;
      func_0x0001003afc60();
    }
  }
code_r0x00010033781c:
  if (lStack_30 != 0) {
    lStack_28 = 0;
    func_0x0001003afc60();
  }
  return cVar1;
}

