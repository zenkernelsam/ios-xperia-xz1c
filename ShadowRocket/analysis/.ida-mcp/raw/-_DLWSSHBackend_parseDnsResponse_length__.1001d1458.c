// -[DLWSSHBackend parseDnsResponse:length:] @ 0x1001d1458 size=0x10c
bool __cdecl -[DLWSSHBackend parseDnsResponse:length:](
        DLWSSHBackend *self,
        SEL a2,
        const void *a3,
        unsigned __int64 a4)
{
  int v5; // w21
  int v6; // w20
  int type; // w25
  bool result; // w0
  char v10; // w8
  res_9_ns_msg v11; // [xsp+0h] [xbp-4B0h] BYREF
  res_9_ns_rr v12; // [xsp+50h] [xbp-460h] BYREF

  if ( res_9_ns_initparse((const u_char *)a3, a4, &v11) < 0 )
    return 0;
  v5 = v11._counts[1];
  if ( !v11._counts[1] )
    return 0;
  v6 = 0;
  while ( 1 )
  {
    if ( !res_9_ns_parserr(&v11, ns_s_an, v6, &v12) )
    {
      type = v12.type;
      if ( v12.type == 28 || v12.type == 1 )
      {
        memcpy(&self->connId + 1, v12.rdata, v12.rdlength);
        result = 1;
        v10 = type == 1 ? 1 : 4;
        self->addr.var0.dst6.__u6_addr8[14] = v10;
        if ( type == 1 || type == 28 )
          break;
      }
    }
    if ( v5 == ++v6 )
      return 1;
  }
  return result;
}