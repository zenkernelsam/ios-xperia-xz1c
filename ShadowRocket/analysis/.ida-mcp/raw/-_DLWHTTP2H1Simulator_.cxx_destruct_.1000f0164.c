// -[DLWHTTP2H1Simulator .cxx_destruct] @ 0x1000f0164
void __cdecl -[DLWHTTP2H1Simulator .cxx_destruct](DLWHTTP2H1Simulator *self, SEL a2)
{
  objc_storeStrong((id *)&self->_idleConnections, 0);
  objc_storeStrong((id *)&self->_pendingRequests, 0);
  objc_storeStrong((id *)&self->_connections, 0);
  objc_storeStrong((id *)&self->_uuid, 0);
  objc_storeStrong(&self->_group, 0);
  objc_storeStrong((id *)&self->_server, 0);
  objc_storeStrong((id *)&self->_queue, 0);
  objc_destroyWeak((id *)&self->_delegate);
}
