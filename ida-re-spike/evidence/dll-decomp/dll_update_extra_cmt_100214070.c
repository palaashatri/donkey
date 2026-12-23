// requested: update_extra_cmt
// resolved: update_extra_cmt @ 100214070


ulonglong update_extra_cmt(undefined8 param_1,int param_2,longlong param_3)

{
  longlong lVar1;
  undefined8 *puVar2;
  char cVar3;
  longlong lVar4;
  undefined *puVar5;
  undefined8 uVar6;
  ulonglong in_RAX;
  ulonglong uVar7;
  int iVar8;
  undefined *puStack_48;
  longlong lStack_40;
  undefined8 uStack_38;
  
                    /* 0x214070  1836  update_extra_cmt */
  puVar2 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  if ((param_3 != 0) && (param_2 != 1999)) {
    iVar8 = 2000;
    if (param_2 < 2000) {
      iVar8 = 1000;
    }
    in_RAX = (ulonglong)(uint)(param_2 - iVar8);
    if (param_2 - iVar8 < 1000) {
      puStack_48 = (undefined *)0x0;
      lStack_40 = 0;
      uStack_38 = 0;
      lVar4 = func_0x0001015f0e20(param_3);
      lVar1 = lVar4 + 1;
      puVar5 = (undefined *)0x0;
      if (lVar1 != 0) {
        puVar5 = (undefined *)qvector_reserve(&puStack_48,0,lVar1,1);
        puStack_48 = puVar5;
      }
      lStack_40 = lVar1;
      func_0x0001015f0dc6(puVar5,param_3,lVar4);
      puStack_48[lVar4] = 0;
      func_0x000100095e50(&puStack_48);
      uVar6 = FUN_10006ac40(puVar2,param_1);
      puVar5 = &UNK_10198c24b;
      if (lStack_40 != 0) {
        puVar5 = puStack_48;
      }
      cVar3 = netnode_supset(uVar6,(longlong)param_2,puVar5,0,0x53);
      if (cVar3 == '\0') {
        uVar7 = 0;
      }
      else {
        if ((param_2 == 1000) || (param_2 == 2000)) {
          FUN_100077190(*puVar2,param_1,0x2000);
        }
        puVar5 = &UNK_10198c24b;
        if (lStack_40 != 0) {
          puVar5 = puStack_48;
        }
        FUN_10006c370(0x3a,param_1,param_2,puVar5);
        uVar7 = 1;
      }
      if (puStack_48 != (undefined *)0x0) {
        lStack_40 = 0;
        qfree();
      }
      return uVar7;
    }
  }
  return in_RAX & 0xffffffffffffff00;
}

