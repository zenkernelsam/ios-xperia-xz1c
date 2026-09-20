// -[DLWMkcpAckList .cxx_destruct] @ 0x10044b67c
void __cdecl -[DLWMkcpAckList .cxx_destruct](DLWMkcpAckList *self, SEL a2)
{
  objc_storeStrong((id *)&self->_flushCandidates, 0);
  objc_storeStrong((id *)&self->_nextFlush, 0);
  objc_storeStrong((id *)&self->_numbers, 0);
  objc_storeStrong((id *)&self->_timestamps, 0);
  objc_storeStrong((id *)&self->_connection, 0);
}
