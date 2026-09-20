// _nd6_reachability_hint @ 0x100441548
__int64 __fastcall nd6_reachability_hint(__int64 result)
{
  __int64 v1; // x8
  int v2; // w10
  char *v3; // x9
  char *v4; // x9
  char *v5; // x10
  char *v6; // x8

  v1 = result;
  v2 = *(_DWORD *)result;
  LODWORD(result) = (unsigned __int8)byte_1008045B1;
  v3 = (char *)&destination_cache + 48 * (unsigned __int8)byte_1008045B1;
  if ( v2 == *(_DWORD *)v3
    && *(_DWORD *)(v1 + 4) == *((_DWORD *)v3 + 1)
    && *(_DWORD *)(v1 + 8) == *((_DWORD *)v3 + 2)
    && *(_DWORD *)(v1 + 12) == *((_DWORD *)v3 + 3)
    && *(unsigned __int8 *)(v1 + 16) == (unsigned __int8)v3[16]
    || (result = sub_100440D5C(v1), (result & 0x80000000) == 0) )
  {
    v4 = (char *)&destination_cache + 48 * (int)result;
    result = (unsigned __int8)v4[42];
    v5 = (char *)&neighbor_cache + 56 * result;
    if ( *((_DWORD *)v4 + 5) != *(_DWORD *)v5
      || *((_DWORD *)v4 + 6) != *((_DWORD *)v5 + 1)
      || *((_DWORD *)v4 + 7) != *((_DWORD *)v5 + 2)
      || *((_DWORD *)v4 + 8) != *((_DWORD *)v5 + 3)
      || v4[36] != v5[16] )
    {
      result = sub_1004405DC(v4 + 20);
    }
    if ( (result & 0x80) == 0 )
    {
      v6 = (char *)&neighbor_cache + 56 * (unsigned __int8)result;
      if ( (unsigned __int8)v6[48] >= 2u )
      {
        v6[48] = 2;
        *((_DWORD *)v6 + 13) = reachable_time;
      }
    }
  }
  return result;
}
