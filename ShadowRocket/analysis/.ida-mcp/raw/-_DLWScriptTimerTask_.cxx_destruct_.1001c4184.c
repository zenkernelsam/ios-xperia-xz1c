// -[DLWScriptTimerTask .cxx_destruct] @ 0x1001c4184
void __cdecl -[DLWScriptTimerTask .cxx_destruct](DLWScriptTimerTask *self, SEL a2)
{
  objc_destroyWeak((id *)&self->_scheduler);
  objc_storeStrong((id *)&self->_args, 0);
  objc_storeStrong((id *)&self->_function, 0);
  objc_storeStrong((id *)&self->_timer, 0);
}
