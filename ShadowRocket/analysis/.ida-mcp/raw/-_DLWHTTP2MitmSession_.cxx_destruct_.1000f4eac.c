// -[DLWHTTP2MitmSession .cxx_destruct] @ 0x1000f4eac size=0x9c
void __cdecl -[DLWHTTP2MitmSession .cxx_destruct](DLWHTTP2MitmSession *self, SEL a2)
{
  objc_storeStrong((id *)&self->_pendingClientData, 0);
  objc_storeStrong(&self->_proxyGroup, 0);
  objc_storeStrong((id *)&self->_proxyServer, 0);
  objc_storeStrong((id *)&self->_scriptHandler, 0);
  objc_storeStrong((id *)&self->_streamContexts, 0);
  objc_storeStrong((id *)&self->_targetHost, 0);
  objc_storeStrong((id *)&self->_codec, 0);
  objc_storeStrong((id *)&self->_coordinator, 0);
  objc_storeStrong((id *)&self->_uuid, 0);
  objc_storeStrong((id *)&self->_queue, 0);
  objc_storeStrong((id *)&self->_delegate, 0);
}