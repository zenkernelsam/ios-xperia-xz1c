// _jv_invalid_get_msg @ 0x1003c2018
__int64 __fastcall jv_invalid_get_msg(__int64 a1, __int64 a2)
{
  __int64 v2; // x20

  if ( (a1 & 0xF) != 0 )
    sub_1005235A8();
  if ( (a1 & 0xF0) == 0x80 )
  {
    v2 = *(_QWORD *)(a2 + 8);
    if ( (v2 & 0x80) != 0 )
      ++**(_DWORD **)(a2 + 16);
  }
  else
  {
    v2 = 1;
  }
  jv_free(a1, a2);
  return v2;
}
