// requested: 0x1400010d0
// resolved: FUN_1400010d0 @ 1400010d0


void FUN_1400010d0(undefined8 param_1,undefined2 param_2,undefined8 param_3)

{
  int iVar1;
  byte bVar2;
  
  bVar2 = (byte)((ushort)param_2 >> 9) & 1;
  if (bVar2 == 0) {
    func_0x000140002172(&UNK_1400042d0,1);
    func_0x00014000211e(9,4);
    func_0x000140002124(3,4,0);
    func_0x000140002124(3,2,1);
  }
  iVar1 = func_0x0001400030b4(param_3,&UNK_1400042b0);
  if (iVar1 == 0) {
    FUN_140001a90(param_1,param_2);
  }
  else {
    FUN_1400015e0();
  }
  if (bVar2 == 0) {
    func_0x0001400021c6(&UNK_140004518,2);
  }
  return;
}

