// _jv_string_repeat @ 0x1003c3740
__int64 __fastcall jv_string_repeat(unsigned __int8 a1, _QWORD *a2, unsigned int a3)
{
  __int64 v6; // x0
  unsigned __int64 v7; // x24
  __int64 v8; // x19
  __int64 v9; // x1
  __int64 v10; // x20
  __int64 v11; // x21
  __int64 v12; // x22
  size_t v13; // x23
  size_t v14; // x25
  int v15; // w0
  int v16; // w1
  __int64 v17; // x0
  __int64 v18; // x1
  __int64 v19; // x21

  if ( (a1 & 0xF) != 5 )
    sub_100523A90();
  if ( (a3 & 0x80000000) != 0 )
  {
    jv_free(a1, a2);
    return 1;
  }
  else
  {
    if ( (a1 & 0x80) != 0 )
      ++*(_DWORD *)a2;
    v6 = jv_string_length_bytes(a1, (__int64)a2);
    v7 = (unsigned int)v6 * (unsigned __int64)a3;
    if ( v7 < 0x7FFFFFFF )
    {
      if ( v7 )
      {
        v13 = v6;
        v14 = (unsigned int)v6;
        v15 = jv_string_empty((unsigned int)v6 * a3);
        v17 = sub_1003C38CC(v15, v16, a2 + 2, v13);
        v12 = v17;
        v19 = v18;
        if ( v7 > v14 )
        {
          do
          {
            if ( (v12 & 0xF) != 5 )
              sub_100523A1C(v17, v18);
            if ( (__int64)(v7 - v14) < (__int64)v14 )
              v14 = v7 - v14;
            v17 = sub_1003C38CC(v12, v19, (void *)(v19 + 16), v14);
            v12 = v17;
            v19 = v18;
            LODWORD(v13) = v13 + v14;
            v14 = (int)v13;
          }
          while ( (__int64)v7 > (int)v13 );
        }
        jv_free(a1, a2);
      }
      else
      {
        jv_free(a1, a2);
        return jv_string_sized("", 0);
      }
    }
    else
    {
      jv_free(a1, a2);
      v8 = jv_string_sized("Repeat string result too long", 29);
      v10 = v9;
      v11 = jv_mem_alloc(24);
      *(_DWORD *)v11 = 1;
      *(_QWORD *)(v11 + 8) = v8;
      *(_QWORD *)(v11 + 16) = v10;
      return 128;
    }
  }
  return v12;
}
