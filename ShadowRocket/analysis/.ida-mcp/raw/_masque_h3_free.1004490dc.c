// _masque_h3_free @ 0x1004490dc
__int64 __fastcall masque_h3_free(__int64 result)
{
  __int64 v1; // x19

  if ( result )
  {
    v1 = result;
    result = *(_QWORD *)(result + 656);
    if ( result )
    {
      result = nghttp3_conn_del();
      *(_QWORD *)(v1 + 656) = 0;
    }
  }
  return result;
}
