// _jv_string_concat @ 0x1003c40b4
__int64 __fastcall jv_string_concat(__int64 a1, __int64 a2, unsigned __int8 a3, __int64 a4)
{
  __int64 v6; // x21

  if ( (a3 & 0xF) != 5 )
    sub_100523A1C(a1, a2);
  v6 = sub_1003C38CC(a1, a2, (void *)(a4 + 16), *(_DWORD *)(a4 + 8) >> 1);
  jv_free(a3, (_QWORD *)a4);
  return v6;
}
