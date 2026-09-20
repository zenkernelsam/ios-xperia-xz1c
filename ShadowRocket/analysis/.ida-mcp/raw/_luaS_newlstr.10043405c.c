// _luaS_newlstr @ 0x10043405c
__int64 __fastcall luaS_newlstr(__int64 a1, char *__s1, size_t __n)
{
  __int64 v6; // x23
  unsigned int v7; // w24
  size_t v8; // x11
  int v9; // w26
  __int64 *v10; // x25
  __int64 v11; // x22
  int v12; // w23
  int v14; // w8
  __int64 v15; // x0

  if ( __n <= 0x28 )
  {
    v6 = *(_QWORD *)(a1 + 24);
    v7 = *(_DWORD *)(v6 + 80) ^ __n;
    if ( __n )
    {
      v8 = __n;
      do
      {
        v7 ^= 32 * v7 + (v7 >> 2) + (unsigned __int8)__s1[v8 - 1];
        v8 += ~(__n >> 5);
      }
      while ( v8 > __n >> 5 );
    }
    v9 = *(_DWORD *)(v6 + 60);
    v10 = (__int64 *)(*(_QWORD *)(v6 + 48) + 8LL * (int)((v9 - 1) & v7));
    v11 = *v10;
    if ( *v10 )
    {
      while ( *(unsigned __int8 *)(v11 + 11) != __n || memcmp(__s1, (const void *)(v11 + 24), __n) )
      {
        v11 = *(_QWORD *)(v11 + 16);
        if ( !v11 )
          goto LABEL_9;
      }
      v14 = *(unsigned __int8 *)(v11 + 9) ^ 3;
      if ( ((*(unsigned __int8 *)(v6 + 84) ^ 3) & v14) == 0 )
        *(_BYTE *)(v11 + 9) = v14;
    }
    else
    {
LABEL_9:
      if ( v9 <= 0x3FFFFFFF && *(_DWORD *)(v6 + 56) >= v9 )
      {
        luaS_resize(a1, 2 * v9);
        v10 = (__int64 *)(*(_QWORD *)(v6 + 48) + 8LL * (int)((*(_DWORD *)(v6 + 60) - 1) & v7));
      }
      v11 = luaC_newobj(a1, 4, __n + 25);
      *(_DWORD *)(v11 + 12) = v7;
      *(_BYTE *)(v11 + 10) = 0;
      memcpy((void *)(v11 + 24), __s1, __n);
      *(_BYTE *)(v11 + 24 + __n) = 0;
      *(_BYTE *)(v11 + 11) = __n;
      *(_QWORD *)(v11 + 16) = *v10;
      *v10 = v11;
      ++*(_DWORD *)(v6 + 56);
    }
    return v11;
  }
  if ( __n - 0x7FFFFFFFFFFFFFE7LL >= 0x8000000000000018LL )
  {
    v12 = *(_DWORD *)(*(_QWORD *)(a1 + 24) + 80LL);
    v11 = luaC_newobj(a1, 20, __n + 25);
    *(_DWORD *)(v11 + 12) = v12;
    *(_BYTE *)(v11 + 10) = 0;
    memcpy((void *)(v11 + 24), __s1, __n);
    *(_BYTE *)(v11 + 24 + __n) = 0;
    *(_QWORD *)(v11 + 16) = __n;
    return v11;
  }
  v15 = luaM_toobig(a1);
  return luaS_remove(v15);
}
