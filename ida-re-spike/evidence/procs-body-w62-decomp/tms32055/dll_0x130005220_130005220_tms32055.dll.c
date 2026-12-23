// requested: 0x130005220
// resolved: FUN_130005220 @ 130005220


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

ulonglong FUN_130005220(ulonglong *param_1)

{
  short sVar1;
  int iVar2;
  ulonglong uVar3;
  int iVar4;
  short sVar5;
  undefined1 auStack_1c8 [32];
  undefined8 local_1a8 [3];
  short local_190;
  ushort local_18e;
  char local_17f;
  int local_178;
  byte local_15e;
  char local_157;
  short local_152;
  ulonglong local_38;
  
  local_38 = DAT_13002b0c0 ^ (ulonglong)auStack_1c8;
  if ((param_1 != (ulonglong *)0x0) && (param_1[3] == 0xffffffffffffffff)) {
    FUN_130003520(local_1a8);
    uVar3 = *param_1;
    iVar4 = 0;
    sVar5 = 0;
    if (uVar3 < param_1[1]) {
      do {
        decode_insn(local_1a8,uVar3);
        uVar3 = uVar3 + local_18e;
        if (local_190 == 0xed) {
          sVar1 = 2;
          if ((local_15e & 8) != 0) {
            sVar1 = 4;
          }
        }
        else if (local_190 == 0xee) {
          sVar1 = 4;
        }
        else {
          if (local_190 != 0xd3) break;
          sVar1 = 2;
        }
        sVar5 = sVar5 + sVar1;
      } while (uVar3 < param_1[1]);
      iVar4 = 0;
      if (uVar3 < param_1[1]) {
        do {
          iVar2 = decode_insn(local_1a8,uVar3);
          if (iVar2 < 1) break;
          uVar3 = uVar3 + local_18e;
          if ((((local_190 == 0x59) && (local_157 == '\x01')) && (local_152 == 0x43)) &&
             (local_17f == '\x05')) {
            iVar4 = local_178 * 2;
            break;
          }
        } while (uVar3 < param_1[1]);
      }
    }
    local_38 = add_frame(param_1,(longlong)iVar4,sVar5,0);
  }
  return local_38 & 0xffffffffffffff00;
}

