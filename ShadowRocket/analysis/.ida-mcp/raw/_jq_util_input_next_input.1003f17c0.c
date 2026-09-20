// _jq_util_input_next_input @ 0x1003f17c0
__int64 __fastcall jq_util_input_next_input(__int64 a1)
{
  __int64 v2; // x22
  _DWORD *v3; // x1
  _DWORD *v4; // x23
  __int64 v5; // x20
  __int64 v6; // x0
  int v7; // w24
  unsigned __int8 v8; // w0
  __int64 v9; // x1
  __int64 v10; // x1
  _DWORD *v11; // x1
  int kind; // w25
  int v13; // w0
  __int64 v14; // x1
  _DWORD *v15; // x1
  unsigned __int8 v16; // w0
  _QWORD *v17; // x1
  _DWORD *v18; // x1
  __int64 v19; // x1
  unsigned __int8 v20; // w0
  __int64 v21; // x1
  _DWORD *v22; // x1
  __int64 v23; // x1
  unsigned __int8 v25; // w0
  __int64 v26; // x1

  v2 = jv_invalid();
  v4 = v3;
  v5 = a1 + 72;
  do
  {
    while ( 1 )
    {
      while ( 1 )
      {
        while ( 1 )
        {
          v6 = *(_QWORD *)(a1 + 16);
          if ( !v6 )
            break;
          if ( (unsigned int)jv_parser_remaining(v6) )
          {
            v7 = 0;
          }
          else
          {
            v7 = sub_1003F1A7C(a1);
            jv_parser_set_buf(*(_QWORD *)(a1 + 16), (unsigned __int8 *)(a1 + 72), *(_DWORD *)(a1 + 4168), v7 ^ 1);
          }
          v2 = jv_parser_next(*(__int64 **)(a1 + 16));
          v4 = v11;
          kind = jv_get_kind(*(_QWORD *)(a1 + 56));
          v13 = jv_get_kind(v2);
          if ( !kind )
          {
            if ( v13 )
              return v2;
LABEL_15:
            v16 = jv_copy(v2, v4);
            if ( jv_invalid_has_msg(v16, v17) )
              return v2;
            goto LABEL_16;
          }
          if ( !v13 )
            goto LABEL_15;
          *(_QWORD *)(a1 + 56) = jv_array_append(*(_QWORD *)(a1 + 56), *(_QWORD **)(a1 + 64), v2, v4);
          *(_QWORD *)(a1 + 64) = v14;
          v2 = jv_invalid();
          v4 = v15;
          if ( v7 )
            goto LABEL_22;
        }
        v7 = sub_1003F1A7C(a1);
        if ( *(_QWORD *)(a1 + 4168) )
          break;
LABEL_16:
        if ( v7 )
          goto LABEL_22;
      }
      if ( !(unsigned int)jv_get_kind(*(_QWORD *)(a1 + 56)) )
        break;
      v8 = jv_string_sized((char *)(a1 + 72), *(unsigned int *)(a1 + 4168));
      *(_QWORD *)(a1 + 56) = jv_string_concat(*(_QWORD *)(a1 + 56), *(_QWORD *)(a1 + 64), v8, v9);
      *(_QWORD *)(a1 + 64) = v10;
      if ( v7 )
        goto LABEL_22;
    }
    if ( !(unsigned int)jv_get_kind(v2) )
    {
      v2 = jv_string("");
      v4 = v18;
    }
    v19 = *(_QWORD *)(a1 + 4168);
    if ( *(_BYTE *)(v5 + v19 - 1) == 10 )
    {
      *(_BYTE *)(v5 + v19 - 1) = 0;
      v25 = jv_string_sized((char *)(a1 + 72), (unsigned int)(*(_DWORD *)(a1 + 4168) - 1));
      return jv_string_concat(v2, (__int64)v4, v25, v26);
    }
    v20 = jv_string_sized((char *)(a1 + 72), v19);
    v2 = jv_string_concat(v2, (__int64)v4, v20, v21);
    v4 = v22;
    *(_BYTE *)(a1 + 72) = 0;
    *(_QWORD *)(a1 + 4168) = 0;
  }
  while ( !v7 );
LABEL_22:
  if ( (unsigned int)jv_get_kind(*(_QWORD *)(a1 + 56)) )
  {
    v2 = *(_QWORD *)(a1 + 56);
    *(_QWORD *)(a1 + 56) = jv_invalid();
    *(_QWORD *)(a1 + 64) = v23;
  }
  return v2;
}
