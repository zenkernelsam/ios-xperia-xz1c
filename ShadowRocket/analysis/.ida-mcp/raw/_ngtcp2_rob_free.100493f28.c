// _ngtcp2_rob_free @ 0x100493f28
__int64 __fastcall ngtcp2_rob_free(__int64 result)
{
  __int64 v1; // x19
  _QWORD *v2; // x20
  __int64 v3; // x1
  __int64 v4; // x21

  if ( result )
  {
    v1 = result;
    v2 = ngtcp2_ksl_begin(result + 128);
    v4 = v3;
    while ( v4 != *((_DWORD *)v2 + 70) || *v2 )
    {
      ngtcp2_mem_free(*(_QWORD *)(v1 + 256), v2[v4++ + 2]);
      if ( v4 == *((_DWORD *)v2 + 70) )
      {
        if ( *v2 )
        {
          v4 = 0;
          v2 = (_QWORD *)*v2;
        }
      }
    }
    ngtcp2_ksl_free(v1 + 128);
    return ngtcp2_ksl_free(v1);
  }
  return result;
}
