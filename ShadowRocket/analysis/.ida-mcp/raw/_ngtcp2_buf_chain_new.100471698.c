// _ngtcp2_buf_chain_new @ 0x100471698
__int64 __fastcall ngtcp2_buf_chain_new(__int64 *a1, __int64 a2, __int64 a3)
{
  __int64 v5; // x0
  _QWORD *v6; // x8
  _QWORD *v8; // x8
  __int64 v9; // x9

  v5 = ngtcp2_mem_malloc(a3, a2 + 40);
  *a1 = v5;
  if ( !v5 )
    return 4294966795LL;
  v6 = (_QWORD *)v5;
  *v6 = 0;
  v8 = (_QWORD *)*a1;
  v9 = *a1 + 40;
  v8[1] = v9;
  v8[2] = v9 + a2;
  v8[3] = v9;
  v8[4] = v9;
  return 0;
}
