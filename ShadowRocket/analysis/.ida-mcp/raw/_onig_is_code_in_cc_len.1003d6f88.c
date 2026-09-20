// _onig_is_code_in_cc_len @ 0x1003d6f88
__int64 __fastcall onig_is_code_in_cc_len(int a1, unsigned int a2, __int64 a3)
{
  int v4; // w0
  unsigned int **v5; // x8

  if ( a1 > 1 || a2 >= 0x100 )
  {
    v5 = *(unsigned int ***)(a3 + 56);
    if ( v5 )
      v4 = onig_is_in_code_range(*v5, a2);
    else
      v4 = 0;
  }
  else
  {
    v4 = (*(_DWORD *)(a3 + 4LL * (a2 >> 5) + 20) >> a2) & 1;
  }
  return *(_DWORD *)(a3 + 16) & 1 ^ (unsigned int)v4;
}
