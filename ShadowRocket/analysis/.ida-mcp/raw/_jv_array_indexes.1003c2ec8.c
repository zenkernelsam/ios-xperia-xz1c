// _jv_array_indexes @ 0x1003c2ec8
unsigned __int64 __fastcall jv_array_indexes(unsigned __int64 a1, _QWORD *a2, unsigned __int64 a3, _QWORD *a4)
{
  __int64 v8; // x0
  unsigned int v9; // w24
  int v10; // w0
  int v11; // w26
  int v12; // w27
  unsigned int v13; // w25
  __int64 v14; // x0
  int v15; // w0
  unsigned int v17; // w8
  _QWORD *v18; // x1
  unsigned __int64 v20; // [xsp+8h] [xbp-68h]
  _QWORD *v21; // [xsp+10h] [xbp-60h]
  int v22; // [xsp+1Ch] [xbp-54h]

  v8 = jv_mem_alloc(272);
  *(_QWORD *)v8 = 1;
  v21 = (_QWORD *)v8;
  *(_DWORD *)(v8 + 8) = 16;
  if ( (a1 & 0x80) != 0 )
    ++*(_DWORD *)a2;
  v22 = jv_array_length(a1, a2);
  if ( v22 < 1 )
  {
    v20 = 134;
  }
  else
  {
    v9 = 0;
    v20 = 134;
    do
    {
      if ( (a3 & 0x80) != 0 )
        ++*(_DWORD *)a4;
      v10 = jv_array_length(a3, a4);
      if ( v10 >= 1 )
      {
        v11 = v10;
        v12 = 0;
        v13 = -1;
        do
        {
          if ( (a3 & 0x80) != 0 )
            ++*(_DWORD *)a4;
          jv_array_get(a3, a4);
          if ( (a1 & 0x80) != 0 )
            ++*(_DWORD *)a2;
          v14 = jv_array_get(a1, a2);
          v15 = jv_equal(v14);
          if ( v13 == -1 && v12 == 0 )
            v17 = v9;
          else
            v17 = v13;
          if ( v15 )
            v13 = v17;
          else
            v13 = -1;
          ++v12;
        }
        while ( v11 != v12 );
        if ( (v13 & 0x80000000) == 0 )
        {
          v20 = jv_array_append(v20, v21, 4, COERCE__QWORD_((double)v13));
          v21 = v18;
        }
      }
      ++v9;
    }
    while ( v9 != v22 );
  }
  jv_free(a1, a2);
  jv_free(a3, a4);
  return v20;
}
