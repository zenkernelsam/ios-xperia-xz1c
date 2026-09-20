// -[DLWTestTunnel .cxx_destruct] @ 0x1000d80a8 size=0x6c
void __cdecl -[DLWTestTunnel .cxx_destruct](DLWTestTunnel *self, SEL a2)
{
  objc_storeStrong((id *)&self->_channel, 0);
  objc_storeStrong((id *)&self->_pingStreams, 0);
  objc_storeStrong((id *)&self->_pendingServers, 0);
  objc_storeStrong((id *)&self->_URL, 0);
  objc_storeStrong((id *)&self->_server, 0);
  objc_storeStrong((id *)&self->_timer, 0);
  objc_storeStrong((id *)&self->_queue, 0);
}