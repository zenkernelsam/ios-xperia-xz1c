// _ngtcp2_strm_free @ 0x1004976f8
__int64 __fastcall ngtcp2_strm_free(__int64 result)
{
  __int64 *v1; // x19
  __int64 v2; // x0
  _QWORD *v3; // x20
  __int64 v4; // x1
  __int64 v5; // x21
  __int64 v6; // x0

  if ( result )
  {
    v1 = (__int64 *)result;
    v2 = *(_QWORD *)(result + 40);
    if ( v2 )
    {
      v3 = ngtcp2_ksl_begin(v2);
      v5 = v4;
      while ( v5 != *((_DWORD *)v3 + 70) || *v3 )
      {
        ngtcp2_frame_chain_objalloc_del(v3[v5++ + 2], v1[2], v1[21]);
        if ( v5 == *((_DWORD *)v3 + 70) )
        {
          if ( *v3 )
          {
            v5 = 0;
            v3 = (_QWORD *)*v3;
          }
        }
      }
      ngtcp2_ksl_free(v1[5]);
      ngtcp2_mem_free(v1[21], v1[5]);
    }
    v6 = v1[14];
    if ( v6 )
    {
      ngtcp2_rob_free(v6);
      ngtcp2_mem_free(v1[21], v1[14]);
    }
    result = v1[3];
    if ( result )
    {
      ngtcp2_gaptr_free(result);
      return ngtcp2_mem_free(v1[21], v1[3]);
    }
  }
  return result;
}
