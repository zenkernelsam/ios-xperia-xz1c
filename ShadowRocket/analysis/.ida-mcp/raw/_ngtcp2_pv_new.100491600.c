// _ngtcp2_pv_new @ 0x100491600
__int64 __fastcall ngtcp2_pv_new(__int64 *a1, __int64 a2, __int64 a3, char a4, __int64 a5, __int64 a6)
{
  __int64 v12; // x0
  __int64 v14; // x8

  v12 = ngtcp2_mem_malloc(a6, 704);
  *a1 = v12;
  if ( !v12 )
    return 4294966795LL;
  ngtcp2_ringbuf_buf_init(v12 + 416, 8, 24, v12 + 464, 0);
  ngtcp2_dcid_copy(*a1 + 16, a2);
  *(_QWORD *)*a1 = a6;
  *(_QWORD *)(*a1 + 8) = a5;
  v14 = *a1;
  *(_QWORD *)(v14 + 656) = a3;
  *(_QWORD *)(v14 + 664) = 0;
  *(_QWORD *)(v14 + 688) = 2;
  *(_OWORD *)(v14 + 672) = xmmword_100612730;
  *(_BYTE *)(v14 + 696) = a4;
  return 0;
}
