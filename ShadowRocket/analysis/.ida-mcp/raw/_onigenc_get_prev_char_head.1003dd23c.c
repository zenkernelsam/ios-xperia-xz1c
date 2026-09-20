// _onigenc_get_prev_char_head @ 0x1003dd23c
__int64 __fastcall onigenc_get_prev_char_head(__int64 a1, unsigned __int64 a2, unsigned __int64 a3)
{
  if ( a3 <= a2 )
    return 0;
  else
    return (*(__int64 (__fastcall **)(unsigned __int64, unsigned __int64))(a1 + 104))(a2, a3 - 1);
}
