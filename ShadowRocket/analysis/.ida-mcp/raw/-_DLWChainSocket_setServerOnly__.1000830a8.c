// -[DLWChainSocket setServerOnly:] @ 0x1000830a8 size=0xc
void __cdecl -[DLWChainSocket setServerOnly:](DLWChainSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_server, a3);
}