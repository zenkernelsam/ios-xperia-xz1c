// _masque_h2_free @ 0x100448004
double __fastcall masque_h2_free(__int64 a1)
{
  __int64 v2; // x0
  double result; // d0

  if ( a1 )
  {
    v2 = *(_QWORD *)(a1 + 528);
    if ( v2 )
    {
      nghttp2_session_del(v2);
      *(_QWORD *)(a1 + 528) = 0;
    }
    free(*(void **)(a1 + 544));
    *(_QWORD *)(a1 + 576) = 0;
    *(_OWORD *)(a1 + 544) = 0u;
    *(_OWORD *)(a1 + 560) = 0u;
    return 0.0;
  }
  return result;
}
