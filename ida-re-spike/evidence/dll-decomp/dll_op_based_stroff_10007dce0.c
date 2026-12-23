// requested: op_based_stroff
// resolved: op_based_stroff @ 10007dce0


ulonglong op_based_stroff(undefined8 param_1,undefined4 param_2,longlong param_3,undefined8 param_4)

{
  undefined8 uVar1;
  longlong lVar2;
  byte bVar3;
  char cVar4;
  int iVar5;
  ulonglong in_RAX;
  undefined8 uVar6;
  longlong lVar7;
  ulonglong *puVar8;
  longlong lVar9;
  undefined8 auStackX_18 [2];
  ulonglong uStack_118;
  longlong lStack_110;
  ulonglong uStack_108;
  longlong lStack_100;
  longlong lStack_f8;
  undefined8 uStack_f0;
  undefined8 uStack_e8;
  undefined8 uStack_e0;
  undefined8 uStack_d8;
  undefined4 uStack_d0;
  longlong alStack_c8 [14];
  undefined8 uStack_58;
  undefined4 uStack_50;
  undefined8 uStack_48;
  undefined1 uStack_40;
  
                    /* 0x7dce0  1246  op_based_stroff */
  if (-1 < param_3) {
    uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
    in_RAX = FUN_10006d8f0(uVar1,param_4,4);
    if ((((uint)in_RAX & 0x600) == 0x400) && (in_RAX = in_RAX & 0xf0000000, in_RAX == 0x60000000)) {
      uVar6 = FUN_10006edb0(uVar1,param_4);
      auStackX_18[0] = 0;
      iVar5 = FUN_1001f8a40(uVar1,uVar6,0,auStackX_18);
      if ((iVar5 == 0) || (bVar3 = get_tinfo_property(), (bVar3 & 0x3f) != 0xd)) {
        bVar3 = 0;
      }
      else {
        uStack_118 = 0;
        lStack_110 = 0;
        uStack_108 = 0;
        while( true ) {
          if (uStack_108 < lStack_110 + 1U) {
            uStack_118 = qvector_reserve(&uStack_118,uStack_118,lStack_110 + 1U,8);
          }
          *(undefined8 *)(uStack_118 + lStack_110 * 8) = uVar6;
          lStack_110 = lStack_110 + 1;
          lStack_100 = 0;
          lStack_f8 = 0;
          uStack_f0 = 0;
          uStack_e8 = 0;
          uStack_e0 = 0;
          uStack_d8 = 0;
          uStack_d0 = 1;
          cVar4 = get_tinfo_details(auStackX_18[0],0xd,&lStack_100);
          if (cVar4 == '\0') {
            if (lStack_100 == 0) goto code_r0x00010007e1e9;
            if (lStack_f8 != 0) {
              lVar9 = 0;
              lVar7 = lStack_f8;
              do {
                lVar2 = lStack_100;
                clear_tinfo_t(lStack_100 + 0x40 + lVar9);
                if (*(longlong *)(lVar9 + 0x28 + lVar2) != 0) {
                  *(undefined8 *)(lVar9 + 0x30 + lVar2) = 0;
                  func_0x0001003afc60();
                  *(undefined8 *)(lVar9 + 0x28 + lVar2) = 0;
                  *(undefined8 *)(lVar9 + 0x38 + lVar2) = 0;
                }
                if (*(longlong *)(lVar9 + 0x10 + lVar2) != 0) {
                  *(undefined8 *)(lVar9 + 0x18 + lVar2) = 0;
                  func_0x0001003afc60();
                  *(undefined8 *)(lVar9 + 0x10 + lVar2) = 0;
                  *(undefined8 *)(lVar9 + 0x20 + lVar2) = 0;
                }
                lVar9 = lVar9 + 0x90;
                lVar7 = lVar7 + -1;
              } while (lVar7 != 0);
            }
            goto code_r0x00010007e1db;
          }
          alStack_c8[1] = 0;
          alStack_c8[2] = 0;
          alStack_c8[3] = 0;
          alStack_c8[4] = 0;
          alStack_c8[5] = 0;
          alStack_c8[6] = 0;
          alStack_c8[7] = 0;
          alStack_c8[8] = 0;
          alStack_c8[9] = 0;
          uStack_58 = 1;
          uStack_50 = 0xffffffff;
          uStack_48 = 0;
          uStack_40 = 0;
          alStack_c8[0] = param_3 * 8;
          lVar7 = udt_type_data_t__find_member(&lStack_100,alStack_c8,0x1000000);
          if (lVar7 < 0) {
            clear_tinfo_t(alStack_c8 + 8);
            if (alStack_c8[5] != 0) {
              alStack_c8[6] = 0;
              func_0x0001003afc60();
              alStack_c8[5] = 0;
              alStack_c8[7] = 0;
            }
            if (alStack_c8[2] != 0) {
              alStack_c8[3] = 0;
              func_0x0001003afc60();
              alStack_c8[2] = 0;
              alStack_c8[4] = 0;
            }
            if (lStack_100 != 0) {
              if (lStack_f8 != 0) {
                lVar9 = 0;
                lVar7 = lStack_f8;
                do {
                  lVar2 = lStack_100;
                  clear_tinfo_t(lStack_100 + 0x40 + lVar9);
                  if (*(longlong *)(lVar9 + 0x28 + lVar2) != 0) {
                    *(undefined8 *)(lVar9 + 0x30 + lVar2) = 0;
                    func_0x0001003afc60();
                    *(undefined8 *)(lVar9 + 0x28 + lVar2) = 0;
                    *(undefined8 *)(lVar9 + 0x38 + lVar2) = 0;
                  }
                  if (*(longlong *)(lVar9 + 0x10 + lVar2) != 0) {
                    *(undefined8 *)(lVar9 + 0x18 + lVar2) = 0;
                    func_0x0001003afc60();
                    *(undefined8 *)(lVar9 + 0x10 + lVar2) = 0;
                    *(undefined8 *)(lVar9 + 0x20 + lVar2) = 0;
                  }
                  lVar9 = lVar9 + 0x90;
                  lVar7 = lVar7 + -1;
                } while (lVar7 != 0);
              }
              lStack_f8 = 0;
              func_0x0001003afc60(lStack_100);
            }
            bVar3 = 0;
            goto code_r0x00010007e20d;
          }
          puVar8 = (ulonglong *)(lVar7 * 0x90 + lStack_100);
          param_3 = param_3 - (*puVar8 >> 3);
          puVar8 = puVar8 + 8;
          bVar3 = get_tinfo_property(*puVar8,2);
          if ((bVar3 & 0x3f) != 0xd) break;
          copy_tinfo_t(auStackX_18,puVar8);
          uVar6 = get_tinfo_tid(auStackX_18,0);
          clear_tinfo_t(alStack_c8 + 8);
          if (alStack_c8[5] != 0) {
            alStack_c8[6] = 0;
            func_0x0001003afc60();
            alStack_c8[5] = 0;
            alStack_c8[7] = 0;
          }
          if (alStack_c8[2] != 0) {
            alStack_c8[3] = 0;
            func_0x0001003afc60();
            alStack_c8[2] = 0;
            alStack_c8[4] = 0;
          }
          if (lStack_100 != 0) {
            if (lStack_f8 != 0) {
              lVar9 = 0;
              lVar7 = lStack_f8;
              do {
                lVar2 = lStack_100;
                clear_tinfo_t(lStack_100 + 0x40 + lVar9);
                if (*(longlong *)(lVar9 + 0x28 + lVar2) != 0) {
                  *(undefined8 *)(lVar9 + 0x30 + lVar2) = 0;
                  func_0x0001003afc60();
                  *(undefined8 *)(lVar9 + 0x28 + lVar2) = 0;
                  *(undefined8 *)(lVar9 + 0x38 + lVar2) = 0;
                }
                if (*(longlong *)(lVar9 + 0x10 + lVar2) != 0) {
                  *(undefined8 *)(lVar9 + 0x18 + lVar2) = 0;
                  func_0x0001003afc60();
                  *(undefined8 *)(lVar9 + 0x10 + lVar2) = 0;
                  *(undefined8 *)(lVar9 + 0x20 + lVar2) = 0;
                }
                lVar9 = lVar9 + 0x90;
                lVar7 = lVar7 + -1;
              } while (lVar7 != 0);
            }
            lStack_f8 = 0;
            func_0x0001003afc60(lStack_100);
          }
        }
        clear_tinfo_t(alStack_c8 + 8);
        if (alStack_c8[5] != 0) {
          alStack_c8[6] = 0;
          func_0x0001003afc60();
          alStack_c8[5] = 0;
          alStack_c8[7] = 0;
        }
        if (alStack_c8[2] != 0) {
          alStack_c8[3] = 0;
          func_0x0001003afc60();
          alStack_c8[2] = 0;
          alStack_c8[4] = 0;
        }
        if (lStack_100 != 0) {
          if (lStack_f8 != 0) {
            lVar9 = 0;
            lVar7 = lStack_f8;
            do {
              lVar2 = lStack_100;
              clear_tinfo_t(lStack_100 + 0x40 + lVar9);
              if (*(longlong *)(lVar9 + 0x28 + lVar2) != 0) {
                *(undefined8 *)(lVar9 + 0x30 + lVar2) = 0;
                func_0x0001003afc60();
                *(undefined8 *)(lVar9 + 0x28 + lVar2) = 0;
                *(undefined8 *)(lVar9 + 0x38 + lVar2) = 0;
              }
              if (*(longlong *)(lVar9 + 0x10 + lVar2) != 0) {
                *(undefined8 *)(lVar9 + 0x18 + lVar2) = 0;
                func_0x0001003afc60();
                *(undefined8 *)(lVar9 + 0x10 + lVar2) = 0;
                *(undefined8 *)(lVar9 + 0x20 + lVar2) = 0;
              }
              lVar9 = lVar9 + 0x90;
              lVar7 = lVar7 + -1;
            } while (lVar7 != 0);
          }
code_r0x00010007e1db:
          lStack_f8 = 0;
          func_0x0001003afc60(lStack_100);
        }
code_r0x00010007e1e9:
        bVar3 = FUN_1000746c0(uVar1,param_1,param_2,uStack_118,(undefined4)lStack_110,0);
code_r0x00010007e20d:
        if (uStack_118 != 0) {
          lStack_110 = 0;
          func_0x0001003afc60();
          uStack_118 = 0;
          uStack_108 = 0;
        }
      }
      clear_tinfo_t(auStackX_18);
      return (ulonglong)bVar3;
    }
  }
  return in_RAX & 0xffffffffffffff00;
}

