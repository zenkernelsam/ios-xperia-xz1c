// _MMDB_vget_value @ 0x100242e54
__int64 __fastcall MMDB_vget_value(__int64 a1, __int64 a2, _QWORD *a3)
{
  size_t v5; // x0
  _QWORD *v6; // x8
  void *v7; // x0
  void *v8; // x21
  __int64 *v9; // x8
  __int64 v10; // x9
  __int64 v11; // x8
  __int64 *v12; // x9
  __int64 v13; // x19
  __int64 *v16; // [xsp+8h] [xbp-38h]
  _QWORD *v17; // [xsp+10h] [xbp-30h]

  v5 = 0;
  v17 = a3;
  do
  {
    v6 = v17++;
    v5 += 8LL;
  }
  while ( *v6 );
  v7 = malloc(v5);
  if ( !v7 )
    return 5;
  v8 = v7;
  v9 = a3;
  v16 = a3 + 1;
  v10 = *v9;
  if ( *v9 )
  {
    v11 = 0;
    do
    {
      *((_QWORD *)v7 + v11++) = v10;
      v12 = v16++;
      v10 = *v12;
    }
    while ( v10 );
    v11 = (unsigned int)v11;
  }
  else
  {
    v11 = 0;
  }
  *((_QWORD *)v7 + v11) = 0;
  v13 = MMDB_aget_value(a1, a2, v7);
  free(v8);
  return v13;
}
