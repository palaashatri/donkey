// requested: 0x180001000
// resolved: FUN_180001000 @ 180001000


undefined8 FUN_180001000(void)

{
  char cVar1;
  longlong lVar2;
  undefined8 uVar3;
  
  cVar1 = (**(code **)callui_exref)(0x35);
  if (cVar1 == '\0') {
    return 0;
  }
  lVar2 = func_0x00018001e122(0x738);
  uVar3 = 0;
  if (lVar2 != 0) {
    uVar3 = FUN_1800016c0(lVar2);
  }
  return uVar3;
}

