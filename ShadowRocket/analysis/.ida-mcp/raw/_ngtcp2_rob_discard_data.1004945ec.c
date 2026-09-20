// _ngtcp2_rob_discard_data @ 0x1004945ec
_QWORD *__fastcall ngtcp2_rob_discard_data(__int64 a1)
{
  _QWORD *v2; // x20
  __int64 v3; // x1
  __int64 v4; // x21

  *(_DWORD *)(a1 + 272) = 1;
  v2 = ngtcp2_ksl_begin(a1 + 128);
  v4 = v3;
  while ( v4 != *((_DWORD *)v2 + 70) || *v2 )
  {
    ngtcp2_mem_free(*(_QWORD *)(a1 + 256), v2[v4++ + 2]);
    if ( v4 == *((_DWORD *)v2 + 70) )
    {
      if ( *v2 )
      {
        v4 = 0;
        v2 = (_QWORD *)*v2;
      }
    }
  }
  return ngtcp2_ksl_clear((_QWORD *)(a1 + 128));
}
