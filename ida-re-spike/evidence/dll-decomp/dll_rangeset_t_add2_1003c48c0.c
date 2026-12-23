// requested: rangeset_t_add2
// resolved: rangeset_t_add2 @ 1003c48c0


undefined1 rangeset_t_add2(longlong param_1,longlong *param_2)

{
  char cVar1;
  ulonglong *puVar2;
  undefined1 uVar3;
  undefined1 uVar4;
  longlong lStack_58;
  undefined8 uStack_50;
  undefined8 uStack_48;
  longlong lStack_40;
  longlong lStack_38;
  undefined8 uStack_30;
  int iStack_28;
  char cStack_24;
  
  uVar3 = 0;
                    /* 0x3c48c0  1475  rangeset_t_add2 */
  uVar4 = 0;
  puVar2 = (ulonglong *)*param_2;
  if (puVar2 != puVar2 + param_2[1] * 2) {
    do {
      if ((param_1 != 0) && (*puVar2 < puVar2[1])) {
        iStack_28 = *(int *)(param_1 + 0x20);
        lStack_40 = 0;
        lStack_38 = 0;
        uStack_30 = 0;
        if (iStack_28 == -1) {
code_r0x0001003c4946:
          cStack_24 = '\0';
        }
        else {
          cVar1 = must_journal();
          cStack_24 = '\x01';
          if (cVar1 == '\0') goto code_r0x0001003c4946;
        }
        cVar1 = FUN_1003c3af0(param_1,puVar2,&lStack_40);
        if (((cVar1 != '\0') && (cStack_24 != '\0')) && (lStack_38 != 0)) {
          lStack_58 = 0;
          uStack_50 = 0;
          uStack_48 = 0;
          FUN_1003c4100(&lStack_40,&lStack_58);
          func_0x00010010e9f0(iStack_28,lStack_58,uStack_50);
          lStack_38 = 0;
          if (lStack_58 != 0) {
            uStack_50 = 0;
            qfree();
          }
        }
        if (lStack_40 != 0) {
          lStack_38 = 0;
          qfree();
        }
        uVar4 = uVar3;
        if (cVar1 != '\0') {
          uVar4 = 1;
          uVar3 = 1;
        }
      }
      puVar2 = puVar2 + 2;
    } while (puVar2 != (ulonglong *)(param_2[1] * 0x10 + *param_2));
  }
  return uVar4;
}

