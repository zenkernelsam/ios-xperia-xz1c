// -[DLWScriptMessage .cxx_destruct] @ 0x1001ae56c
void __cdecl -[DLWScriptMessage .cxx_destruct](DLWScriptMessage *self, SEL a2)
{
  objc_storeStrong((id *)&self->_scriptPath, 0);
  objc_storeStrong((id *)&self->_timer, 0);
  objc_storeStrong((id *)&self->_queue, 0);
  objc_storeStrong(&self->_done, 0);
  objc_storeStrong((id *)&self->_engine, 0);
  objc_storeStrong((id *)&self->_id, 0);
  objc_storeStrong((id *)&self->_name, 0);
}
