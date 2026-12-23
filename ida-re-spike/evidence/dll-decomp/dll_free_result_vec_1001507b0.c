// requested: free_result_vec
// resolved: free_result_vec @ 1001507b0


void free_result_vec(longlong *param_1)

{
  longlong *plVar1;
  undefined8 *puVar2;
  longlong *plVar3;
  
                    /* 0x1507b0  498  free_result_vec */
  plVar3 = (longlong *)*param_1;
  plVar1 = plVar3 + param_1[1];
  for (; plVar3 != plVar1; plVar3 = plVar3 + 1) {
    puVar2 = (undefined8 *)*plVar3;
    if (puVar2 != (undefined8 *)0x0) {
      (**(code **)*puVar2)(puVar2,1);
    }
  }
  if (*param_1 != 0) {
    param_1[1] = 0;
    func_0x0001003afc60();
    *param_1 = 0;
    param_1[2] = 0;
  }
  return;
}

