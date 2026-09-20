// -[DLWHTTP2H1ConnectionWrapper .cxx_destruct] @ 0x1000ee6a4
void __cdecl -[DLWHTTP2H1ConnectionWrapper .cxx_destruct](DLWHTTP2H1ConnectionWrapper *self, SEL a2)
{
  objc_destroyWeak((id *)&self->_delegate);
  objc_storeStrong((id *)&self->_error, 0);
  objc_storeStrong((id *)&self->_responseHeaders, 0);
  objc_storeStrong((id *)&self->_responseBody, 0);
  objc_storeStrong((id *)&self->_path, 0);
  objc_storeStrong((id *)&self->_method, 0);
  objc_storeStrong((id *)&self->_currentHeaderValue, 0);
  objc_storeStrong((id *)&self->_currentHeaderName, 0);
}
