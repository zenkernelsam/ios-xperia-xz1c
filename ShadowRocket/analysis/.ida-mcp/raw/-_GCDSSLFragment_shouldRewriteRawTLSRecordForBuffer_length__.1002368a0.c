// -[GCDSSLFragment shouldRewriteRawTLSRecordForBuffer:length:] @ 0x1002368a0
bool __cdecl -[GCDSSLFragment shouldRewriteRawTLSRecordForBuffer:length:](
        GCDSSLFragment *self,
        SEL a2,
        const char *a3,
        unsigned __int64 a4)
{
  bool result; // w0
  __int64 v6; // x8

  if ( !self->_config.packets.start )
    return 1;
  if ( self->_type )
    return 0;
  result = 0;
  if ( a4 >= 9 && self->_index == 1 )
  {
    if ( *a3 != 22 )
      return 0;
    if ( a3[1] != 3 )
      return 0;
    if ( *((unsigned __int8 *)a3 + 2) > 4u )
      return 0;
    v6 = __rev16(*(unsigned __int16 *)(a3 + 3));
    if ( v6 + 5 != a4 || a3[5] != 1 )
      return 0;
    return ((*((unsigned __int8 *)a3 + 6) << 16)
          | (*((unsigned __int8 *)a3 + 7) << 8)
          | (unsigned int)*((unsigned __int8 *)a3 + 8))
         + 4 <= (unsigned int)v6;
  }
  return result;
}
