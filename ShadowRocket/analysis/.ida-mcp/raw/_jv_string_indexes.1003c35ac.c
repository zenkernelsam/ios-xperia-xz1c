// _jv_string_indexes @ 0x1003c35ac
unsigned __int64 __fastcall jv_string_indexes(unsigned __int8 a1, _DWORD *a2, unsigned __int8 a3, _QWORD *a4)
{
  _QWORD *v6; // x21
  unsigned int v8; // w25
  unsigned int v9; // w26
  __int64 v10; // x23
  char *v11; // x24
  char *v12; // x0
  char *v13; // x27
  int v14; // w28
  char *v15; // x21
  unsigned __int64 v16; // x25
  __int64 v17; // x1
  _QWORD *v19; // [xsp+8h] [xbp-58h]

  if ( (a1 & 0xF) != 5 )
    sub_100523A40();
  if ( (a3 & 0xF) != 5 )
    sub_100523A68();
  v6 = a2;
  if ( (a1 & 0x80) != 0 )
    ++*a2;
  v8 = jv_string_length_bytes(a1, (__int64)a2);
  if ( (a3 & 0x80) != 0 )
    ++*(_DWORD *)a4;
  v9 = jv_string_length_bytes(a3, (__int64)a4);
  v10 = jv_mem_alloc(272);
  *(_QWORD *)v10 = 1;
  *(_DWORD *)(v10 + 8) = 16;
  if ( v9 && (v11 = (char *)(v6 + 2), (v12 = (char *)_jq_memmem(v6 + 2, v8, a4 + 2, v9)) != 0) )
  {
    v13 = v12;
    v19 = v6;
    v14 = 0;
    v15 = &v11[v8];
    v16 = 134;
    do
    {
      while ( v11 < v13 )
      {
        v11 += (int)jvp_utf8_decode_length((unsigned int)*v11);
        ++v14;
      }
      v16 = jv_array_append(v16, (_QWORD *)v10, 4, COERCE__QWORD_((double)v14));
      v10 = v17;
      if ( (v16 & 0xF) == 0 )
        break;
      v13 = (char *)_jq_memmem(v13 + 1, v15 - (v13 + 1), a4 + 2, v9);
    }
    while ( v13 );
    v6 = v19;
  }
  else
  {
    v16 = 134;
  }
  jv_free(a1, v6);
  jv_free(a3, a4);
  return v16;
}
