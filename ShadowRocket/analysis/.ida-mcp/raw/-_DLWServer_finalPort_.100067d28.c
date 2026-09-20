// -[DLWServer finalPort] @ 0x100067d28
unsigned __int16 __cdecl -[DLWServer finalPort](DLWServer *self, SEL a2)
{
  $8FDA115C7D1F9B719A00C499D3F4E9D5 *port_range_ctx; // x8
  uint32_t var0; // w0
  __int64 v5; // x9
  unsigned int v6; // w8
  $8FDA115C7D1F9B719A00C499D3F4E9D5 *v7; // x19
  $201E9A47BE70A2B12CCA2F48B75AA2F7 *var1; // x19
  unsigned int v9; // t1
  unsigned int v10; // w10
  unsigned int v11; // w9
  uint32_t v12; // w0

  port_range_ctx = self->_port_range_ctx;
  if ( !port_range_ctx )
  {
    -[DLWServer parsePort](self, "parsePort");
    port_range_ctx = self->_port_range_ctx;
  }
  var0 = port_range_ctx->var0;
  if ( port_range_ctx->var0 )
  {
    if ( var0 == 1 )
    {
      v5 = 0;
    }
    else
    {
      v5 = arc4random_uniform(var0);
      port_range_ctx = self->_port_range_ctx;
    }
    v7 = port_range_ctx + v5;
    v9 = v7->var1[0].var0;
    var1 = v7->var1;
    v6 = v9;
    v10 = var1->var1;
    v11 = v9 - v10;
    if ( v9 != v10 )
    {
      if ( v6 <= v10 )
        v12 = v10 - v6 + 1;
      else
        v12 = v11 + 1;
      LOWORD(v6) = *(&var1->var0 + (v6 > v10)) + arc4random_uniform(v12);
    }
  }
  else
  {
    LOWORD(v6) = 0;
  }
  return v6;
}
