// -[DLWScriptTimerTask setScheduler:] @ 0x1001c4178
void __cdecl -[DLWScriptTimerTask setScheduler:](DLWScriptTimerTask *self, SEL a2, id a3)
{
  objc_storeWeak((id *)&self->_scheduler, a3);
}
