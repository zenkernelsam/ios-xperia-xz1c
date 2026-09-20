// -[DLWHTTP2RuleMatcher .cxx_destruct] @ 0x1000a87a8
void __cdecl -[DLWHTTP2RuleMatcher .cxx_destruct](DLWHTTP2RuleMatcher *self, SEL a2)
{
  objc_storeStrong((id *)&self->_policy, 0);
  objc_storeStrong((id *)&self->_streamId, 0);
  objc_storeStrong((id *)&self->_uuid, 0);
  objc_storeStrong((id *)&self->_queue, 0);
  objc_storeStrong((id *)&self->_url, 0);
  objc_storeStrong((id *)&self->_userAgent, 0);
  objc_storeStrong((id *)&self->_protocol, 0);
  objc_storeStrong((id *)&self->_host, 0);
  objc_storeStrong((id *)&self->_domain, 0);
  objc_storeStrong((id *)&self->_srcIP, 0);
  objc_storeStrong((id *)&self->_destIP, 0);
}
