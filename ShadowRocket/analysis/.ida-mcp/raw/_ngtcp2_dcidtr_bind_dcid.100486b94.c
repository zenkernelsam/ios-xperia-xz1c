// _ngtcp2_dcidtr_bind_dcid @ 0x100486b94
__int64 __fastcall ngtcp2_dcidtr_bind_dcid(__int64 a1, __int64 *a2, __int64 a3, __int64 a4, __int64 a5, __int64 a6)
{
  __int64 v11; // x0
  __int64 result; // x0
  __int64 v13; // x23
  __int64 v14; // x24

  if ( !(unsigned int)ngtcp2_ringbuf_full(a1 + 1648)
    || (v11 = ngtcp2_ringbuf_get(a1 + 1648, 0), result = sub_100486C48(a1, v11, a5, a6), !(_DWORD)result) )
  {
    v13 = ngtcp2_ringbuf_get(a1, 0);
    v14 = ngtcp2_ringbuf_push_back(a1 + 1648);
    ngtcp2_dcid_copy(v14, v13);
    *(_QWORD *)(v14 + 144) = a4;
    ngtcp2_dcid_set_path(v14);
    ngtcp2_ringbuf_pop_front(a1);
    *a2 = v14;
    return 0;
  }
  return result;
}
