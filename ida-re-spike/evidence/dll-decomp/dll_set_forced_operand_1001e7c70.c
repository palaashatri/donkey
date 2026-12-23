// requested: set_forced_operand
// resolved: set_forced_operand @ 1001e7c70


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void set_forced_operand(longlong param_1,uint param_2,char *param_3)

{
  undefined8 uVar1;
  char cVar2;
  undefined8 uVar3;
  uint uVar4;
  longlong lVar5;
  undefined *puVar6;
  undefined1 auStack_98 [32];
  undefined *puStack_78;
  longlong lStack_70;
  undefined8 uStack_68;
  undefined1 auStack_60 [8];
  undefined8 uStack_58;
  char cStack_4f;
  ulonglong uStack_48;
  
                    /* 0x1e7c70  1629  set_forced_operand */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)auStack_98;
  cVar2 = FUN_100072450(uVar1,param_1,param_3);
  if (cVar2 != '\0') {
    if (*param_3 == '\0') {
      if (param_2 < 8) {
        lVar5 = 0xfL << (((1 < param_2) + '\x05' + (char)param_2) * '\x04' & 0x3fU);
      }
      else {
        lVar5 = 0;
      }
      FUN_100067260(uVar1,param_1,lVar5);
      FUN_1000696c0(uVar1,param_1,param_2);
      cVar2 = xrefblk_t_first_from(auStack_60,param_1,2);
      while (cVar2 != '\0') {
        if (cStack_4f == '\x04') {
          FUN_1000acbc0(uVar1,param_1,uStack_58);
        }
        cVar2 = func_0x0001000b5690(auStack_60);
      }
      uVar4 = 0;
      do {
        if (uVar4 != (param_2 & 0xf)) {
          puStack_78 = (undefined *)0x0;
          lStack_70 = 0;
          uStack_68 = 0;
          lVar5 = get_forced_operand(&puStack_78,param_1,uVar4);
          if (0 < lVar5) {
            puVar6 = &UNK_10198c24b;
            if (lStack_70 != 0) {
              puVar6 = puStack_78;
            }
            FUN_1001e2b30(uVar1,param_1,puVar6);
          }
          if (puStack_78 != (undefined *)0x0) {
            lStack_70 = 0;
            qfree();
          }
        }
        uVar4 = uVar4 + 1;
      } while ((int)uVar4 < 8);
    }
    else {
      uVar3 = FUN_10006d8f0(uVar1,param_1,0);
      cVar2 = is_manual(uVar3,param_2);
      if ((cVar2 == '\0') &&
         (cVar2 = FUN_100077630(uVar1,param_1,0x99999909900000,param_2), cVar2 == '\0'))
      goto code_r0x0001001e5d3b;
      FUN_100077430(param_1,param_2,param_3);
      FUN_1001e2b30(uVar1,param_1,param_3);
    }
    FUN_10006c370(0x11,param_1,param_2);
    FUN_1000edaf0(uVar1,param_1,param_1 + 1,0x28);
  }
code_r0x0001001e5d3b:
  FUN_1015efaf0(uStack_48 ^ (ulonglong)auStack_98);
  return;
}

