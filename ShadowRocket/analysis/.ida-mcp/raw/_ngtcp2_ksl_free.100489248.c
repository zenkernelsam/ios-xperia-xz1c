// _ngtcp2_ksl_free @ 0x100489248
__int64 __fastcall ngtcp2_ksl_free(__int64 result)
{
  if ( result )
  {
    if ( *(_QWORD *)(result + 64) )
      return ngtcp2_objalloc_free(result);
  }
  return result;
}
