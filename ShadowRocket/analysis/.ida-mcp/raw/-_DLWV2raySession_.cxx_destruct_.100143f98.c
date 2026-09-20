// -[DLWV2raySession .cxx_destruct] @ 0x100143f98 size=0xa4
void __cdecl -[DLWV2raySession .cxx_destruct](DLWV2raySession *self, SEL a2)
{
  objc_storeStrong((id *)&self->_quic, 0);
  objc_storeStrong((id *)&self->_kcp, 0);
  objc_storeStrong((id *)&self->_socket, 0);
  objc_storeStrong((id *)&self->_pendingIds, 0);
  objc_storeStrong((id *)&self->_kcpSSLData, 0);
  objc_storeStrong((id *)&self->_fragPacket, 0);
  objc_storeStrong(&self->_backend, 0);
}