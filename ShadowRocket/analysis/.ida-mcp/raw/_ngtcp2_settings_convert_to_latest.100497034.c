// _ngtcp2_settings_convert_to_latest @ 0x100497034
__int64 __fastcall ngtcp2_settings_convert_to_latest(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 v4; // x19

  if ( (_DWORD)a2 == 4 )
    return a3;
  v4 = a1;
  ngtcp2_settings_default_versioned(4, a1);
  sub_100497090(v4, a3, a2);
  return v4;
}
