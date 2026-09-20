// -[DLWTcpMatchScheduler .cxx_destruct] @ 0x1000b8e48
void __cdecl -[DLWTcpMatchScheduler .cxx_destruct](DLWTcpMatchScheduler *self, SEL a2)
{
  objc_storeStrong((id *)&self->_scheduledUUID, 0);
  objc_storeStrong((id *)&self->_timer, 0);
  objc_storeStrong((id *)&self->_entries, 0);
  objc_storeStrong((id *)&self->_queue, 0);
}
