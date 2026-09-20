// _ngtcp2_balloc_get @ 0x10046f6e8
__int64 __fastcall ngtcp2_balloc_get(_QWORD *a1, _QWORD *a2, unsigned __int64 a3)
{
  unsigned __int64 v3; // x9
  _QWORD *v6; // x19
  __int64 v7; // x8
  _QWORD *v8; // x0

  v3 = a1[1];
  if ( v3 < a3 )
    sub_100527948();
  v6 = a1;
  v7 = a1[6];
  if ( a1[4] - v7 < a3 )
  {
    v8 = (_QWORD *)ngtcp2_mem_malloc(*a1, v3 + 16);
    if ( !v8 )
      return 4294966795LL;
    *v8 = v6[2];
    v6[2] = v8;
    a1 = (_QWORD *)ngtcp2_buf_init(v6 + 3, ((unsigned __int64)v8 + 23) & 0xFFFFFFFFFFFFFFF0LL, v6[1]);
    v7 = v6[6];
  }
  if ( (v7 & 0xF) != 0 )
    sub_100527920(a1);
  *a2 = v7;
  v6[6] += (a3 + 15) & 0xFFFFFFFFFFFFFFF0LL;
  return 0;
}
