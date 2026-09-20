// _ngtcp2_rtb_free @ 0x1004949e4
__int64 __fastcall ngtcp2_rtb_free(__int64 result)
{
  __int64 *v1; // x19
  _QWORD *v2; // x20
  __int64 v3; // x1
  __int64 v4; // x21
  __int64 v5; // x22
  __int64 v6; // x23

  if ( result )
  {
    v1 = (__int64 *)result;
    v2 = ngtcp2_ksl_begin(result + 16);
    v4 = v3;
    while ( v4 != *((_DWORD *)v2 + 70) || *v2 )
    {
      v5 = v2[v4 + 2];
      v6 = v1[1];
      ngtcp2_frame_chain_list_objalloc_del(*(_QWORD **)(v5 + 24), *v1, v1[22]);
      *(_QWORD *)(v5 + 24) = 0;
      ngtcp2_opl_push((_QWORD *)(v6 + 56), (_QWORD *)v5);
      if ( ++v4 == *((_DWORD *)v2 + 70) )
      {
        if ( *v2 )
        {
          v4 = 0;
          v2 = (_QWORD *)*v2;
        }
      }
    }
    return ngtcp2_ksl_free((__int64)(v1 + 2));
  }
  return result;
}
