// _nghttp2_pq_push @ 0x100458940
__int64 __fastcall nghttp2_pq_push(__int64 *a1, unsigned __int64 *a2)
{
  unsigned __int64 v4; // x1
  unsigned __int64 v5; // x9
  __int64 v6; // x8
  unsigned __int64 v7; // x9
  __int64 v8; // x21
  __int64 v9; // x0

  v4 = a1[2];
  v5 = a1[3];
  v6 = *a1;
  if ( v5 > v4 )
    goto LABEL_7;
  v7 = 2 * v5;
  if ( v7 <= 4 )
    v8 = 4;
  else
    v8 = v7;
  v9 = nghttp2_mem_realloc(a1[1], v6, 8 * v8);
  if ( v9 )
  {
    v6 = v9;
    a1[3] = v8;
    *a1 = v9;
    v4 = a1[2];
LABEL_7:
    *(_QWORD *)(v6 + 8 * v4) = a2;
    *a2 = v4;
    a1[2] = v4 + 1;
    sub_1004589D0(a1);
    return 0;
  }
  return 4294966395LL;
}
