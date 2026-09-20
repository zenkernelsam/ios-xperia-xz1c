// _nghttp3_conn_on_data @ 0x100463094
__int64 __fastcall nghttp3_conn_on_data(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  __int64 result; // x0
  unsigned int (__fastcall *v9)(__int64, _QWORD, __int64, __int64, _QWORD, _QWORD); // x8

  result = nghttp3_http_on_data_chunk(a2, a4);
  if ( !(_DWORD)result )
  {
    v9 = *(unsigned int (__fastcall **)(__int64, _QWORD, __int64, __int64, _QWORD, _QWORD))(a1 + 144);
    if ( v9 )
    {
      if ( v9(a1, *(_QWORD *)(a2 + 32), a3, a4, *(_QWORD *)(a1 + 2096), *(_QWORD *)(a2 + 456)) )
        return 4294966394LL;
      else
        return 0;
    }
    else
    {
      return 0;
    }
  }
  return result;
}
