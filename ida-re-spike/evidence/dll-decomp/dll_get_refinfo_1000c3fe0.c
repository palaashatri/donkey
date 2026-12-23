// requested: get_refinfo
// resolved: get_refinfo @ 1000c3fe0


undefined8 get_refinfo(longlong param_1,undefined8 param_2,uint param_3)

{
  undefined8 *puVar1;
  char cVar2;
  undefined8 uVar3;
  uint uVar4;
  uint uVar5;
  int iVar6;
  
                    /* 0xc3fe0  760  get_refinfo */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  if (param_1 != 0) {
    if ((param_3 & 0xf) == 0xf) {
      uVar5 = 0;
      do {
        uVar4 = uVar5 & 0xf;
        if (uVar4 < 3) {
          iVar6 = 9;
          if ((uVar5 & 0x80) != 0) {
            iVar6 = 0xc;
          }
        }
        else if (uVar4 - 6 < 2) {
          iVar6 = ((uVar5 & 0x80 | 0x840) >> 6) - 6;
        }
        else {
          iVar6 = 0x12;
          if ((uVar5 & 0x80) != 0) {
            iVar6 = 0x15;
          }
        }
        cVar2 = FUN_1000c0c70(*puVar1,param_1,param_2,iVar6 + uVar4);
        if (cVar2 != '\0') {
          return 1;
        }
        uVar5 = uVar5 + 1;
      } while ((int)uVar5 < 8);
    }
    else if ((param_3 & 0xf) < 8) {
      func_0x0001000c1b00(param_3);
      uVar3 = FUN_1000c0c70(*puVar1,param_1);
      return uVar3;
    }
  }
  return 0;
}

