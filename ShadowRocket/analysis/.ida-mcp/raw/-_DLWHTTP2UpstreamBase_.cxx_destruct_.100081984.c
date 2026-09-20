// -[DLWHTTP2UpstreamBase .cxx_destruct] @ 0x100081984
void __cdecl -[DLWHTTP2UpstreamBase .cxx_destruct](DLWHTTP2UpstreamBase *self, SEL a2)
{
  objc_storeStrong((id *)&self->_pendingProxyData, 0);
  objc_storeStrong((id *)&self->_host, 0);
  objc_storeStrong(&self->_group, 0);
  objc_storeStrong((id *)&self->_server, 0);
  objc_storeStrong((id *)&self->_uuid, 0);
  objc_storeStrong((id *)&self->_queue, 0);
  objc_storeStrong((id *)&self->_backend, 0);
  objc_storeStrong((id *)&self->_socket, 0);
}
