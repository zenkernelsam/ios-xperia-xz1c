// -[DLWSSHSession .cxx_destruct] @ 0x1000e9214 size=0xcc
void __cdecl -[DLWSSHSession .cxx_destruct](DLWSSHSession *self, SEL a2)
{
  objc_storeStrong((id *)&self->_map, 0);
  objc_storeStrong((id *)&self->_writeSource, 0);
  objc_storeStrong((id *)&self->_readSource, 0);
  objc_storeStrong((id *)&self->_connectTimer, 0);
  objc_storeStrong((id *)&self->_heartbeatTimer, 0);
  objc_storeStrong((id *)&self->_identityFile, 0);
  objc_storeStrong((id *)&self->udpgw, 0);
  objc_storeStrong((id *)&self->currentWrite, 0);
  objc_storeStrong((id *)&self->writeQueue, 0);
}