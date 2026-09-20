// -[DLWHeaderRewriteAction .cxx_destruct] @ 0x1001d61e4
void __cdecl -[DLWHeaderRewriteAction .cxx_destruct](DLWHeaderRewriteAction *self, SEL a2)
{
  objc_storeStrong((id *)&self->_value, 0);
  objc_storeStrong((id *)&self->_names, 0);
  objc_storeStrong((id *)&self->_name, 0);
  objc_storeStrong((id *)&self->_regex, 0);
}
