// _quic_extract_sni @ 0x1004b5ddc
__int64 __fastcall quic_extract_sni(__int64 result, unsigned __int64 a2, void *__dst, unsigned __int64 a4)
{
  __int64 v7; // x22
  unsigned int v8; // w23
  bool v11; // zf

  if ( a2 < 5 )
    return 0xFFFFFFFFLL;
  v7 = result;
  if ( *(unsigned __int8 *)result < 0xC0u )
    return quic_extract_gquic_sni(v7, a2, __dst, a4);
  v8 = bswap32(*(_DWORD *)(result + 1));
  if ( v8 == -16777187 || v8 == 1798521807 || v8 == 1 )
    result = quic_extract_ietf_quic_sni((char *)result, a2, __dst, a4);
  v11 = v8 == -16777187 || v8 == 1;
  if ( !v11 && v8 != 1798521807 )
    return quic_extract_gquic_sni(v7, a2, __dst, a4);
  return result;
}
