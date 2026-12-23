// FUN_130019220 @ 130019220


bool FUN_130019220(longlong param_1,longlong param_2,char *param_3)

{
  short sVar1;
  char cVar2;
  short sVar3;
  undefined8 *puVar4;
  undefined1 uVar5;
  bool bVar6;
  
  if ((param_3[1] == '\x04') &&
     ((*(short *)(param_3 + 6) == 0xd || (*(short *)(param_3 + 6) == 0xa1)))) {
LAB_13001934a:
    bVar6 = true;
  }
  else {
    if (*param_3 == '\x02') {
      if ((((((*(short *)(param_2 + 0x18) == 0xe) && (*(short *)(param_2 + 0x2e) != 0xd)) &&
            (*(short *)(param_2 + 0x2e) != 0xa1)) && (*(char *)(param_2 + 0x51) == '\x01')) &&
          ((*(short *)(param_2 + 0x56) == 0xd || (*(short *)(param_2 + 0x56) == 0xa1)))) &&
         (*(char *)(param_2 + 0x79) == '\x05')) goto LAB_13001934a;
      puVar4 = (undefined8 *)get_func(*(undefined8 *)(param_2 + 0x10));
      if ((((*(short *)(param_2 + 0x18) == 0xe) || (*(short *)(param_2 + 0x18) == 0xc)) &&
          ((*(short *)(param_2 + 0x2e) != 0xd &&
           (((*(short *)(param_2 + 0x2e) != 0xa1 && (*(char *)(param_2 + 0x51) == '\x01')) &&
            (sVar1 = *(short *)(param_2 + 0x56), puVar4 != (undefined8 *)0x0)))))) &&
         ((sVar3 = FUN_1300105f0(param_1,*puVar4), sVar1 == sVar3 &&
          (*(char *)(param_2 + 0x79) == '\x05')))) {
        uVar5 = 0;
        if (*(short *)(param_2 + 0x18) == 0xc) {
          uVar5 = 2;
        }
        return (bool)uVar5;
      }
    }
    if (*param_3 == '\0') {
      if ((((param_3[1] == '\x05') && (*(longlong *)(param_3 + 8) == 0)) &&
          (*(short *)(param_2 + 0x18) == 0x17)) &&
         (((*(short *)(param_2 + 0x2e) != 0xd && (*(short *)(param_2 + 0x2e) != 0xa1)) &&
          ((*(char *)(param_2 + 0x51) == '\x01' &&
           ((*(short *)(param_2 + 0x56) == 0xd || (*(short *)(param_2 + 0x56) == 0xa1))))))))
      goto LAB_13001934a;
LAB_130019382:
      if (param_3[1] != '\x04') {
        return false;
      }
    }
    else {
      if ((*param_3 != '\x02') || (param_3[1] != '\x05')) goto LAB_130019382;
      param_3 = (char *)(param_2 + 0x50);
      if (param_3 == (char *)0x0) {
        return false;
      }
    }
    cVar2 = FUN_1300154d0(param_1,*(ulonglong *)(param_2 + 0x10),(uint)*(ushort *)(param_3 + 6));
    bVar6 = cVar2 != '\0';
  }
  return bVar6;
}

