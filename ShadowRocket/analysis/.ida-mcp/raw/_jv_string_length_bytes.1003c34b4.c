// _jv_string_length_bytes @ 0x1003c34b4
__int64 __fastcall jv_string_length_bytes(unsigned __int8 a1, __int64 a2)
{
  __int64 v2; // x19

  if ( (a1 & 0xF) != 5 )
    sub_1005239CC();
  v2 = *(_DWORD *)(a2 + 8) >> 1;
  jv_free(a1, (_QWORD *)a2);
  return v2;
}
