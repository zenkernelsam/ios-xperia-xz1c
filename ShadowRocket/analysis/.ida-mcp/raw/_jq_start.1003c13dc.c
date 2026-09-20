// _jq_start @ 0x1003c13dc
__int64 __fastcall jq_start(int32x2_t *a1, __int64 a2, __int64 a3, char a4)
{
  __int64 v8; // x0
  __int64 result; // x0

  ((void (__fastcall *)(_QWORD, _QWORD))jv_nomem_handler)(*a1, *(_QWORD *)&a1[1]);
  sub_1003C1474(a1);
  v8 = sub_1003C1048(a1, *(_QWORD *)&a1[2], 0xFFFFFFFFLL, 0, 0);
  *(_DWORD *)(v8 + 12) = 0;
  *(_QWORD *)(v8 + 16) = 0;
  stack_push((__int64)a1, a2, a3);
  result = stack_save(a1, **(_QWORD **)&a1[2], a1[9].u32[1] | ((unsigned __int64)a1[9].u32[0] << 32));
  a1[15].i32[1] = a4 & 3;
  a1[16].i32[0] = 1;
  return result;
}
