// _jv_array_concat @ 0x1003c2c48
unsigned __int64 __fastcall jv_array_concat(unsigned __int64 a1, _QWORD *a2, unsigned __int64 a3, _QWORD *a4)
{
  unsigned __int8 v4; // w20
  unsigned __int8 v7; // w22
  unsigned __int64 v8; // x24
  int v9; // w0
  int v10; // w25
  int v11; // w23
  __int64 v12; // x0
  _QWORD *v13; // x1
  unsigned __int64 v14; // x0
  _QWORD *v15; // x1

  if ( (a1 & 0xF) != 6 )
    sub_1005238B8();
  v4 = a3;
  if ( (a3 & 0xF) != 6 )
    sub_1005238E0();
  v7 = a1;
  v8 = a1 >> 8;
  if ( (a3 & 0x80) != 0 )
    ++*(_DWORD *)a4;
  v9 = jv_array_length(a3, a4);
  v10 = v9 - 1;
  if ( v9 >= 1 )
  {
    v11 = 0;
    do
    {
      if ( (v4 & 0x80) != 0 )
        ++*(_DWORD *)a4;
      v12 = jv_array_get(v4, a4);
      v14 = jv_array_append(v7 | (v8 << 8), a2, v12, v13);
      v7 = v14;
      a2 = v15;
      v8 = v14 >> 8;
      if ( (v14 & 0xF) == 0 )
        break;
    }
    while ( v10 != v11++ );
  }
  jv_free(v4, a4);
  return v7 | (v8 << 8);
}
