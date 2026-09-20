// _onig_is_code_in_cc @ 0x1003d6ff0
__int64 __fastcall onig_is_code_in_cc(__int64 a1, __int64 a2, __int64 a3)
{
  unsigned int v4; // w20
  int v5; // w0

  v4 = a2;
  if ( *(int *)(a1 + 20) > 1 )
  {
    v5 = 2;
    return onig_is_code_in_cc_len(v5, v4, a3);
  }
  v5 = (*(__int64 (__fastcall **)(__int64))(a1 + 40))(a2);
  if ( (v5 & 0x80000000) == 0 )
    return onig_is_code_in_cc_len(v5, v4, a3);
  return 0;
}
