// -[DLWBodyRewriteAction .cxx_destruct] @ 0x1001d6b94
void __cdecl -[DLWBodyRewriteAction .cxx_destruct](DLWBodyRewriteAction *self, SEL a2)
{
  objc_storeStrong((id *)&self->_pattern, 0);
  objc_storeStrong((id *)&self->_jqManager, 0);
  objc_storeStrong((id *)&self->_replaces, 0);
}
