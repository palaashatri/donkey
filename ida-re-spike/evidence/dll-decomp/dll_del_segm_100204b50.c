// requested: del_segm
// resolved: del_segm @ 100204b50


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined8 del_segm(undefined4 param_1,uint param_2)

{
  undefined8 *puVar1;
  bool bVar2;
  char cVar3;
  undefined4 uVar4;
  int iVar5;
  undefined4 *puVar6;
  undefined4 uVar7;
  undefined4 uVar8;
  undefined4 uVar9;
  
                    /* 0x204b50  298  del_segm */
  puVar1 = *(undefined8 **)(lRam0000000101fc2c48 + 0x5a8);
  puVar6 = (undefined4 *)FUN_10012d770(puVar1 + 0x9e,param_1);
  if (puVar6 == (undefined4 *)0x0) {
    return 0;
  }
  if (((*(byte *)(puVar6 + 6) & 8) == 0) && ((param_2 & 4) == 0)) {
    uVar7 = *puVar6;
    uVar9 = puVar6[7];
    uVar8 = puVar6[1];
    bVar2 = true;
    FUN_10006a710(0x13,uVar7);
    iVar5 = *(int *)(puVar1[3] + 8) * 2;
    FUN_100051a90(0x4fc,iVar5,uVar7,iVar5,uVar8);
  }
  else {
    uVar7 = *puVar6;
    bVar2 = false;
    uVar9 = puVar6[7];
    uVar8 = puVar6[1];
    FUN_10006a710(0x13,uVar7);
  }
  if ((param_2 & 2) == 0) {
    FUN_100202fa0(puVar1,uVar7,uVar8,(byte)param_2 & 1,(*(byte *)(puVar6 + 6) & 0x18) == 8);
  }
  FUN_10007d530(*puVar1,uVar7,puVar6[2]);
  FUN_10007d4b0(*puVar1,puVar6[3]);
  FUN_10012d390(puVar1 + 0x9e,uVar7,1);
  uVar4 = ea2node(uVar7);
  func_0x000100356a50(uVar4,10,0x41);
  func_0x00010007e570(*puVar1);
  FUN_100203190(puVar1,uVar7,0xffffffff);
  FUN_1001163f0(puVar1,uVar7,uVar8);
  if ((param_2 & 0x10) == 0) {
    cVar3 = FUN_10007f250(puVar1,uVar9);
    if (cVar3 == '\0') {
      FUN_10007d850(puVar1,uVar9);
    }
  }
  if (bVar2) {
    iVar5 = getinf(4);
    setinf(4,iVar5 + 1);
  }
  (*_callui)(1);
  FUN_10006a710(0x14,uVar7,uVar8,param_2);
  return 1;
}

