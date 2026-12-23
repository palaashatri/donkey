// FUN_13000ea90 @ 13000ea90


undefined4
FUN_13000ea90(undefined4 *param_1,undefined8 *param_2,ulonglong param_3,ulonglong param_4)

{
  undefined4 *puVar1;
  char cVar2;
  byte bVar3;
  uint uVar4;
  longlong *plVar5;
  longlong lVar6;
  undefined4 uVar7;
  ulonglong uVar8;
  longlong lVar9;
  longlong local_78;
  longlong local_70;
  undefined8 local_68;
  undefined8 local_60;
  undefined8 local_58;
  undefined8 local_50;
  undefined4 local_48;
  
  if (param_3 <= param_4 * 2) {
    uVar4 = get_tinfo_property(*param_2,2);
    if (((uVar4 & 0x3f) == 0xd) || ((uVar4 & 0x3f) == 0x1d)) {
      uVar7 = 0;
      local_78 = 0;
      local_70 = 0;
      local_68 = 0;
      local_60 = 0;
      local_58 = 0;
      local_50 = 0;
      local_48 = 1;
      cVar2 = get_tinfo_details(*param_2,0xd,&local_78);
      if (cVar2 != '\0') {
        if ((local_70 == 1) &&
           (bVar3 = get_tinfo_property(*(undefined8 *)(local_78 + 0x40),2), (bVar3 & 0xf) == 9)) {
          *param_1 = 3;
          param_1[2] = 0x20;
          uVar7 = 2;
        }
        else if ((local_70 == 2) &&
                ((bVar3 = get_tinfo_property(*(undefined8 *)(local_78 + 0x40),2), (bVar3 & 0xf) == 9
                 && (bVar3 = get_tinfo_property(*(undefined8 *)(local_78 + 0xd0),2),
                    (bVar3 & 0xf) == 9)))) {
          plVar5 = (longlong *)qalloc_or_throw(0x18);
          if (plVar5 == (longlong *)0x0) {
            plVar5 = (longlong *)0x0;
          }
          else {
            *plVar5 = 0;
            plVar5[1] = 0;
            plVar5[2] = 0;
          }
          lVar9 = 0;
          uVar8 = 0;
          do {
            if ((ulonglong)plVar5[2] < plVar5[1] + 1U) {
              lVar6 = qvector_reserve(plVar5,*plVar5,plVar5[1] + 1U,0x18);
              *plVar5 = lVar6;
            }
            puVar1 = (undefined4 *)(*plVar5 + plVar5[1] * 0x18);
            if (puVar1 != (undefined4 *)0x0) {
              *puVar1 = 0;
              *(undefined8 *)(puVar1 + 2) = 0;
              puVar1[4] = 0xffff;
            }
            plVar5[1] = plVar5[1] + 1;
            uVar7 = *(undefined4 *)((longlong)&DAT_130052000 + uVar8);
            *puVar1 = 3;
            puVar1[2] = uVar7;
            *(short *)(puVar1 + 4) = (short)(*(uint *)(lVar9 + local_78) >> 3);
            *(short *)((longlong)puVar1 + 0x12) = (short)(*(uint *)(lVar9 + 8 + local_78) >> 3);
            uVar8 = uVar8 + 4;
            lVar9 = lVar9 + 0x90;
          } while (uVar8 < 8);
          cleanup_argloc(param_1);
          *(longlong **)(param_1 + 2) = plVar5;
          *param_1 = 2;
          uVar7 = 2;
        }
        else if (param_4 < param_3) {
          uVar7 = 3;
        }
        else {
          param_1[2] = 2;
          *param_1 = 3;
          uVar7 = 1;
        }
      }
      FUN_13000d570(&local_78);
      return uVar7;
    }
  }
  return 4;
}

