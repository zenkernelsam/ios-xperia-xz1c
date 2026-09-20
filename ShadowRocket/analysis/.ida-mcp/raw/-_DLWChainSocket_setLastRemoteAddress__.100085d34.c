// -[DLWChainSocket setLastRemoteAddress:] @ 0x100085d34 size=0xc
void __cdecl -[DLWChainSocket setLastRemoteAddress:](DLWChainSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_lastRemoteAddress, a3);
}