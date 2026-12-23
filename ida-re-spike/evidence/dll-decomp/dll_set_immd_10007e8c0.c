// requested: set_immd
// resolved: set_immd @ 10007e8c0


ulonglong set_immd(undefined8 param_1)

{
  undefined8 uVar1;
  byte bVar2;
  uint uVar3;
  
                    /* 0x7e8c0  1646  set_immd */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  uVar3 = FUN_10006d8f0(uVar1,param_1,4);
  if ((uVar3 & 0x600) != 0x600) {
    return (ulonglong)(uint3)((uVar3 & 0x600) >> 8) << 8;
  }
  bVar2 = FUN_100077350(uVar1,param_1,0x40000000);
  if ((bVar2 != 0) && (pcRam0000000101fddab8 != (code *)0x0)) {
    (*pcRam0000000101fddab8)(param_1,1);
  }
  return (ulonglong)bVar2;
}

