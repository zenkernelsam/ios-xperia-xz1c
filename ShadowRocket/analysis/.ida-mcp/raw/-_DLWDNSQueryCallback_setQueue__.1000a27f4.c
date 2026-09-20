// -[DLWDNSQueryCallback setQueue:] @ 0x1000a27f4
void __cdecl -[DLWDNSQueryCallback setQueue:](DLWDNSQueryCallback *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_queue, a3);
}
