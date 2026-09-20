// -[DLWHTTP2StreamContext .cxx_destruct] @ 0x1000f0a18
void __cdecl -[DLWHTTP2StreamContext .cxx_destruct](DLWHTTP2StreamContext *self, SEL a2)
{
  objc_storeStrong((id *)&self->_uuid, 0);
  objc_storeStrong((id *)&self->_pendingMessage, 0);
  objc_storeStrong((id *)&self->_trailerFrame, 0);
  objc_storeStrong((id *)&self->_rewriteSet, 0);
  objc_storeStrong((id *)&self->_responseScript, 0);
  objc_storeStrong((id *)&self->_requestScript, 0);
  objc_storeStrong((id *)&self->_url, 0);
  objc_storeStrong((id *)&self->_responseBody, 0);
  objc_storeStrong((id *)&self->_requestBody, 0);
  objc_storeStrong((id *)&self->_response, 0);
  objc_storeStrong((id *)&self->_request, 0);
}
