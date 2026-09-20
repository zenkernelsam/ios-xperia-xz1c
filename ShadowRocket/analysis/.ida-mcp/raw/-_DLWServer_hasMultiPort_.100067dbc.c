// -[DLWServer hasMultiPort] @ 0x100067dbc
bool __cdecl -[DLWServer hasMultiPort](DLWServer *self, SEL a2)
{
  $8FDA115C7D1F9B719A00C499D3F4E9D5 *port_range_ctx; // x8

  port_range_ctx = self->_port_range_ctx;
  if ( !port_range_ctx )
    return 0;
  if ( port_range_ctx->var0 > 1 )
    return 1;
  return port_range_ctx->var0 == 1 && port_range_ctx->var1[0].var1 > (unsigned int)port_range_ctx->var1[0].var0;
}
