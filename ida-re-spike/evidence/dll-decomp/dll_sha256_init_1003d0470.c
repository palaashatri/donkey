// requested: sha256_init
// resolved: sha256_init @ 1003d0470


void sha256_init(undefined8 *param_1)

{
                    /* 0x3d0470  1713  sha256_init */
  *(undefined4 *)(param_1 + 1) = 0x6a09e667;
  *param_1 = 0;
  *(undefined4 *)((longlong)param_1 + 0xc) = 0xbb67ae85;
  *(undefined4 *)(param_1 + 2) = 0x3c6ef372;
  *(undefined4 *)((longlong)param_1 + 0x14) = 0xa54ff53a;
  *(undefined4 *)(param_1 + 3) = 0x510e527f;
  *(undefined4 *)((longlong)param_1 + 0x1c) = 0x9b05688c;
  *(undefined4 *)(param_1 + 4) = 0x1f83d9ab;
  *(undefined4 *)((longlong)param_1 + 0x24) = 0x5be0cd19;
  return;
}

