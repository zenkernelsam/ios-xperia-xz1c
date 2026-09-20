// _tcp_enqueue_flags @ 0x100446394
__int64 __fastcall tcp_enqueue_flags(__int64 a1, __int64 a2)
{
  unsigned int v4; // w21
  char *v5; // x0
  __int64 v6; // x0
  __int64 *v7; // x8
  __int64 *i; // x9
  __int16 v9; // w0
  char v10; // w8

  v4 = a2 & 2;
  v5 = pbuf_alloc(0x3Cu, 2 * v4, 640);
  if ( v5 && (v6 = sub_1004460E4(a1, v5, a2, *(unsigned int *)(a1 + 148), v4 >> 1)) != 0 )
  {
    v7 = (__int64 *)(a1 + 168);
    for ( i = *(__int64 **)(a1 + 168); i; i = (__int64 *)*i )
      v7 = i;
    *v7 = v6;
    if ( (a2 & 3) != 0 )
    {
      ++*(_DWORD *)(a1 + 148);
      if ( (a2 & 1) != 0 )
        *(_WORD *)(a1 + 82) |= 0x20u;
    }
    v9 = pbuf_clen(*(_QWORD **)(v6 + 8));
    v10 = 0;
    *(_WORD *)(a1 + 158) += v9;
  }
  else
  {
    *(_WORD *)(a1 + 82) |= 0x80u;
    return (unsigned int)-1;
  }
  return (unsigned int)v10;
}
