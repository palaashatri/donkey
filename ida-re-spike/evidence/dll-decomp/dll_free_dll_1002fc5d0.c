// requested: free_dll
// resolved: free_dll @ 1002fc5d0


void free_dll(longlong *param_1)

{
                    /* 0x2fc5d0  492  free_dll */
  if (*param_1 != 0) {
    FreeLibrary();
    *param_1 = 0;
    param_1[1] = 0;
    param_1[2] = 0;
    param_1[3] = 0;
    param_1[4] = 0;
    param_1[5] = 0;
    param_1[6] = 0;
    param_1[7] = 0;
    param_1[8] = 0;
    param_1[9] = 0;
    param_1[10] = 0;
  }
  return;
}

