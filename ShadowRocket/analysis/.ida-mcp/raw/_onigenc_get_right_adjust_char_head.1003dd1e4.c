// _onigenc_get_right_adjust_char_head @ 0x1003dd1e4
unsigned __int64 __fastcall onigenc_get_right_adjust_char_head(__int64 a1, __int64 a2, unsigned __int64 a3)
{
  unsigned __int64 v5; // x0
  unsigned __int64 v6; // x19

  v5 = (*(__int64 (__fastcall **)(__int64, unsigned __int64))(a1 + 104))(a2, a3);
  v6 = v5;
  if ( v5 < a3 )
    return v5 + (*(int (__fastcall **)(unsigned __int64))a1)(v5);
  return v6;
}
