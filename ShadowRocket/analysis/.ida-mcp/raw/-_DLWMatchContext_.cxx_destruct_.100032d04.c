// -[DLWMatchContext .cxx_destruct] @ 0x100032d04
void __cdecl -[DLWMatchContext .cxx_destruct](DLWMatchContext *self, SEL a2)
{
  objc_storeStrong((id *)&self->_selfRef, 0);
  objc_storeStrong(&self->_completion, 0);
  objc_storeStrong((id *)&self->_result, 0);
  objc_destroyWeak((id *)&self->_owner);
  objc_storeStrong((id *)&self->_meta, 0);
  objc_storeStrong((id *)&self->_rules, 0);
}
