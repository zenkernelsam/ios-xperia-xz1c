// _onig_is_in_code_range @ 0x1003d6f28
bool __fastcall onig_is_in_code_range(unsigned int *a1, unsigned int a2)
{
  _DWORD *v2; // x0
  unsigned int v3; // w8
  unsigned int v4; // t1
  unsigned int v5; // w9
  unsigned int v6; // w10

  v4 = *a1;
  v2 = a1 + 1;
  v3 = v4;
  if ( v4 )
  {
    v5 = 0;
    v6 = v3;
    do
    {
      if ( v2[(v6 + v5) | 1] >= a2 )
        v6 = (v6 + v5) >> 1;
      else
        v5 = ((v6 + v5) >> 1) + 1;
    }
    while ( v5 < v6 );
  }
  else
  {
    v5 = 0;
  }
  return v5 < v3 && v2[2 * v5] <= a2;
}
