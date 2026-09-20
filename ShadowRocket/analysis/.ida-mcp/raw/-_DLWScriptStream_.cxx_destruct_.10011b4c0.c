// -[DLWScriptStream .cxx_destruct] @ 0x10011b4c0
void __cdecl -[DLWScriptStream .cxx_destruct](DLWScriptStream *self, SEL a2)
{
  objc_storeStrong((id *)&self->_requestHeaders, 0);
  objc_storeStrong((id *)&self->_httpRewriteSet, 0);
  objc_storeStrong((id *)&self->_urlDetector, 0);
  objc_storeStrong((id *)&self->_responseScript, 0);
  objc_storeStrong((id *)&self->_requestScript, 0);
  objc_storeStrong((id *)&self->_responseMessage, 0);
  objc_storeStrong((id *)&self->_requestMessage, 0);
  objc_storeStrong(&self->_scriptBlock, 0);
  objc_storeStrong((id *)&self->_lastUrl, 0);
  objc_storeStrong((id *)&self->_lastHost, 0);
  objc_storeStrong((id *)&self->_domain, 0);
  objc_storeStrong((id *)&self->_destination, 0);
  objc_storeStrong((id *)&self->_mitmPendingData, 0);
  objc_storeStrong((id *)&self->_pendingData, 0);
  objc_storeStrong((id *)&self->_lastResult, 0);
  objc_storeStrong((id *)&self->_scriptData, 0);
  objc_storeStrong((id *)&self->_pendingMessage, 0);
  objc_storeStrong((id *)&self->_httpParser, 0);
  objc_storeStrong((id *)&self->_policy, 0);
  objc_storeStrong((id *)&self->_uuid, 0);
  objc_storeStrong((id *)&self->_proxyAuthorization, 0);
  objc_storeStrong((id *)&self->_userAgent, 0);
  objc_storeStrong((id *)&self->_url, 0);
  objc_storeStrong((id *)&self->_method, 0);
  objc_storeStrong((id *)&self->_srcIP, 0);
  objc_storeStrong((id *)&self->_destIP, 0);
  objc_storeStrong((id *)&self->_protocol, 0);
  objc_storeStrong((id *)&self->_host, 0);
}
