// requested: calc_number_of_children
// resolved: calc_number_of_children @ 1001f3080


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void calc_number_of_children(ulonglong *param_1,undefined8 *param_2,char param_3)

{
  undefined8 uVar1;
  code *pcVar2;
  byte bVar3;
  char cVar4;
  int iVar5;
  undefined8 uVar6;
  longlong lVar7;
  ulonglong uVar8;
  byte bVar9;
  undefined1 auStack_98 [32];
  undefined4 uStack_78;
  undefined8 uStack_70;
  ulonglong uStack_68;
  undefined8 uStack_60;
  undefined8 uStack_58;
  ulonglong auStack_50 [2];
  ulonglong uStack_40;
  
                    /* 0x1f3080  137  calc_number_of_children */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  uStack_40 = _DAT_101fb7140 ^ (ulonglong)auStack_98;
  bVar3 = get_tinfo_property(*param_2,2);
  if (bVar3 != 0) {
    bVar9 = bVar3 & 0xf;
    if ((((bVar9 < 10) || ((bVar3 & 0x3f) == 0x2d)) || (bVar9 == 0xc)) || (bVar9 == 0xe))
    goto code_r0x0001001eea02;
    uVar6 = func_0x0001000e1ea0(0,*param_2,0);
    if ((int)uVar6 != -1) {
      if (bVar9 == 10) {
        iVar5 = (int)*param_1;
        if (iVar5 < 7) {
          if (iVar5 == 6) {
            uStack_68 = uStack_68 & 0xffffffff00000000;
            uStack_60 = 0;
            uVar8 = param_1[1];
            if (param_3 == '\0') {
              auStack_50[0] = 0;
              cVar4 = FUN_1001f2e70(auStack_50,param_1,uVar6,param_2);
              if (cVar4 == '\0') {
                func_0x000100260f00(&uStack_68);
                goto code_r0x0001001eea02;
              }
              uStack_68 = CONCAT44(uStack_68._4_4_,6);
              uStack_60 = auStack_50[0];
              param_1 = &uStack_68;
              uVar8 = auStack_50[0];
            }
            cVar4 = FUN_100070980(uVar1,uVar8);
            if (cVar4 == '\0') {
              func_0x000100260f00(&uStack_68);
            }
            else {
              FUN_10006e3c0(param_2,&uStack_58);
              uStack_70 = 0;
              uStack_78 = 0x100;
              lVar7 = FUN_1001eea40(param_1,param_2,&uStack_58,0xffffffff);
              if (lVar7 == 0) {
                bVar3 = get_tinfo_property(uStack_58,2);
                if ((bVar3 & 0xf) == 10) {
                  clear_tinfo_t(&uStack_58);
                  func_0x000100260f00(&uStack_68);
                }
                else {
                  FUN_1001ee780(uVar1,param_1,&uStack_58,0);
                  clear_tinfo_t(&uStack_58);
                  func_0x000100260f00(&uStack_68);
                }
              }
              else {
                clear_tinfo_t(&uStack_58);
                func_0x000100260f00(&uStack_68);
              }
            }
            goto code_r0x0001001eea02;
          }
        }
        else {
          lVar7 = func_0x0001002606e0(uVar1,iVar5);
          if (lVar7 != 0) {
            (**(code **)(lVar7 + 0x80))(param_1,param_2);
            goto code_r0x0001001eea02;
          }
        }
      }
      else if (bVar9 != 0xb) {
        if (bVar9 != 0xd) {
          if (under_debugger == '\0') {
            interr(0x25d);
            pcVar2 = (code *)swi(3);
            (*pcVar2)();
            return;
          }
          pcVar2 = (code *)swi(3);
          (*pcVar2)();
          return;
        }
        get_tinfo_property(*param_2,0x10);
        goto code_r0x0001001eea02;
      }
      uStack_68 = 0;
      uStack_60 = 0;
      get_tinfo_details(*param_2,0xb,&uStack_68);
      iVar5 = func_0x0001000e1ea0(0,uStack_68,0);
      if (iVar5 == -1) {
        func_0x0001003b4090(0x668);
        clear_tinfo_t(&uStack_68);
      }
      else {
        if (uStack_60._4_4_ == 0) {
          FUN_1001f0520(param_1,param_2,iVar5);
        }
        clear_tinfo_t(&uStack_68);
      }
      goto code_r0x0001001eea02;
    }
  }
  func_0x0001003b4090(0x668);
code_r0x0001001eea02:
  FUN_1015efaf0(uStack_40 ^ (ulonglong)auStack_98);
  return;
}

