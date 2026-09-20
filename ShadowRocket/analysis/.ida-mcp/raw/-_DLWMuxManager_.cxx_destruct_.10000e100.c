// -[DLWMuxManager .cxx_destruct] @ 0x10000e100
void __cdecl -[DLWMuxManager .cxx_destruct](DLWMuxManager *self, SEL a2)
{
  objc_storeStrong((id *)&self->_connections, 0);
  objc_storeStrong((id *)&self->_closeWaitSessions, 0);
  objc_storeStrong((id *)&self->_groups, 0);
  objc_storeStrong((id *)&self->_queue, 0);
}
