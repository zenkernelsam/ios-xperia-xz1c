// _onigenc_is_mbc_word_ascii @ 0x1003dd6c8
__int64 __fastcall onigenc_is_mbc_word_ascii(__int64 a1, __int64 a2, __int64 a3)
{
  unsigned int v3; // w0

  v3 = (*(__int64 (__fastcall **)(__int64, __int64))(a1 + 32))(a2, a3);
  if ( v3 <= 0x7F )
    return (OnigEncAsciiCtypeTable[v3] >> 12) & 1;
  else
    return 0;
}
