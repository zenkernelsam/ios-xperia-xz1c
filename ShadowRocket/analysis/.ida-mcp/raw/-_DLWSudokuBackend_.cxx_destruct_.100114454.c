// -[DLWSudokuBackend .cxx_destruct] @ 0x100114454 size=0xa4
void __cdecl -[DLWSudokuBackend .cxx_destruct](DLWSudokuBackend *self, SEL a2)
{
  objc_storeStrong((id *)&self->_uotPackets, 0);
  objc_storeStrong((id *)&self->_uotIncoming, 0);
  objc_storeStrong((id *)&self->_webSocketKey, 0);
  objc_storeStrong((id *)&self->_httpPayloadIncoming, 0);
  objc_storeStrong((id *)&self->_httpResponseIncoming, 0);
  objc_storeStrong((id *)&self->_cachedTargetAddress, 0);
  objc_storeStrong((id *)&self->_config, 0);
}