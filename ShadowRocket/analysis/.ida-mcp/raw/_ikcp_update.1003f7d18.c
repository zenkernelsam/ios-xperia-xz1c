// _ikcp_update @ 0x1003f7d18
_DWORD *__fastcall ikcp_update(_DWORD *result, int a2)
{
  int v2; // w8
  int v3; // w10
  int v4; // w8
  int v5; // w9
  int v6; // w10
  int v7; // w8

  result[19] = a2;
  if ( result[28] )
  {
    v2 = result[21];
  }
  else
  {
    result[28] = 1;
    result[21] = a2;
    v2 = a2;
  }
  v3 = a2;
  if ( (unsigned int)(a2 - v2 - 10000) < 0xFFFFB1E0 || (v3 = v2, ((a2 - v2) & 0x80000000) == 0) )
  {
    v4 = result[20];
    v5 = v3 + v4;
    v6 = a2 - (v3 + v4);
    v7 = v4 + a2;
    if ( v6 < 0 )
      v7 = v5;
    result[21] = v7;
    return ikcp_flush(result);
  }
  return result;
}
