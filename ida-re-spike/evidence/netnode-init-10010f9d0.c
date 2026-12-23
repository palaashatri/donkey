{
  "function": {
    "name": "FUN_10010f9d0",
    "address": "10010f9d0"
  },
  "code": "\r\nundefined8 * FUN_10010f9d0(void)\r\n\r\n{\r\n  undefined8 *puVar1;\r\n  undefined8 *puVar2;\r\n  undefined8 *puVar3;\r\n  undefined8 uVar4;\r\n  undefined8 in_R9;\r\n  undefined4 local_res10 [2];\r\n  undefined8 *local_res18;\r\n  undefined8 *local_res20;\r\n  \r\n  local_res10[0] = 0xd3;\r\n  puVar2 = (undefined8 *)FUN_1015ef998(8);\r\n  if (puVar2 == (undefined8 *)0x0) {\r\n    return (undefined8 *)0x0;\r\n  }\r\n  local_res18 = puVar2;\r\n  puVar3 = (undefined8 *)FUN_1015ef998(0x28);\r\n  local_res20 = puVar3;\r\n  if (puVar3 != (undefined8 *)0x0) {\r\n    *puVar3 = &PTR_FUN_101998008;\r\n    *(undefined4 *)(puVar3 + 1) = 0;\r\n    puVar1 = puVar3 + 2;\r\n    *puVar1 = 0;\r\n    puVar3[3] = 0;\r\n    puVar3[4] = 0;\r\n    FUN_10002b4d0(puVar1,\"$ dirtree/bpts\",0xe,in_R9,puVar1);\r\n    *puVar3 = &PTR_FUN_101998298;\r\n  }\r\n  uVar4 = FUN_100195050(puVar2,puVar3,local_res10);\r\n  *puVar2 = uVar4;\r\n  return puVar2;\r\n}\r\n\r\n",
  "truncated": false
}