// -[DLWKcpSession setDscp:] @ 0x100170cdc size=0x10
void __cdecl -[DLWKcpSession setDscp:](DLWKcpSession *self, SEL a2, int a3)
{
  self->_dscp = a3;
}