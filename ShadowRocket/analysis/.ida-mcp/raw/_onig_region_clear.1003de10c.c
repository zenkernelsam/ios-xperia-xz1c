// _onig_region_clear @ 0x1003de10c
__int64 __fastcall onig_region_clear(__int64 a1)
{
  __int64 v2; // x8
  __int64 v3; // x9
  __int64 v4; // x10
  __int64 result; // x0

  if ( *(int *)(a1 + 4) >= 1 )
  {
    v2 = 0;
    v4 = *(_QWORD *)(a1 + 8);
    v3 = *(_QWORD *)(a1 + 16);
    do
    {
      *(_DWORD *)(v3 + 4 * v2) = -1;
      *(_DWORD *)(v4 + 4 * v2++) = -1;
    }
    while ( v2 < *(int *)(a1 + 4) );
  }
  result = *(_QWORD *)(a1 + 24);
  if ( result )
  {
    result = sub_1003E2C80();
    *(_QWORD *)(a1 + 24) = 0;
  }
  return result;
}
