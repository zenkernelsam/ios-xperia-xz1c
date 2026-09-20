// -[DLWScriptTimerTask setTimer:] @ 0x1001c412c
void __cdecl -[DLWScriptTimerTask setTimer:](DLWScriptTimerTask *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_timer, a3);
}
