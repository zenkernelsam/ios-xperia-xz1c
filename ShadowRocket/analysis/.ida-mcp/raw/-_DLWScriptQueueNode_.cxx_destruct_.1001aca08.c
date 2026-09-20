// -[DLWScriptQueueNode .cxx_destruct] @ 0x1001aca08
void __cdecl -[DLWScriptQueueNode .cxx_destruct](DLWScriptQueueNode *self, SEL a2)
{
  objc_storeStrong((id *)&self->_next, 0);
  objc_storeStrong(&self->_value, 0);
}
