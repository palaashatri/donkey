// requested: vloader_failure
// resolved: vloader_failure @ 10025f250


void vloader_failure(undefined *param_1,undefined8 param_2)

{
  code *pcVar1;
  char cVar2;
  undefined8 uStack_28;
  undefined8 uStack_20;
  undefined8 uStack_18;
  
                    /* 0x25f250  1880  vloader_failure */
  cVar2 = func_0x00010002bb60();
  if (cVar2 != '\0') {
    FUN_10025a180(param_1,param_2);
  }
  if (param_1 != (undefined *)0x0) {
    func_0x00010004c1f0(param_1,param_2);
  }
  if ((debug & 0x10) != 0) {
    if (param_1 == (undefined *)0x0) {
      param_1 = &UNK_10198f3cf;
    }
    FUN_10004bc80(&UNK_1019b23f8,param_1);
  }
  uStack_28 = 0;
  uStack_20 = 0;
  uStack_18 = 0;
  func_0x000100258700(&uStack_28);
  func_0x0001015f0dba(&uStack_28,&UNK_101f56158);
  pcVar1 = (code *)swi(3);
  (*pcVar1)();
  return;
}

