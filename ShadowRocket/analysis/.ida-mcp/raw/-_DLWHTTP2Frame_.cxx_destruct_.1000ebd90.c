// -[DLWHTTP2Frame .cxx_destruct] @ 0x1000ebd90
void __cdecl -[DLWHTTP2Frame .cxx_destruct](DLWHTTP2Frame *self, SEL a2)
{
  objc_storeStrong((id *)&self->_data, 0);
  objc_storeStrong((id *)&self->_statusCode, 0);
  objc_storeStrong((id *)&self->_priority, 0);
  objc_storeStrong((id *)&self->_headers, 0);
}
