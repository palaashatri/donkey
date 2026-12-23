// requested: del_segm
// resolved: del_segm @ 10020ed30


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined8 del_segm(undefined8 param_1,uint param_2)

{
  undefined8 *puVar1;
  bool bVar2;
  char cVar3;
  int iVar4;
  undefined8 *puVar5;
  undefined8 uVar6;
  undefined8 uVar7;
  undefined8 uVar8;
  undefined8 uVar9;
  
                    /* 0x20ed30  299  del_segm */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  puVar5 = (undefined8 *)FUN_10013ab00(puVar1 + 0xa7,param_1);
  if (puVar5 == (undefined8 *)0x0) {
    return 0;
  }
  if (((*(byte *)((longlong)puVar5 + 0x2c) & 8) == 0) && ((param_2 & 4) == 0)) {
    uVar7 = *puVar5;
    uVar9 = puVar5[6];
    uVar8 = puVar5[1];
    bVar2 = true;
    FUN_10006c370(0x13,uVar7);
    iVar4 = *(int *)(puVar1[3] + 0x18) * 2;
    FUN_1000524d0(0x4fc,iVar4,uVar7,iVar4,uVar8);
  }
  else {
    uVar7 = *puVar5;
    bVar2 = false;
    uVar9 = puVar5[6];
    uVar8 = puVar5[1];
    FUN_10006c370(0x13,uVar7);
  }
  if ((param_2 & 2) == 0) {
    FUN_10020d090(puVar1,uVar7,uVar8,(byte)param_2 & 1,
                  (*(byte *)((longlong)puVar5 + 0x2c) & 0x18) == 8);
  }
  FUN_10007fe70(*puVar1,uVar7,*(undefined4 *)(puVar5 + 2));
  FUN_10007fdf0(*puVar1,*(undefined4 *)(puVar5 + 3));
  FUN_10013a720(puVar1 + 0xa7,uVar7,1);
  uVar6 = ea2node(uVar7);
  func_0x000100364590(uVar6,10,0x41);
  func_0x000100080f60(*puVar1);
  FUN_10020d280(puVar1,uVar7,0xffffffffffffffff);
  FUN_10011c6d0(puVar1,uVar7,uVar8);
  if ((param_2 & 0x10) == 0) {
    cVar3 = FUN_100081d40(puVar1,uVar9);
    if (cVar3 == '\0') {
      FUN_100080190(puVar1,uVar9);
    }
  }
  if (bVar2) {
    iVar4 = getinf(4);
    setinf(4,iVar4 + 1);
  }
  (*_callui)(1);
  FUN_10006c370(0x14,uVar7,uVar8,param_2);
  return 1;
}

