// -[DLWTcpStream .cxx_destruct] @ 0x100185da0
void __cdecl -[DLWTcpStream .cxx_destruct](DLWTcpStream *self, SEL a2)
{
  objc_storeStrong((id *)&self->_http2Session, 0);
  objc_storeStrong((id *)&self->_tlsSniffer, 0);
  objc_storeStrong((id *)&self->_matchHost, 0);
  objc_storeStrong((id *)&self->_remainWriteData, 0);
  objc_storeStrong((id *)&self->_srcIP, 0);
}
