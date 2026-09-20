// _jv_string_explode @ 0x1003c3c90
unsigned __int64 __fastcall jv_string_explode(unsigned __int8 a1, _QWORD *a2)
{
  _QWORD *v4; // x23
  unsigned int v5; // w24
  char *v6; // x22
  __int64 v7; // x21
  __int64 v8; // x0
  __int64 v9; // x24
  unsigned __int64 v10; // x23
  __int64 v11; // x1
  int v13; // [xsp+Ch] [xbp-34h] BYREF

  if ( (a1 & 0xF) != 5 )
    sub_100523B54();
  v4 = a2 + 2;
  if ( (a1 & 0x80) != 0 )
    ++*(_DWORD *)a2;
  v5 = jv_string_length_bytes(a1, (__int64)a2);
  v6 = (char *)v4 + v5;
  v7 = jv_mem_alloc(16LL * v5 + 16);
  *(_QWORD *)v7 = 1;
  *(_DWORD *)(v7 + 8) = v5;
  v8 = jvp_utf8_next(v4, v6, &v13);
  if ( v8 )
  {
    v9 = v8;
    v10 = 134;
    do
    {
      v10 = jv_array_append(v10, (_QWORD *)v7, 4, COERCE__QWORD_((double)v13));
      v7 = v11;
      if ( (v10 & 0xF) == 0 )
        break;
      v9 = jvp_utf8_next(v9, v6, &v13);
    }
    while ( v9 );
  }
  else
  {
    v10 = 134;
  }
  jv_free(a1, a2);
  return v10;
}
