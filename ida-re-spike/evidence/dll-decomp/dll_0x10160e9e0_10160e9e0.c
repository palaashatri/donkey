// requested: 0x10160e9e0
// resolved: FUN_10160e9e0 @ 10160e9e0


longlong * FUN_10160e9e0(uint *param_1,int param_2,char param_3)

{
  ushort uVar1;
  uint uVar2;
  code *pcVar3;
  longlong lVar4;
  longlong *plVar5;
  short sVar6;
  byte *pbVar7;
  int iVar8;
  
  if (param_2 != 0) {
    plVar5 = (longlong *)FUN_10160dd00(*(undefined8 *)(param_1 + 4));
    if (plVar5 == (longlong *)0x0) {
      uRam0000000101feed28 = 0x11;
      return (longlong *)0x0;
    }
    lVar4 = FUN_10160e240(*(undefined8 *)(param_1 + 2),param_2,0);
    if (lVar4 != 0) {
      *plVar5 = lVar4;
      sVar6 = *(short *)(lVar4 + 4);
      if ((0 < sVar6) && (uVar2 = *param_1, (ulonglong)(longlong)sVar6 < (ulonglong)uVar2 / 0xb)) {
        uVar1 = *(ushort *)(lVar4 + 10 + (longlong)sVar6 * 6);
        *(uint *)(lVar4 + -8) = uVar2;
        if (*param_1 < (uint)uVar1) {
          sVar6 = -1;
        }
        else {
          if (uVar2 <= uVar1) goto joined_r0x00010160eb90;
          sVar6 = uVar1 + (sVar6 + 5) * -6;
        }
        *(short *)(plVar5 + 1) = sVar6;
        *(undefined4 *)(plVar5 + 4) = 0;
        if (((param_3 == '\0') ||
            (uVar2 = *(uint *)((longlong)plVar5 + 0xc), param_1[0x5ac] <= uVar2)) ||
           ((*(byte *)((ulonglong)(uVar2 >> 3) + *(longlong *)(param_1 + 0x5ae)) &
            (byte)(1 << ((byte)uVar2 & 7))) != 0)) {
          return plVar5;
        }
        if (-1 < sVar6) {
          iVar8 = (int)(short)((int *)*plVar5)[1];
          if ((iVar8 != 0) && (iVar8 <= (int)(*param_1 / 10))) {
            if (*(int *)*plVar5 == 0) {
              iVar8 = FUN_101612ea0();
            }
            else {
              iVar8 = FUN_101613050(param_1,plVar5);
            }
            if (iVar8 == 0) {
              uVar2 = *(uint *)((longlong)plVar5 + 0xc);
              if (param_1[0x5ac] < uVar2 + 1) {
                FUN_10160a440(param_1 + 0x5ac);
              }
              pbVar7 = (byte *)((ulonglong)(uVar2 >> 3) + *(longlong *)(param_1 + 0x5ae));
              *pbVar7 = *pbVar7 | (byte)(1 << (uVar2 & 7));
              return plVar5;
            }
          }
        }
        goto code_r0x00010160eb96;
      }
    }
  }
joined_r0x00010160eb90:
  if (param_3 == '\0') {
    return (longlong *)0x0;
  }
code_r0x00010160eb96:
  FUN_101606630();
  pcVar3 = (code *)swi(3);
  plVar5 = (longlong *)(*pcVar3)();
  return plVar5;
}

