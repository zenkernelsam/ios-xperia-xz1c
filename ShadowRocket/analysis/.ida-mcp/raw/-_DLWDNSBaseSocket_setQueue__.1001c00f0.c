// -[DLWDNSBaseSocket setQueue:] @ 0x1001c00f0 size=0xc
void __cdecl -[DLWDNSBaseSocket setQueue:](DLWDNSBaseSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_queue, a3);
}