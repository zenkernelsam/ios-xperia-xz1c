// _locfile_init @ 0x1003d2088
int *__fastcall locfile_init(__int64 a1, const char *a2, unsigned __int8 *a3, int a4)
{
  int *v8; // x20
  __int64 v9; // x1
  void *v10; // x0
  int v11; // w8
  __int64 v12; // x22
  __int64 v13; // x9
  unsigned __int8 *v14; // x10
  int v15; // t1
  _DWORD *v16; // x0
  int v17; // w8
  int v18; // w9
  int v19; // t1

  v8 = (int *)jv_mem_alloc(0x48u);
  *((_QWORD *)v8 + 7) = a1;
  *(_QWORD *)v8 = jv_string(a2);
  *((_QWORD *)v8 + 1) = v9;
  v10 = jv_mem_alloc(a4);
  *((_QWORD *)v8 + 2) = v10;
  memcpy(v10, a3, a4);
  v8[6] = a4;
  v11 = 1;
  v8[10] = 1;
  v8[16] = 1;
  if ( a4 <= 0 )
  {
    v16 = jv_mem_calloc(2u, 4u);
    *((_QWORD *)v8 + 4) = v16;
    *v16 = 0;
  }
  else
  {
    v12 = (unsigned int)a4;
    v13 = (unsigned int)a4;
    v14 = a3;
    do
    {
      v15 = *v14++;
      if ( v15 == 10 )
        v8[10] = ++v11;
      --v13;
    }
    while ( v13 );
    v16 = jv_mem_calloc(v11 + 1, 4u);
    *((_QWORD *)v8 + 4) = v16;
    *v16 = 0;
    v17 = 1;
    v18 = 1;
    do
    {
      v19 = *a3++;
      if ( v19 == 10 )
        v16[v18++] = v17;
      ++v17;
      --v12;
    }
    while ( v12 );
  }
  v16[v8[10]] = a4 + 1;
  return v8;
}
