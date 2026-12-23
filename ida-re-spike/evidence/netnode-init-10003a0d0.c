{
  "function": {
    "name": "FUN_10003a0d0",
    "address": "10003a0d0"
  },
  "code": "\r\nundefined8 FUN_10003a0d0(void)\r\n\r\n{\r\n  undefined8 local_res18 [2];\r\n  \r\n  netnode_check(local_res18,\"$ original user\",0,0);\r\n  netnode_rename(local_res18[0],&DAT_10198f3cf,0);\r\n  netnode_kill(local_res18);\r\n  return 0;\r\n}\r\n\r\n",
  "truncated": false
}