// requested: sha256_update
// resolved: sha256_update @ 1003d04b0


/* WARNING: Possible PIC construction at 0x0001003d0512: Changing call to branch */
/* WARNING: Removing unreachable block (ram,0x0001003d0517) */
/* WARNING: Removing unreachable block (ram,0x0001003d05b4) */

void sha256_update(uint *param_1,undefined8 param_2,uint param_3)

{
  uint uVar1;
  uint uVar2;
  uint uVar3;
  
                    /* 0x3d04b0  1714  sha256_update */
  uVar3 = *param_1 & 0x3f;
  uVar1 = *param_1 + param_3;
  uVar2 = 0x40 - uVar3;
  *param_1 = uVar1;
  if (uVar1 < param_3) {
    param_1[1] = param_1[1] + 1;
  }
  if (uVar2 <= param_3) {
    param_3 = uVar2;
  }
                    /* WARNING: Could not recover jumptable at 0x0001015f0de4. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  memcpy((ulonglong)uVar3 + 0x28 + (longlong)param_1,param_2,param_3);
  return;
}

