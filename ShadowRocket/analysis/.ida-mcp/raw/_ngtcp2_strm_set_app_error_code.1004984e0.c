// _ngtcp2_strm_set_app_error_code @ 0x1004984e0
__int64 __fastcall ngtcp2_strm_set_app_error_code(__int64 result, __int64 a2)
{
  int v2; // w8

  v2 = *(_DWORD *)(result + 200);
  if ( (v2 & 0x100) == 0 )
  {
    if ( *(_QWORD *)(result + 192) )
      sub_10052C268(result, a2);
    *(_DWORD *)(result + 200) = v2 | 0x100;
    *(_QWORD *)(result + 192) = a2;
  }
  return result;
}
