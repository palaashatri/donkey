// requested: 0x180001050
// resolved: FUN_180001050 @ 180001050


longlong FUN_180001050(void)

{
  char cVar1;
  int iVar2;
  longlong lVar3;
  char *pcVar4;
  longlong lVar5;
  longlong lStackX_8;
  
  iVar2 = func_0x000180020b52(5);
  if (iVar2 != 0x19) {
    lVar3 = func_0x000180020c24(0xffffffffffffffff,&UNK_180024ee8);
    if ((lVar3 != -1) && (cVar1 = func_0x000180020ba6(0,lVar3), cVar1 == '\0')) {
      lStackX_8 = 0;
      func_0x000180020c90(&lStackX_8,0x10);
      func_0x000180020c5a(lVar3,&lStackX_8,1);
      func_0x000180020c6c(&lStackX_8);
    }
    return 0;
  }
  pcVar4 = "+-[]():$ ";
  cVar1 = '+';
  do {
    pcVar4 = pcVar4 + 1;
    func_0x000180020c1e(4,cVar1,0xffffffff,1);
    cVar1 = *pcVar4;
  } while (cVar1 != '\0');
  lStackX_8 = func_0x000180020b3a(0xb58);
  if (lStackX_8 == 0) {
    lVar3 = 0;
  }
  else {
    lVar3 = FUN_180001310(lStackX_8);
  }
  cVar1 = func_0x000180020b64(lVar3 + 0x68,&UNK_18002549c,0,1);
  if (cVar1 != '\0') {
    lStackX_8 = 1;
    func_0x000180020b7c(*(undefined8 *)(lVar3 + 0x68),0,&lStackX_8,8,0x41);
  }
  func_0x000180020bd6(0,lVar3 + 0x8b0,lVar3,0);
  func_0x000180020bd6(3,lVar3 + 0x8c8,lVar3,0);
  func_0x000180020bd6(2,lVar3 + 0x8e0,lVar3,0);
  func_0x000180020bd6(1,lVar3 + 0x8f8,lVar3,0);
  func_0x000180020c12(&UNK_1800247b0);
  (**(code **)callui_exref)(0x449,lVar3 + 0x818);
  for (lVar5 = lVar3 + 0x998; lVar5 != lVar3 + 0xb58; lVar5 = lVar5 + 0x40) {
    cVar1 = (**(code **)callui_exref)(0x7f,lVar5);
    if (cVar1 != '\0') {
      (**(code **)callui_exref)(0x81,&UNK_1800256b8,*(undefined8 *)(lVar5 + 8),1);
    }
  }
  (**(code **)callui_exref)(0x81,&UNK_1800256f0,&UNK_1800256d0,1);
  (**(code **)callui_exref)(0x81,&UNK_180025720,&UNK_180025708,1);
  FUN_180003d20(lVar3 + 0x718);
  func_0x000180020bfa(0x18002e160,lVar3);
  return lVar3;
}

