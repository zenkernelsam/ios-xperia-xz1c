// -[DLWChainSocket setReleaseQueue:] @ 0x100085d6c size=0xc
void __cdecl -[DLWChainSocket setReleaseQueue:](DLWChainSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_releaseQueue, a3);
}