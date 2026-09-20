// _dump_operation @ 0x1003b7cbc
__int64 __fastcall dump_operation(_QWORD *a1, __int64 a2)
{
  _QWORD *v2; // x20
  unsigned __int64 v3; // x19
  __int64 v4; // x8
  const char **v5; // x21
  __int64 result; // x0
  __int64 v7; // x9
  int v8; // w8
  int v9; // w10
  int v10; // w19
  bool v11; // zf
  int v12; // w21
  __int64 v13; // x28
  unsigned __int16 *v14; // x8
  int v15; // w24
  int v16; // w25
  _QWORD *v17; // x8
  unsigned int v18; // w9
  __int64 v19; // x26
  __int64 v20; // x1
  __int64 v21; // x27
  __int64 v22; // x0
  __int64 v23; // x1
  __int64 v24; // x0
  __int64 v25; // x26
  __int64 v26; // x1
  __int64 v27; // x27
  _QWORD *v28; // x8
  unsigned int v29; // w9
  unsigned __int16 v30; // w23
  __int64 v31; // x8
  __int64 v32; // x25
  __int64 v33; // x1
  __int64 v34; // x26
  __int64 v35; // x0
  __int64 v36; // x1
  __int64 v37; // x1
  const char *v38; // x0
  int v39; // w10
  __int64 v40; // x0
  __int64 v41; // x19
  __int64 v42; // x1
  __int64 v43; // x20
  const char *v44; // x0
  __int64 v45; // x0
  __int64 v46; // x0
  int v47; // w21
  unsigned int v48; // w8
  __int64 v49; // x20
  __int64 v50; // x1
  __int64 v51; // x22
  __int64 v52; // x0
  __int64 v53; // x1
  __int64 v54; // x0
  __int64 v55; // x20
  __int64 v56; // x1
  __int64 v57; // x22
  const char *v58; // x0

  v2 = a1;
  v3 = a2 - *a1;
  printf("%04d ", v3 >> 1);
  v4 = *(unsigned __int16 *)(*v2 + 2LL * (int)(v3 >> 1));
  if ( (unsigned int)v4 >= 0x2B )
    v5 = (const char **)&unk_10072F590;
  else
    v5 = (const char **)((char *)&unk_10072F030 + 32 * v4);
  result = printf("%s", v5[1]);
  if ( *((int *)v5 + 5) >= 2 )
  {
    v7 = *v2;
    v8 = (v3 >> 1) + 2;
    v9 = *(_DWORD *)v5;
    if ( *(_DWORD *)v5 == 27 )
    {
      v40 = jv_copy(*(_QWORD *)(v2[5] + 16LL), *(_QWORD *)(v2[5] + 24LL));
      v41 = jv_array_get(v40);
      v43 = v42;
      v44 = (const char *)jv_string_value(v41, v42);
      printf(" %s", v44);
      return jv_free(v41, v43);
    }
    else
    {
      v10 = *(unsigned __int16 *)(v7 + 2 * ((__int64)(&_mh_execute_header + 0x4000000 * v3) >> 32));
      v11 = v9 == 30 || v9 == 28;
      if ( v11 )
      {
        v12 = 0;
        v13 = v8;
        do
        {
          v14 = (unsigned __int16 *)(*v2 + 2 * v13);
          v15 = *v14;
          v16 = v14[1];
          if ( (v16 & 0x1000) != 0 )
          {
            v28 = v2;
            if ( v15 )
            {
              v29 = v15 + 1;
              v28 = v2;
              do
              {
                v28 = (_QWORD *)v28[8];
                --v29;
              }
              while ( v29 > 1 );
            }
            v30 = v16 & 0xEFFF;
            v31 = *(_QWORD *)(v28[6] + 8LL * ((unsigned __int16)v16 & 0xEFFF));
            v32 = jv_copy(*(_QWORD *)(v31 + 72), *(_QWORD *)(v31 + 80));
            v34 = v33;
            v35 = jv_string("name");
            v25 = jv_object_get(v32, v34, v35, v36);
            v27 = v37;
            v16 = v30;
          }
          else
          {
            v17 = v2;
            if ( v15 )
            {
              v18 = v15 + 1;
              v17 = v2;
              do
              {
                v17 = (_QWORD *)v17[8];
                --v18;
              }
              while ( v18 > 1 );
            }
            v19 = jv_copy(v17[9], v17[10]);
            v21 = v20;
            v22 = jv_string("params");
            v24 = jv_object_get(v19, v21, v22, v23);
            v25 = jv_array_get(v24);
            v27 = v26;
          }
          v38 = (const char *)jv_string_value(v25, v27);
          printf(" %s:%d", v38, v16);
          result = jv_free(v25, v27);
          if ( v15 )
            result = printf("^%d", v15);
          v13 += 2;
          v11 = v12++ == v10;
        }
        while ( !v11 );
      }
      else
      {
        v39 = *((_DWORD *)v5 + 4);
        if ( (v39 & 8) != 0 )
        {
          return printf(" %04d");
        }
        else if ( (v39 & 2) != 0 )
        {
          putchar(32);
          v45 = jv_copy(v2[3], v2[4]);
          v46 = jv_array_get(v45);
          return jv_dump(v46);
        }
        else if ( (v39 & 4) != 0 )
        {
          v47 = *(unsigned __int16 *)(v7 + 2LL * v8);
          if ( v10 )
          {
            v48 = v10 + 1;
            do
            {
              v2 = (_QWORD *)v2[8];
              --v48;
            }
            while ( v48 > 1 );
          }
          v49 = jv_copy(v2[9], v2[10]);
          v51 = v50;
          v52 = jv_string("locals");
          v54 = jv_object_get(v49, v51, v52, v53);
          v55 = jv_array_get(v54);
          v57 = v56;
          v58 = (const char *)jv_string_value(v55, v56);
          printf(" $%s:%d", v58, v47);
          result = jv_free(v55, v57);
          if ( v10 )
            return printf("^%d");
        }
        else
        {
          return printf(" %d");
        }
      }
    }
  }
  return result;
}
