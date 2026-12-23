// requested: 0x180051800
// resolved: FUN_180051800 @ 180051800


undefined8 FUN_180051800(void)

{
  char cVar1;
  int iVar2;
  longlong lVar3;
  undefined8 uVar4;
  
  lVar3 = func_0x0001800550ba();
  if (*(int *)(lVar3 + 4) == 0) {
    cVar1 = func_0x0001800550ae(3,4);
    if (cVar1 != '\0') {
      iVar2 = func_0x000180055072(5);
      if (iVar2 == 0xb) {
        iVar2 = func_0x000180055072(99);
        if ((iVar2 != 0xb0) && (iVar2 != 0x100)) {
          lVar3 = func_0x0001800550d8(&UNK_18005fa20,1);
          if (lVar3 != 0) {
            lVar3 = func_0x000180054efe(0xdb0);
            uVar4 = 0;
            if (lVar3 != 0) {
              uVar4 = FUN_1800533f0(lVar3);
            }
                    /* WARNING: Could not recover jumptable at 0x0001800550cc. Too many branches */
                    /* WARNING: Treating indirect jump as call */
            uVar4 = set_module_data(0x18006b280,uVar4);
            return uVar4;
          }
        }
      }
    }
  }
  return 0;
}

