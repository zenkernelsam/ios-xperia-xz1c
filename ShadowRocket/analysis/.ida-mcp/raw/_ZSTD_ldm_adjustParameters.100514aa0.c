// _ZSTD_ldm_adjustParameters @ 0x100514aa0
_DWORD *__fastcall ZSTD_ldm_adjustParameters(_DWORD *result, unsigned int *a2)
{
  unsigned int v2; // w9
  unsigned int v3; // w10
  unsigned int v4; // w8
  bool v5; // cf
  int v6; // w9
  int v7; // w9
  unsigned int v8; // w9

  v2 = *a2;
  result[5] = *a2;
  v3 = result[4];
  v4 = result[1];
  if ( v3 )
  {
    if ( v4 )
      goto LABEL_14;
    goto LABEL_9;
  }
  if ( !v4 )
  {
    v3 = 7 - a2[6] / 3;
    result[4] = v3;
LABEL_9:
    v4 = v2 - v3;
    if ( v2 - v3 >= 0x1E )
      v4 = 30;
    if ( v4 <= 6 )
      v4 = 6;
    result[1] = v4;
    goto LABEL_14;
  }
  v5 = v2 >= v4;
  v6 = v2 - v4;
  if ( v6 != 0 && v5 )
    result[4] = v6;
LABEL_14:
  if ( !result[3] )
  {
    if ( a2[6] <= 7 )
      v7 = 64;
    else
      v7 = 32;
    result[3] = v7;
  }
  v8 = result[2];
  if ( !v8 )
  {
    v8 = a2[6];
    if ( v8 >= 8 )
      v8 = 8;
    if ( v8 <= 4 )
      v8 = 4;
  }
  if ( v8 < v4 )
    v4 = v8;
  result[2] = v4;
  return result;
}
