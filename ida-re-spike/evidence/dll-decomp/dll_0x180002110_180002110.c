// requested: 0x180002110
// resolved: FUN_180002110 @ 180002110


undefined8 FUN_180002110(void)

{
  int iVar1;
  longlong lVar2;
  undefined8 uVar3;
  
  iVar1 = func_0x000180015c25(5);
  if (((iVar1 != 0x19) && (iVar1 != 0x12)) && (iVar1 != 0xb)) {
    return 0;
  }
  lVar2 = func_0x000180015c13(0x1f0);
  uVar3 = 0;
  if (lVar2 != 0) {
    uVar3 = FUN_180002bd0(lVar2);
  }
  return uVar3;
}

