// requested: set_sreg_at_next_code
// resolved: set_sreg_at_next_code @ 10010cf50


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void set_sreg_at_next_code(longlong param_1,ulonglong param_2,int param_3,longlong param_4)

{
  longlong *plVar1;
  longlong lVar2;
  uint uVar3;
  int iVar4;
  ulonglong uVar5;
  longlong lVar6;
  undefined1 auStack_238 [32];
  undefined1 *puStack_218;
  undefined1 uStack_210;
  undefined1 auStack_200 [56];
  undefined8 uStack_1c8;
  undefined1 auStack_1b8 [368];
  ulonglong uStack_48;
  
                    /* 0x10cf50  1686  set_sreg_at_next_code */
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)auStack_238;
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  lVar2 = *(longlong *)(*plVar1 + 0x6c8);
  if (*(char *)(lVar2 + 0x80) == '\0') {
    *(undefined1 *)(lVar2 + 0x80) = 1;
    puStack_218 = (undefined1 *)0x0;
    uVar5 = FUN_100073da0(plVar1,param_1,param_2,&UNK_1000b27e0);
    if (uVar5 < param_2) {
      lVar6 = FUN_100107900(plVar1,uVar5,param_3,0);
      if ((((lVar6 != param_4) && (lVar6 = plVar1[2], *(int *)(lVar6 + 0x44) <= param_3)) &&
          (param_3 <= *(int *)(lVar6 + 0x48))) && (param_3 != *(int *)(lVar6 + 0x50))) {
        uStack_210 = 0;
        puStack_218 = (undefined1 *)CONCAT71(puStack_218._1_7_,3);
        FUN_100105090(*plVar1,uVar5,param_3,param_4);
      }
    }
    uVar3 = FUN_10006d8f0(plVar1,param_1,4);
    if ((uVar3 & 0x600) == 0x600) {
      func_0x000100048a90(auStack_1b8);
      iVar4 = decode_insn(auStack_1b8,param_1);
      lVar6 = get_item_end(param_1);
      if ((longlong)iVar4 != lVar6 - param_1) {
        uStack_1c8 = 0;
        if (iVar4 == 0) {
          puStack_218 = auStack_200;
          FUN_100069bf0(plVar1,param_1,0,1);
        }
        else {
          FUN_100067cc0(plVar1,auStack_1b8,auStack_200);
        }
        FUN_1000edaf0(plVar1,param_1,param_1 + 1,0x28);
      }
    }
    *(undefined1 *)(lVar2 + 0x80) = 0;
  }
  FUN_1015efaf0(uStack_48 ^ (ulonglong)auStack_238);
  return;
}

