// requested: get_scalar_bt
// resolved: get_scalar_bt @ 10028efa0


undefined8 get_scalar_bt(uint param_1)

{
  undefined8 *puVar1;
  longlong lVar2;
  char cVar3;
  uint uVar4;
  ulonglong uVar5;
  
                    /* 0x28efa0  765  get_scalar_bt */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  uVar4 = FUN_1001da070(*puVar1,0x3b);
  if (param_1 == (uVar4 & 0xff)) {
    return 7;
  }
  switch(param_1 - 1) {
  case 0:
    return 0x32;
  case 1:
  case 2:
    return 3;
  case 3:
    return 4;
  case 7:
    return 5;
  case 0xf:
    return 6;
  }
  lVar2 = puVar1[2];
  cVar3 = getinf(0x42);
  if (cVar3 == '\0') {
    uVar5 = *(ulonglong *)(lVar2 + 0x78);
  }
  else {
    uVar5 = getinf(0x42);
    uVar5 = uVar5 & 0xff;
  }
  if ((longlong)(int)param_1 == uVar5) {
    return 0x29;
  }
  if (((longlong)(int)param_1 == *(ulonglong *)(puVar1[2] + 0x78)) &&
     ((*(uint *)(puVar1[2] + 8) & 0x8000000) != 0)) {
    return 0x39;
  }
  return 0;
}

