// requested: 0x13001d960
// resolved: FUN_13001d960 @ 13001d960


ulonglong FUN_13001d960(longlong param_1,longlong *param_2,undefined1 *param_3,undefined8 *param_4,
                       undefined8 param_5,longlong param_6)

{
  undefined1 uVar1;
  byte bVar2;
  char cVar3;
  ulonglong in_RAX;
  undefined8 uVar4;
  ulonglong uVar5;
  ulonglong uVar6;
  ulonglong *puVar7;
  ulonglong uVar8;
  char acStackX_18 [16];
  uint auStack_48 [2];
  longlong lStack_40;
  undefined4 uStack_38;
  undefined8 uStack_30;
  undefined8 uStack_28;
  ulonglong uStack_20;
  
  cVar3 = param_3[1];
  if (cVar3 == '\x01') {
    auStack_48[0] = (uint)*(ushort *)(param_3 + 6);
    puVar7 = (ulonglong *)func_0x000130031671(param_2[2]);
    in_RAX = 0;
    if (puVar7 != (ulonglong *)0x0) {
      lStack_40 = 0;
      uStack_38 = 0xffffffff;
      uStack_30 = 0;
      uStack_28 = 0;
      uStack_20 = param_2[2];
      if (uStack_20 == 0xffffffffffffffff) {
        uStack_20 = *puVar7;
      }
      cVar3 = func_0x0001300316a1(&lStack_40,puVar7);
      if (cVar3 != '\0') {
        while (in_RAX = func_0x0001300316a7(&lStack_40,param_6,acStackX_18,param_2),
              (char)in_RAX != '\0') {
          if (0x1000 < *(ulonglong *)(param_6 + 8)) goto code_r0x00013001db8c;
          if (acStackX_18[0] == '\0') {
            in_RAX = FUN_13001f3a0(param_1,param_2,auStack_48,1);
            if ((int)in_RAX == -2) goto code_r0x00013001db8c;
            if (-1 < (int)in_RAX) {
              bVar2 = FUN_1300108d0(param_1,param_2,param_4,param_5,param_6);
              if (lStack_40 != 0) {
                func_0x00013003166b(lStack_40,0);
              }
              return (ulonglong)bVar2;
            }
          }
        }
      }
      in_RAX = *puVar7;
      if (uStack_20 == in_RAX) {
        in_RAX = func_0x0001300316ad(puVar7,auStack_48[0],param_4,param_5);
      }
code_r0x00013001db8c:
      if (lStack_40 != 0) {
        in_RAX = func_0x00013003166b(lStack_40,0);
      }
    }
  }
  else {
    if (cVar3 == '\x02') {
      uVar8 = *param_2 * 0x10 + *(longlong *)(param_3 + 0x10);
      uVar5 = *(ulonglong *)(*(longlong *)(param_1 + 0x20) + 0x10);
      uVar6 = uVar8;
      if (uVar8 == uVar5) {
        uVar6 = 0xffffffffffffffff;
      }
      uVar5 = uVar5 & uVar8;
      if (uVar6 == 0xffffffffffffffff) {
        uVar5 = uVar8;
      }
      uVar5 = func_0x000130031797(uVar5,param_4,param_5);
      return uVar5;
    }
    if (cVar3 == '\x04') {
      uVar5 = func_0x0001300317d9(param_2,param_3,*(undefined8 *)(param_3 + 0x10),param_4,param_5);
      return uVar5;
    }
    if (cVar3 == '\x05') {
      bVar2 = func_0x0001300317bb(*param_4,2);
      in_RAX = 0;
      if (((bVar2 & 0xf) == 10) && (*(longlong *)(param_3 + 8) != 0)) {
        uVar1 = *param_3;
        uVar4 = func_0x000130031527(param_2[2],0);
        in_RAX = func_0x000130031635(uVar4,uVar1);
        if ((char)in_RAX == '\0') {
          uVar5 = FUN_13001bcd0(param_2[2],*param_3,0);
          return uVar5;
        }
      }
    }
  }
  return in_RAX & 0xffffffffffffff00;
}

