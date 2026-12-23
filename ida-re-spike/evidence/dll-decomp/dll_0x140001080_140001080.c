// requested: 0x140001080
// resolved: FUN_140001080 @ 140001080


undefined8 FUN_140001080(undefined8 param_1,undefined8 param_2,undefined8 param_3)

{
  char cVar1;
  
  if (cRam000000014001434d != '\0') {
    FUN_140006220(param_1,&UNK_14000f518,0x24);
    FUN_140006220(param_2,&UNK_14000f704,6);
    return 0x800c;
  }
  cVar1 = FUN_14000a5c0(param_3,0,1,0);
  if (cVar1 == '\0') {
    return 0;
  }
  FUN_140006220(param_1,&UNK_14000f540,0x1e);
  FUN_140006220(param_2,&UNK_14000f704,6);
  cRam000000014001434d = 1;
  return 0xc00c;
}

