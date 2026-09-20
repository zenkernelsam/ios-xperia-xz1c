// _ngtcp2_strm_streamfrq_clear @ 0x10049831c
_QWORD *__fastcall ngtcp2_strm_streamfrq_clear(__int64 *a1)
{
  _QWORD *result; // x0
  _QWORD *v3; // x20
  __int64 v4; // x1
  __int64 v5; // x21

  result = (_QWORD *)a1[5];
  if ( result )
  {
    v3 = ngtcp2_ksl_begin((__int64)result);
    v5 = v4;
    while ( v5 != *((_DWORD *)v3 + 70) || *v3 )
    {
      ngtcp2_frame_chain_objalloc_del(v3[v5++ + 2], a1[2], a1[21]);
      if ( v5 == *((_DWORD *)v3 + 70) )
      {
        if ( *v3 )
        {
          v5 = 0;
          v3 = (_QWORD *)*v3;
        }
      }
    }
    return ngtcp2_ksl_clear((_QWORD *)a1[5]);
  }
  return result;
}
