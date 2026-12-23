// requested: handle_fixups_in_macro
// resolved: handle_fixups_in_macro @ 10009dfe0


ulonglong handle_fixups_in_macro
                    (undefined8 *param_1,undefined8 *param_2,short param_3,undefined4 param_4)

{
  undefined8 *puVar1;
  undefined8 *puVar2;
  code *pcVar3;
  undefined8 *puVar4;
  undefined8 *puVar5;
  undefined8 *puVar6;
  ulonglong uVar7;
  undefined8 *puVar8;
  undefined1 in_stack_ffffffffffffffc8 [16];
  undefined1 auVar9 [16];
  
                    /* 0x9dfe0  863  handle_fixups_in_macro */
  puVar4 = (undefined8 *)get_item_end(param_2);
  puVar5 = (undefined8 *)0x0;
  auVar9._14_2_ = 0;
  auVar9._0_14_ = in_stack_ffffffffffffffc8._2_14_;
  auVar9 = auVar9 << 0x10;
  puVar1 = *(undefined8 **)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 2000);
  puVar2 = (undefined8 *)puVar1[1];
  do {
    if (*(char *)((longlong)puVar2 + 0x19) == '\0') {
      puVar6 = puVar2;
      puVar8 = puVar1;
      do {
        if (param_2 < (undefined8 *)puVar6[4]) {
          puVar5 = (undefined8 *)*puVar6;
          puVar8 = puVar6;
        }
        else {
          puVar5 = (undefined8 *)puVar6[2];
        }
        puVar6 = puVar5;
      } while (*(char *)((longlong)puVar5 + 0x19) == '\0');
      if (puVar8 == puVar1) goto code_r0x00010009e071;
      puVar5 = (undefined8 *)puVar8[4];
      if (puVar5 <= param_2) {
        if (under_debugger == '\0') {
          interr(0x60b,puVar1,0,puVar2,auVar9);
          pcVar3 = (code *)swi(3);
          uVar7 = (*pcVar3)();
          return uVar7;
        }
        pcVar3 = (code *)swi(3);
        uVar7 = (*pcVar3)();
        return uVar7;
      }
      param_2 = puVar5;
    }
    else {
code_r0x00010009e071:
      param_2 = (undefined8 *)0xffffffffffffffff;
    }
    if (puVar4 <= param_2) {
      return (ulonglong)puVar5 & 0xffffffffffffff00;
    }
    puVar6 = puVar1;
    if (*(char *)((longlong)puVar2 + 0x19) == '\0') {
      puVar5 = puVar2;
      do {
        if ((undefined8 *)puVar5[4] < param_2) {
          puVar5 = puVar5 + 2;
        }
        else {
          puVar6 = puVar5;
        }
        puVar5 = (undefined8 *)*puVar5;
      } while (*(char *)((longlong)puVar5 + 0x19) == '\0');
    }
    if (((*(char *)((longlong)puVar6 + 0x19) == '\0') && ((undefined8 *)puVar6[4] <= param_2)) &&
       (puVar6 != puVar1)) {
      auVar9 = *(undefined1 (*) [16])(puVar6 + 5);
      puVar5 = (undefined8 *)(ulonglong)auVar9._0_4_;
      if (auVar9._0_2_ == param_3) {
        *(undefined4 *)(param_1 + 3) = param_4;
        *param_1 = 0xffffffffffffffff;
        return CONCAT71((uint7)auVar9._1_3_,1);
      }
    }
  } while( true );
}

