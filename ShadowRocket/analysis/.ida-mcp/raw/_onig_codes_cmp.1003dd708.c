// _onig_codes_cmp @ 0x1003dd708
__int64 __fastcall onig_codes_cmp(int *a1, int *a2, int a3)
{
  __int64 v3; // x8
  int v4; // w9
  int v5; // t1
  int v6; // t1

  if ( a3 < 1 )
    return 0;
  v3 = (unsigned int)a3;
  while ( 1 )
  {
    v5 = *a1++;
    v4 = v5;
    v6 = *a2++;
    if ( v4 != v6 )
      break;
    if ( !--v3 )
      return 0;
  }
  return 0xFFFFFFFFLL;
}
