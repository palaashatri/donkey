// requested: register_undo_handler
// resolved: register_undo_handler @ 10010ed70


void register_undo_handler(int param_1,undefined8 param_2,undefined8 param_3,char param_4)

{
  ulonglong uVar1;
  undefined8 *puVar2;
  longlong lVar3;
  undefined8 uVar4;
  longlong lVar5;
  longlong lVar6;
  ulonglong uVar7;
  ulonglong uVar8;
  undefined8 uStack_38;
  undefined8 uStack_30;
  undefined8 uStack_28;
  undefined8 uStack_20;
  
                    /* 0x10ed70  1550  register_undo_handler */
  if (param_4 == '\0') {
    param_3 = 0;
    param_2 = 0;
  }
  lVar3 = *(longlong *)(lRam0000000101fddb40 + 0x718);
  uVar1 = *(ulonglong *)(lVar3 + 0x30);
  uVar7 = (ulonglong)param_1;
  if ((uVar1 <= uVar7) && (uVar8 = (ulonglong)(param_1 + 1), uVar8 != uVar1)) {
    uStack_38 = 0;
    uStack_30 = 0;
    if (uVar8 < uVar1) {
      *(ulonglong *)(lVar3 + 0x30) = uVar8;
    }
    else if (uVar1 < uVar8) {
      puVar2 = *(undefined8 **)(lVar3 + 0x28);
      if ((&uStack_38 < puVar2) || (puVar2 + *(longlong *)(lVar3 + 0x38) * 2 <= &uStack_38)) {
        if (*(ulonglong *)(lVar3 + 0x38) < uVar8) {
          uVar4 = qvector_reserve(lVar3 + 0x28,puVar2,uVar8,0x10);
          *(undefined8 *)(lVar3 + 0x28) = uVar4;
        }
        uVar1 = *(ulonglong *)(lVar3 + 0x30);
        if (uVar1 < uVar8) {
          lVar6 = uVar8 - uVar1;
          lVar5 = uVar1 << 4;
          do {
            puVar2 = (undefined8 *)(lVar5 + *(longlong *)(lVar3 + 0x28));
            *puVar2 = uStack_38;
            puVar2[1] = uStack_30;
            lVar6 = lVar6 + -1;
            lVar5 = lVar5 + 0x10;
          } while (lVar6 != 0);
        }
      }
      else {
        uStack_28 = 0;
        uStack_20 = 0;
        if (*(ulonglong *)(lVar3 + 0x38) < uVar8) {
          uVar4 = qvector_reserve(lVar3 + 0x28,puVar2,uVar8,0x10);
          *(undefined8 *)(lVar3 + 0x28) = uVar4;
        }
        uVar1 = *(ulonglong *)(lVar3 + 0x30);
        if (uVar1 < uVar8) {
          lVar6 = uVar8 - uVar1;
          lVar5 = uVar1 << 4;
          do {
            puVar2 = (undefined8 *)(lVar5 + *(longlong *)(lVar3 + 0x28));
            *puVar2 = uStack_28;
            puVar2[1] = uStack_20;
            lVar6 = lVar6 + -1;
            lVar5 = lVar5 + 0x10;
          } while (lVar6 != 0);
        }
      }
      *(ulonglong *)(lVar3 + 0x30) = uVar8;
    }
  }
  *(undefined8 *)(*(longlong *)(lVar3 + 0x28) + uVar7 * 0x10) = param_2;
  *(undefined8 *)(*(longlong *)(lVar3 + 0x28) + 8 + uVar7 * 0x10) = param_3;
  return;
}

