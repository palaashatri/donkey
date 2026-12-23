// requested: change_segment_status
// resolved: change_segment_status @ 10007b820


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int change_segment_status(undefined8 *param_1,char param_2)

{
  char cVar1;
  longlong *plVar2;
  undefined8 *puVar3;
  longlong *plVar4;
  int iVar5;
  uint uVar6;
  ushort uVar7;
  byte bVar8;
  longlong lStack_28;
  undefined8 uStack_20;
  
                    /* 0x7b820  160  change_segment_status */
  puVar3 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  if (param_1 == (undefined8 *)0x0) {
    return -2;
  }
  if (puVar3[0x51] == 0) {
    return -1;
  }
  func_0x000100084760(param_1,1);
  bVar8 = 0;
  FUN_1000c0820(puVar3,0);
  if (param_2 == '\0') {
    bVar8 = (byte)*(ushort *)((longlong)param_1 + 0x2c) >> 3 & 1;
    iVar5 = FUN_1000beca0(puVar3,param_1);
    if (iVar5 != 0) goto code_r0x000100066917;
  }
  else if ((*(ushort *)((longlong)param_1 + 0x2c) & 8) == 0) {
    FUN_100076b50(&UNK_101992d88,*param_1,param_1[1]);
    *(int *)(puVar3 + 0x54) = *(int *)(puVar3 + 0x54) + 1;
    lStack_28 = 0;
    uStack_20 = 0;
    lStack_28 = FUN_1015ef998(0x38);
    *(longlong *)lStack_28 = lStack_28;
    *(longlong *)(lStack_28 + 8) = lStack_28;
    *(longlong *)(lStack_28 + 0x10) = lStack_28;
    *(undefined2 *)(lStack_28 + 0x18) = 0x101;
    FUN_100067730(puVar3,&lStack_28,param_1,0);
    FUN_10006ab30(puVar3,*param_1,param_1[1]);
    FUN_100065b50(puVar3,puVar3 + 0x5d,&lStack_28,0xa0);
    if (0 < *(int *)(puVar3 + 0x54)) {
      *(int *)(puVar3 + 0x54) = *(int *)(puVar3 + 0x54) + -1;
    }
    bVar8 = 1;
    cVar1 = *(char *)((longlong)*(longlong **)(lStack_28 + 8) + 0x19);
    plVar4 = *(longlong **)(lStack_28 + 8);
    while (cVar1 == '\0') {
      FUN_100060fa0(&lStack_28,&lStack_28,plVar4[2]);
      plVar2 = (longlong *)*plVar4;
      func_0x0001015ef9d4(plVar4,0x38);
      plVar4 = plVar2;
      cVar1 = *(char *)((longlong)plVar2 + 0x19);
    }
    func_0x0001015ef9d4(lStack_28,0x38);
  }
  uVar7 = *(ushort *)((longlong)param_1 + 0x2c) | 8;
  if (param_2 == '\0') {
    uVar7 = *(ushort *)((longlong)param_1 + 0x2c) & 0xfff7;
  }
  *(ushort *)((longlong)param_1 + 0x2c) = uVar7;
  update_segm(param_1);
  if ((bVar8 != 0) && ((*_callui)(1), param_2 == '\0')) {
    uVar6 = FUN_1001da070(*puVar3,3);
    FUN_1001dea50(*puVar3,3,uVar6 | 0x100);
  }
  iVar5 = 0;
code_r0x000100066917:
  func_0x000100084760(param_1,0);
  return iVar5;
}

