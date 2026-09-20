// _jv_load_file @ 0x1003cbef8
__int64 __fastcall jv_load_file(const char *a1, int a2)
{
  int v3; // w0
  int v4; // w21
  FILE *v5; // x0
  FILE *v6; // x23
  __int64 appended; // x21
  _QWORD *v8; // x1
  _QWORD *v9; // x22
  __int64 v10; // x24
  int *v11; // x0
  __int64 v12; // x0
  __int64 v13; // x1
  _QWORD *v15; // x1
  size_t v16; // x0
  size_t v17; // x25
  char *v18; // x26
  _QWORD *v19; // x1
  _BOOL8 v20; // x3
  __int64 v21; // x25
  _QWORD *v22; // x1
  _QWORD *v23; // x26
  _QWORD *v24; // x1
  unsigned __int8 v25; // w0
  _QWORD *v26; // x1
  int v27; // w20
  _DWORD __nitems[38]; // [xsp+1Ch] [xbp-10F4h] BYREF
  char __ptr[4100]; // [xsp+B4h] [xbp-105Ch] BYREF

  v3 = open(a1, 0);
  if ( v3 == -1 )
    goto LABEL_9;
  v4 = v3;
  if ( fstat(v3, (stat *)&__nitems[1]) == -1 || (__nitems[2] & 0xF000) == 0x4000 )
  {
    close(v4);
LABEL_10:
    v12 = jv_string_fmt("Could not open %s: %s");
    return jv_invalid_with_msg(v12, v13);
  }
  v5 = fdopen(v4, "r");
  if ( !v5 )
  {
    close(v4);
LABEL_9:
    v11 = __error();
    strerror(*v11);
    goto LABEL_10;
  }
  v6 = v5;
  if ( a2 )
  {
    appended = jv_string("");
    v9 = v8;
    v10 = 0;
  }
  else
  {
    appended = jv_array();
    v9 = v15;
    v10 = jv_parser_new(0);
  }
  if ( !feof(v6) )
  {
    while ( !ferror(v6) )
    {
      v16 = fread(__ptr, 1u, 0x1000u, v6);
      __nitems[0] = 0;
      if ( v16 )
      {
        v17 = v16;
        v18 = &__ptr[v16];
        if ( jvp_utf8_backtrack(&__ptr[v16 - 1], __ptr, __nitems) && __nitems[0] >= 1 && !feof(v6) && !ferror(v6) )
          v17 += fread(v18, 1u, __nitems[0], v6);
        if ( a2 )
        {
          appended = jv_string_append_buf(appended, (__int64)v9, __ptr, v17);
          v9 = v19;
        }
        else
        {
          v20 = feof(v6) == 0;
          jv_parser_set_buf(v10, __ptr, v17, v20);
          while ( 1 )
          {
            v21 = jv_parser_next(v10);
            v23 = v22;
            if ( !(unsigned int)jv_get_kind(v21) )
              break;
            appended = jv_array_append(appended, v9, v21, v23);
            v9 = v24;
          }
          v25 = jv_copy(v21, v23);
          if ( jv_invalid_has_msg(v25, v26) )
          {
            jv_free(appended, v9);
            appended = v21;
            v9 = v23;
            goto LABEL_30;
          }
        }
      }
      if ( feof(v6) )
        break;
    }
  }
  if ( !a2 )
LABEL_30:
    jv_parser_free(v10);
  v27 = ferror(v6);
  if ( fclose(v6) | v27 )
  {
    jv_free(appended, v9);
    v12 = jv_string_fmt("Error reading from %s");
    return jv_invalid_with_msg(v12, v13);
  }
  return appended;
}
