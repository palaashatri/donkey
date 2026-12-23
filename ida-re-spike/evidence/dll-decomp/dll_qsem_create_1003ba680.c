// requested: qsem_create
// resolved: qsem_create @ 1003ba680


void qsem_create(undefined8 param_1,undefined8 param_2)

{
                    /* 0x3ba680  1418  qsem_create */
                    /* WARNING: Could not recover jumptable at 0x0001003ba68b. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  CreateSemaphoreA(0,param_2,0x7fffffff,param_1);
  return;
}

