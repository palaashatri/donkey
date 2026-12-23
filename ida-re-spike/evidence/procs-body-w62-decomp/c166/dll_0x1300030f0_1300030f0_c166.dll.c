// requested: 0x1300030f0
// resolved: FUN_1300030f0 @ 1300030f0


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

undefined2 FUN_1300030f0(undefined8 param_1)

{
  int iVar1;
  undefined1 auStack_1a8 [32];
  undefined8 local_188 [3];
  short local_170;
  undefined2 local_16e;
  char local_15f;
  short local_15a;
  char local_137;
  short local_132;
  ulonglong local_18;
  
  local_18 = DAT_13000e0c0 ^ (ulonglong)auStack_1a8;
  FUN_1300023b0(local_188);
  iVar1 = decode_insn(local_188,param_1);
  if (0 < iVar1) {
    if (((local_170 != 5) && (local_170 != 0x33)) && (local_170 != 0x34)) {
      if (local_170 == 0x3b) goto LAB_130003168;
      if (local_170 != 0x3c) goto LAB_130003166;
    }
    if ((local_15f == local_137) && (local_15a == local_132)) goto LAB_130003168;
  }
LAB_130003166:
  local_16e = 0;
LAB_130003168:
  return local_16e;
}

