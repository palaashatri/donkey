// requested: append_tinfo_covered
// resolved: append_tinfo_covered @ 1000e15d0


undefined8 append_tinfo_covered(longlong param_1,ulonglong param_2,longlong param_3)

{
  byte bVar1;
  char cVar2;
  longlong *plVar3;
  undefined8 uVar4;
  ulonglong uVar5;
  ulonglong *puVar6;
  longlong lVar7;
  int iVar8;
  longlong lStack_38;
  longlong lStack_30;
  
                    /* 0xe15d0  51  append_tinfo_covered */
  if (param_1 == 0) {
code_r0x0001000c8806:
    uVar4 = 0;
  }
  else {
    plVar3 = (longlong *)
             FUN_1000d3410(*(undefined8 *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x700),
                           param_2);
    if (plVar3 == (longlong *)0x0) {
      plVar3 = *(longlong **)(lRam0000000101fddb40 + 0x668);
      uVar4 = *(undefined8 *)(*plVar3 + 0x700);
      FUN_1000df720(uVar4,param_2);
      if (param_2 < 0x100) {
code_r0x0001000c87b7:
        if ((((byte)param_2 & 0x3f) == 0x29) &&
           (cVar2 = FUN_1001da070(*plVar3,0x42), cVar2 == '\x10')) {
          iVar8 = 0xc;
        }
        else {
          iVar8 = FUN_10018fec0(param_2 & 0xff);
        }
      }
      else {
        puVar6 = (ulonglong *)FUN_1000d2390(uVar4,param_2);
        if ((*(byte *)((longlong)puVar6 + 0x44) & 0x70) == 0x70) {
          if (*puVar6 < 0x100) goto code_r0x0001000c87b7;
          puVar6 = (ulonglong *)FUN_1000d2390(uVar4);
        }
        if (puVar6 == (ulonglong *)0x0) goto code_r0x0001000c87b7;
        iVar8 = FUN_1000d1370(puVar6,*plVar3,0xf,param_2,0,0,0,0);
      }
      if (iVar8 == -1) goto code_r0x0001000c8806;
      lStack_30 = iVar8 + param_3;
      lStack_38 = param_3;
      rangeset_t_add(param_1,&lStack_38);
    }
    else {
      plVar3 = (longlong *)*plVar3;
      iVar8 = 0;
      if (plVar3[1] != 0) {
        lVar7 = 0;
        do {
          puVar6 = (ulonglong *)(*plVar3 + lVar7);
          bVar1 = FUN_1000d3090(*(undefined8 *)(lRam0000000101fddb40 + 0x668),puVar6[8],2,0,0,0,0);
          uVar5 = *puVar6;
          if ((bVar1 & 0xf) == 0xe) {
            if (uVar5 < puVar6[1] + uVar5) {
              do {
                lStack_38 = (uVar5 >> 3) + param_3;
                lStack_30 = lStack_38 + 1;
                rangeset_t_add(param_1,&lStack_38);
                uVar5 = uVar5 + 8;
              } while (uVar5 < puVar6[1] + *puVar6);
            }
          }
          else {
            cVar2 = FUN_1000c8600(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_1,puVar6[8]);
            if (cVar2 == '\0') goto code_r0x0001000c8806;
          }
          iVar8 = iVar8 + 1;
          lVar7 = lVar7 + 0x90;
          if ((ulonglong)plVar3[1] <= (ulonglong)(longlong)iVar8) {
            return 1;
          }
        } while( true );
      }
    }
    uVar4 = 1;
  }
  return uVar4;
}

