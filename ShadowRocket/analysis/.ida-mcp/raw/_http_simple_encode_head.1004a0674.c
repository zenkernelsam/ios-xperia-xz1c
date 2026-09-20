// _http_simple_encode_head @ 0x1004a0674
_BYTE *__fastcall http_simple_encode_head(__int64 a1, char *a2, int a3)
{
  _BYTE *result; // x0
  __int64 v7; // x22
  __int64 v8; // x8
  char v9; // w14
  char v10; // t1
  unsigned int v11; // w13
  char v12; // w14

  result = *(_BYTE **)(a1 + 8);
  v7 = (unsigned int)(3 * a3);
  if ( !result )
  {
    result = malloc((int)v7 + 1);
    *(_QWORD *)(a1 + 8) = result;
  }
  if ( a3 < 1 )
  {
    v7 = 0;
  }
  else
  {
    v8 = 0;
    do
    {
      *(_BYTE *)(*(_QWORD *)(a1 + 8) + v8) = 37;
      if ( (unsigned __int8)*a2 >= 0xA0u )
        v9 = 87;
      else
        v9 = 48;
      *(_BYTE *)(*(_QWORD *)(a1 + 8) + v8 + 1) = v9 + ((unsigned __int8)*a2 >> 4);
      v10 = *a2++;
      v11 = v10 & 0xF;
      if ( v11 >= 0xA )
        v12 = 87;
      else
        v12 = 48;
      *(_BYTE *)(*(_QWORD *)(a1 + 8) + v8 + 2) = v12 + v11;
      v8 += 3;
    }
    while ( 3LL * (unsigned int)a3 != v8 );
    result = *(_BYTE **)(a1 + 8);
  }
  result[v7] = 0;
  return result;
}
