// -[DLWScriptTaskQueue .cxx_destruct] @ 0x1001acbc0
void __cdecl -[DLWScriptTaskQueue .cxx_destruct](DLWScriptTaskQueue *self, SEL a2)
{
  objc_storeStrong((id *)&self->_tail, 0);
  objc_storeStrong((id *)&self->_head, 0);
}
