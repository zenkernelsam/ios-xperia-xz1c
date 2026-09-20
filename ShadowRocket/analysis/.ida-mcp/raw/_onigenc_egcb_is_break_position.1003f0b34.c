// _onigenc_egcb_is_break_position @ 0x1003f0b34
__int64 __fastcall onigenc_egcb_is_break_position(
        __int64 a1,
        unsigned __int64 a2,
        unsigned __int64 a3,
        unsigned __int64 a4,
        __int64 a5)
{
  __int64 result; // x0
  unsigned __int64 prev_char_head; // x22
  __int64 v11; // x25
  __int64 v12; // x0
  __int64 v13; // x24
  unsigned int v15; // w23
  unsigned int v16; // w0
  __int64 v17; // x0
  __int64 v18; // x24
  unsigned __int64 v19; // x22
  char v20; // w23
  __int64 v21; // x0

  result = 1;
  if ( a2 == a4 || a2 == a5 )
    return result;
  prev_char_head = a3;
  if ( !a3 )
  {
    prev_char_head = onigenc_get_prev_char_head(a1, a4, a2);
    if ( !prev_char_head )
      return 1;
  }
  v11 = (*(__int64 (__fastcall **)(unsigned __int64, __int64))(a1 + 32))(prev_char_head, a5);
  v12 = (*(__int64 (__fastcall **)(unsigned __int64, __int64))(a1 + 32))(a2, a5);
  v13 = v12;
  if ( (*(_BYTE *)(a1 + 144) & 2) != 0 )
  {
    v15 = sub_1003F0D88(v11);
    v16 = sub_1003F0D88(v13);
    if ( !(v15 | v16) )
      return 1;
    if ( v15 == 1 && v16 == 2 )
      return 0;
    if ( v15 - 1 < 3 || v16 - 1 < 3 )
      return 1;
    if ( v15 >= 0xD && v16 >= 0xD )
      return (v15 != 13 || v16 == 16)
          && (v15 != 17 && v15 != 14 || (v16 & 0xFFFFFFFE) != 0x10)
          && (v16 != 16 || v15 - 15 >= 2);
    if ( v16 <= 8 && ((1 << v16) & 0x190) != 0 || v15 == 5 )
      return 0;
    if ( v15 == 8 )
    {
      if ( onig_is_in_code_range(dword_100631794, v13) )
      {
        do
        {
          v17 = onigenc_get_prev_char_head(a1, a4, prev_char_head);
          if ( !v17 )
            break;
          prev_char_head = v17;
          v18 = (*(__int64 (__fastcall **)(__int64, __int64))(a1 + 32))(v17, a5);
          if ( onig_is_in_code_range(dword_100631794, v18) )
            return 0;
        }
        while ( (unsigned int)sub_1003F0D88(v18) == 4 );
      }
      return 1;
    }
    if ( v15 == 6 && v16 == 6 )
    {
      result = onigenc_get_prev_char_head(a1, a4, prev_char_head);
      if ( !result )
        return result;
      v19 = result;
      v20 = 0;
      do
      {
        v21 = (*(__int64 (__fastcall **)(unsigned __int64, __int64))(a1 + 32))(v19, a5);
        if ( (unsigned int)sub_1003F0D88(v21) != 6 )
          break;
        ++v20;
        v19 = onigenc_get_prev_char_head(a1, a4, v19);
      }
      while ( v19 );
      if ( (v20 & 1) == 0 )
        return 0;
    }
    return 1;
  }
  return (_DWORD)v11 != 13 || (_DWORD)v12 != 10;
}
