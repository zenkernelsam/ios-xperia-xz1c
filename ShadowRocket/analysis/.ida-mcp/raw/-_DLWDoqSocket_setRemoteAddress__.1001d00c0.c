// -[DLWDoqSocket setRemoteAddress:] @ 0x1001d00c0 size=0x14
void __cdecl -[DLWDoqSocket setRemoteAddress:](DLWDoqSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_remoteAddress, a3);
}