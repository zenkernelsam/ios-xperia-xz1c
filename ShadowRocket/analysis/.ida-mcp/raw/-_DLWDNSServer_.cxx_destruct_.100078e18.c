// -[DLWDNSServer .cxx_destruct] @ 0x100078e18
void __cdecl -[DLWDNSServer .cxx_destruct](DLWDNSServer *self, SEL a2)
{
  objc_storeStrong((id *)&self->_dict, 0);
  objc_storeStrong((id *)&self->_dnsCryptStamp, 0);
  objc_storeStrong((id *)&self->_policy, 0);
  objc_storeStrong((id *)&self->_URL, 0);
  objc_storeStrong((id *)&self->_host, 0);
  objc_storeStrong((id *)&self->_address, 0);
  objc_storeStrong((id *)&self->_ecs, 0);
  objc_storeStrong((id *)&self->_authority, 0);
  objc_storeStrong((id *)&self->_pinSHA256, 0);
  objc_storeStrong((id *)&self->_H3Address, 0);
  objc_storeStrong((id *)&self->_uuid, 0);
}
