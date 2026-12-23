{
  "function": {
    "name": "FUN_1002aa4b0",
    "address": "1002aa4b0"
  },
  "code": "\r\nvoid FUN_1002aa4b0(longlong param_1)\r\n\r\n{\r\n  longlong lVar1;\r\n  undefined8 local_res8;\r\n  \r\n  lVar1 = *(longlong *)(param_1 + 0x710);\r\n  *(undefined8 *)(lVar1 + 0x40) = 0xffffffffffffffff;\r\n  *(undefined8 *)(lVar1 + 0x48) = 0xffffffffffffffff;\r\n  if (*(longlong *)(lVar1 + 8) == -1) {\r\n    if (*(void **)(lVar1 + 0x10) != (void *)0x0) {\r\n      *(undefined8 *)(lVar1 + 0x18) = 0;\r\n      qfree(*(void **)(lVar1 + 0x10));\r\n      *(undefined8 *)(lVar1 + 0x10) = 0;\r\n      *(undefined8 *)(lVar1 + 0x20) = 0;\r\n    }\r\n    if (*(void **)(lVar1 + 0x28) != (void *)0x0) {\r\n      *(undefined8 *)(lVar1 + 0x30) = 0;\r\n      qfree(*(void **)(lVar1 + 0x28));\r\n      *(undefined8 *)(lVar1 + 0x28) = 0;\r\n      *(undefined8 *)(lVar1 + 0x38) = 0;\r\n    }\r\n    netnode_check(&local_res8,\"$ tryblks\",0,1);\r\n    *(undefined8 *)(lVar1 + 8) = local_res8;\r\n    register_undo_handlers(&DAT_1019b7560,5,1,0);\r\n  }\r\n  return;\r\n}\r\n\r\n",
  "truncated": false
}