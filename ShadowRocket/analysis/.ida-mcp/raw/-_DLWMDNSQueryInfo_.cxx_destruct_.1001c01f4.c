// -[DLWMDNSQueryInfo .cxx_destruct] @ 0x1001c01f4
void __cdecl -[DLWMDNSQueryInfo .cxx_destruct](DLWMDNSQueryInfo *self, SEL a2)
{
  objc_storeStrong((id *)&self->_name, 0);
  objc_storeStrong((id *)&self->_answerRecords, 0);
  objc_storeStrong((id *)&self->_queryPacket, 0);
}
